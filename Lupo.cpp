#include "Lupo.h"

#include <cmath>

#include "LoopClock.h"

namespace {

const TJBox_UInt32 kBatchSize = 64;
const TJBox_Float64 kPPQPerCrotchet = 15360.0;
// A song position further than this from where the last batch ended is a
// jump (as in Rec'n'Run).
const TJBox_Float64 kJumpTolerance = 3840.0;
// Memory is asked for in blocks of this many frames, at most kMaxBlocks of
// them (realtime_controller.lua).
const TJBox_UInt32 kBlockFrames = 4096;
const TJBox_UInt32 kMaxBlocks = 4095;
const TJBox_UInt32 kSerials = 1024;
// Frames of an overdub added to its loop per batch.
const TJBox_UInt32 kMergeFrames = 32768;
// An anti-click fade, in seconds.
const TJBox_Float64 kFadeSeconds = 0.005;
// Tempos this close to a loop's recorded tempo play it frame by frame.
const TJBox_Float64 kSameTempo = 1e-4;

bool IsPress(const TJBox_PropertyDiff& iDiff) {
	return JBox_GetBoolean(iDiff.fCurrentValue);
}

bool IsConnected(TJBox_ObjectRef iSocket, TJBox_Tag iTag) {
	return JBox_GetBoolean(JBox_LoadMOMPropertyByTag(iSocket, iTag));
}

void Trace(const char* iText, int iNumber) {
	TJBox_Value values[] = { JBox_MakeNumber(iNumber) };
	JBOX_TRACEVALUES(iText, values, 1);
}

}

CLupo::CLupo(TJBox_Float64 iSampleRate)
	: fSampleRate(iSampleRate),
	  fFadeFrames(static_cast<TJBox_UInt32>(iSampleRate * kFadeSeconds) + 1),
	  fBatches(0),
	  fCustomProperties(JBox_GetMotherboardObjectRef("/custom_properties")),
	  fTransport(JBox_GetMotherboardObjectRef("/transport")),
	  fAudioInLeft(JBox_GetMotherboardObjectRef("/audio_inputs/left")),
	  fAudioInRight(JBox_GetMotherboardObjectRef("/audio_inputs/right")),
	  fAudioOutLeft(JBox_GetMotherboardObjectRef("/audio_outputs/left")),
	  fAudioOutRight(JBox_GetMotherboardObjectRef("/audio_outputs/right")),
	  fControlIn(JBox_GetMotherboardObjectRef("/cv_inputs/control")),
	  fLoopIn(JBox_GetMotherboardObjectRef("/cv_inputs/loop")),
	  fTicksPerFrame(0.0),
	  fBarLength(0.0),
	  fRunning(false),
	  fWasRunning(false),
	  fWasFollowing(false),
	  fFollowing(false),
	  fPosition(0.0),
	  fOwnPosition(0.0),
	  fPreviousPosition(0.0),
	  fStep(kNoStep),
	  fStepLoop(-1),
	  fStepLayer(-1),
	  fSpare(-1),
	  fRecording(false),
	  fSource(kNoSource),
	  fSourceBars(CControlInput::kDefaultBars),
	  fStartAtBar(false),
	  fStopAtBar(false),
	  fArmed(false),
	  fFadeIn(0),
	  fFadeOut(0),
	  fUndoClicked(false),
	  fVoiceLoop(-1),
	  fVoiceFade(0),
	  fFadingLoop(-1),
	  fFadingPosition(0.0),
	  fFadingLeft(0),
	  fLastRunLightFrame(-1),
	  fLastRecLightFrame(-1),
	  fLastUndoLightFrame(-1),
	  fLastLoopLightFrame(-1) {}

void CLupo::RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	const TJBox_Float64 tempo = JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTempo);
	fTicksPerFrame = (tempo / 60.0) * kPPQPerCrotchet / fSampleRate;
	fBarLength = BarLength();
	UpdateSlots();
	HandleInputs(HandleDiffs(iPropertyDiffs, iDiffCount));
	if (fUndoClicked || fControl.UndoRequested()) {
		Undo();
	}
	fUndoClicked = false;
	UpdatePosition();
	Merge();
	TJBox_Int32 onOffBypass = static_cast<TJBox_Int32>(
		JBox_LoadMOMPropertyAsNumber(fCustomProperties, kJBox_CustomPropertiesOnOffBypass));
	RenderAudio(onOffBypass);
	StoreLights(onOffBypass == kJBox_EnabledOn);

	if (fRunning && !fFollowing) {
		fOwnPosition += kBatchSize * fTicksPerFrame;
	}
	fWasRunning = fRunning;
	fWasFollowing = fFollowing;
	fPreviousPosition = fPosition;
}

int CLupo::HandleDiffs(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	int clicked = -1;
	bool playing = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fTransport, kJBox_TransportPlaying));
	for (TJBox_UInt32 i = 0; i < iDiffCount; ++i) {
		const TJBox_PropertyDiff& diff = iPropertyDiffs[i];
		if (diff.fObjectRef == fTransport && diff.fPropertyTag == kJBox_TransportPlaying) {
			// Every start and stop of the transport starts and stops the
			// device, whatever RUN did before.
			fRunning = playing;
			continue;
		}
		// Only the buttons are pressed; other properties, such as the
		// bypass fader, which is a number, are read where they are used.
		bool button = diff.fPropertyTag == kRunHeldTag || diff.fPropertyTag == kRecHeldTag ||
			diff.fPropertyTag == kUndoHeldTag ||
			(diff.fPropertyTag >= kLoopHeldTag && diff.fPropertyTag < kLoopHeldTag + 8);
		if (diff.fObjectRef != fCustomProperties || !button || !IsPress(diff)) {
			continue;
		}
		if (diff.fPropertyTag == kRunHeldTag) {
			fRunning = !fRunning;
		}
		else if (diff.fPropertyTag == kRecHeldTag) {
			// REC starts recording on the next bar, and switching it off
			// ends it on the next bar (GLOSSARY.md, REC).
			if (fRecording) {
				fStopAtBar = !fStopAtBar;
			}
			else if (fStartAtBar) {
				fStartAtBar = false;
			}
			else {
				fStartAtBar = true;
				AskForSpare(CControlInput::kDefaultBars);
			}
		}
		else if (diff.fPropertyTag == kUndoHeldTag) {
			fUndoClicked = true;
		}
		else {
			clicked = static_cast<int>(diff.fPropertyTag - kLoopHeldTag);
		}
	}
	return clicked;
}

// The loop input and the control input, once a batch.
void CLupo::HandleInputs(int iClicked) {
	bool loopIn = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fLoopIn, kJBox_CVInputConnected));
	double loopValue = loopIn ? JBox_LoadMOMPropertyAsNumber(fLoopIn, kJBox_CVInputValue) : 0.0;
	if (fSelection.Update(iClicked, loopIn, loopValue)) {
		Trace("Lupo: selected loop ^0", fSelection.Selected() + 1);
		// Recording carries on in the newly selected loop, as a new step.
		if (fRecording && fSelection.Selected() != fStepLoop) {
			StartRecording(fSource, fSourceBars);
		}
	}

	bool controlIn = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fControlIn, kJBox_CVInputConnected));
	float controlValue = controlIn ? static_cast<float>(JBox_LoadMOMPropertyAsNumber(fControlIn, kJBox_CVInputValue)) : 0.0f;
	fControl.Receive(controlIn, controlValue);
	switch (fControl.RecordMessage()) {
	case CControlInput::kRecordArmed:
		fArmed = true;
		AskForSpare(fControl.RecordBars());
		Trace("Lupo: record armed, ^0 bars", fControl.RecordBars());
		break;
	case CControlInput::kRecord:
		fArmed = false;
		fStartAtBar = false;
		fStopAtBar = false;
		if (fRecording && fSelection.Selected() == fStepLoop) {
			fSource = kLaunchnik;
		}
		else if (fRunning) {
			StartRecording(kLaunchnik, fControl.RecordBars());
		}
		break;
	case CControlInput::kRecordStop:
		fArmed = false;
		fStartAtBar = false;
		if (fRecording) {
			StopRecording(true);
		}
		break;
	default:
		break;
	}
	if (fControl.DuplicateSource() >= 0) {
		Duplicate(fControl.DuplicateSource(), fControl.DuplicateDestination());
	}
	if (fControl.LoopToClear() >= 0) {
		Clear(fControl.LoopToClear());
	}
}

// Memory the realtime controller has made since the last batch, and this
// batch's pointers to it.
void CLupo::UpdateSlots() {
	for (int slot = 0; slot < kBufferSlots; ++slot) {
		SSlot& each = fSlots[slot];
		each.fBuffer = nullptr;
		if (each.fState == kFree) {
			continue;
		}
		TJBox_Value value = JBox_LoadMOMPropertyByTag(fCustomProperties, kBufferTag + slot);
		if (JBox_GetType(value) != kJBox_NativeObject) {
			continue;
		}
		SLoopBuffer* buffer = static_cast<SLoopBuffer*>(JBox_GetNativeObjectRW(value));
		if (buffer == nullptr || buffer->fSerial != each.fSerial) {
			continue;
		}
		if (buffer->fFrames < each.fCapacity) {
			// Out of memory: whatever was to use it does without.
			Trace("Lupo: no memory for ^0 frames", static_cast<int>(each.fCapacity));
			FreeSlot(slot);
			if (fStepLayer == slot) {
				fStepLayer = -1;
			}
			if (fSpare == slot) {
				fSpare = -1;
			}
			for (SLoop& loop : fLoops) {
				if (loop.fBase == slot) {
					loop.fBase = -1;
					ReleaseLoop(loop);
					loop = SLoop();
				}
			}
			continue;
		}
		if (each.fState == kRequested) {
			Trace("Lupo: memory ready in slot ^0", slot + 1);
		}
		each.fState = kReady;
		each.fBuffer = buffer;
	}
}

int CLupo::RequestSlot(TJBox_UInt32 iFrames) {
	TJBox_UInt32 blocks = (iFrames + kBlockFrames - 1) / kBlockFrames;
	if (blocks == 0 || blocks > kMaxBlocks) {
		Trace("Lupo: a loop of ^0 frames is too long", static_cast<int>(iFrames));
		return -1;
	}
	for (int slot = 0; slot < kBufferSlots; ++slot) {
		SSlot& each = fSlots[slot];
		if (each.fState != kFree) {
			continue;
		}
		each.fSerial = (each.fSerial + 1) % kSerials;
		each.fCapacity = blocks * kBlockFrames;
		each.fUsers = 1;
		each.fState = kRequested;
		each.fBuffer = nullptr;
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kBufferRequestTag + slot,
			static_cast<TJBox_Float64>(each.fSerial * kBlockFrames + blocks));
		return slot;
	}
	JBOX_TRACE("Lupo: no memory slot free");
	return -1;
}

void CLupo::Use(int iSlot) {
	if (iSlot >= 0) {
		++fSlots[iSlot].fUsers;
	}
}

// One user less; the memory goes back once no one uses it.
void CLupo::Release(int iSlot) {
	if (iSlot < 0 || fSlots[iSlot].fState == kFree) {
		return;
	}
	if (--fSlots[iSlot].fUsers <= 0) {
		FreeSlot(iSlot);
	}
}

void CLupo::FreeSlot(int iSlot) {
	if (iSlot < 0) {
		return;
	}
	SSlot& slot = fSlots[iSlot];
	slot.fSerial = (slot.fSerial + 1) % kSerials;
	slot.fState = kFree;
	slot.fUsers = 0;
	slot.fCapacity = 0;
	slot.fBuffer = nullptr;
	JBox_StoreMOMPropertyAsNumber(fCustomProperties, kBufferRequestTag + iSlot,
		static_cast<TJBox_Float64>(slot.fSerial * kBlockFrames));
}

void CLupo::ReleaseLoop(SLoop& ioLoop) {
	Release(ioLoop.fBase);
	Release(ioLoop.fMerging);
	Release(ioLoop.fCopyFrom);
}

bool CLupo::IsReady(int iSlot) const {
	return iSlot >= 0 && fSlots[iSlot].fState == kReady && fSlots[iSlot].fBuffer != nullptr;
}

// Memory for a recording about to start, asked for while Launchnik has it
// armed or REC waits for the next bar, so that it is ready when recording
// starts. It is big enough for a take of iBars or an overdub on any loop.
void CLupo::AskForSpare(int iBars) {
	TJBox_UInt32 frames = FramesFor(iBars);
	for (const SLoop& loop : fLoops) {
		if (loop.fFrames > frames) {
			frames = loop.fFrames;
		}
	}
	if (fSpare >= 0 && fSlots[fSpare].fCapacity >= frames) {
		return;
	}
	Release(fSpare);
	fSpare = RequestSlot(frames);
}

int CLupo::TakeSpare(TJBox_UInt32 iFrames) {
	if (fSpare >= 0 && fSlots[fSpare].fCapacity >= iFrames) {
		int slot = fSpare;
		fSpare = -1;
		return slot;
	}
	Release(fSpare);
	fSpare = -1;
	return RequestSlot(iFrames);
}

// A loop is empty until a take starts in it.
bool CLupo::IsEmpty(int iLoop) const {
	const SLoop& loop = fLoops[iLoop];
	return loop.fBase < 0 && loop.fMerging < 0 && loop.fCopyFrom < 0 &&
		!(fStep == kTakeStep && fStepLoop == iLoop);
}

TJBox_Float64 CLupo::LoopLength(int iLoop) const {
	return fLoops[iLoop].fBars * fBarLength;
}

TJBox_UInt32 CLupo::FramesFor(int iBars) const {
	TJBox_UInt32 frames = LoopClock::FramesFor(iBars * fBarLength, fTicksPerFrame);
	const TJBox_UInt32 most = kMaxBlocks * kBlockFrames;
	return frames > most ? most : frames;
}

// Starts a take, in an empty loop, or an overdub in the selected loop; the
// step before is kept.
void CLupo::StartRecording(ESource iSource, int iBars) {
	int loopIndex = fSelection.Selected();
	if (loopIndex < 0) {
		return;
	}
	EndStep();
	SLoop& loop = fLoops[loopIndex];
	bool take = IsEmpty(loopIndex);
	if (take) {
		loop.fBars = iBars;
		loop.fFrames = FramesFor(iBars);
	}
	if (loop.fFrames == 0) {
		return;
	}
	fStep = take ? kTakeStep : kOverdubStep;
	fStepLoop = loopIndex;
	fStepLayer = TakeSpare(loop.fFrames);
	fRecording = true;
	fSource = iSource;
	fSourceBars = iBars;
	fStartAtBar = false;
	fStopAtBar = false;
	fWriter.Restart();
	fFadeIn = 0;
	fFadeOut = 0;
	Trace(take ? "Lupo: take into loop ^0" : "Lupo: overdub onto loop ^0", loopIndex + 1);
}

// Recording ends; with iFadeOut, it records on for a short fade, so that its
// end does not click.
void CLupo::StopRecording(bool iFadeOut) {
	fRecording = false;
	fStopAtBar = false;
	fFadeOut = iFadeOut && fStepLayer >= 0 ? fFadeFrames : 0;
	JBOX_TRACE("Lupo: recording stops");
}

// The step is kept: a take's layer becomes its loop, an overdub's is added
// to its loop from now on, a piece per batch, and what a clear or a
// duplicate replaced is let go of.
void CLupo::EndStep() {
	fFadeOut = 0;
	if (fStep == kNoStep) {
		return;
	}
	SLoop& loop = fLoops[fStepLoop];
	if (fStep == kClearStep || fStep == kDuplicateStep) {
		ReleaseLoop(fStepBefore);
		fStepBefore = SLoop();
	}
	else if (IsReady(fStepLayer)) {
		if (fStep == kTakeStep) {
			loop.fBase = fStepLayer;
		}
		else {
			if (loop.fMerging >= 0) {
				FinishMerge(loop);
			}
			loop.fMerging = fStepLayer;
			loop.fMerged = 0;
		}
	}
	else {
		// Its memory never came: nothing was recorded.
		Release(fStepLayer);
		if (fStep == kTakeStep) {
			loop = SLoop();
		}
	}
	fStep = kNoStep;
	fStepLoop = -1;
	fStepLayer = -1;
}

// Takes back the step. While recording, what it has recorded so far goes,
// and recording carries on (GLOSSARY.md, UNDO).
void CLupo::Undo() {
	if (fStep == kNoStep) {
		return;
	}
	SLoop& loop = fLoops[fStepLoop];
	if (fStep == kClearStep || fStep == kDuplicateStep) {
		ReleaseLoop(loop);
		loop = fStepBefore;
		fStepBefore = SLoop();
	}
	else {
		Release(fStepLayer);
		fStepLayer = -1;
		if (fRecording) {
			fStepLayer = RequestSlot(loop.fFrames);
			fWriter.Restart();
			fFadeIn = 0;
			Trace("Lupo: undo, recording carries on in loop ^0", fStepLoop + 1);
			return;
		}
		if (fStep == kTakeStep) {
			loop = SLoop();
		}
	}
	Trace("Lupo: undo in loop ^0", fStepLoop + 1);
	fStep = kNoStep;
	fStepLoop = -1;
	fFadeOut = 0;
}

// Empties a loop, as a step: it keeps its memory until the step is no
// longer the step. Recording stops first.
void CLupo::Clear(int iLoop) {
	if (fRecording) {
		StopRecording(false);
	}
	EndStep();
	if (IsEmpty(iLoop)) {
		return;
	}
	fStep = kClearStep;
	fStepLoop = iLoop;
	fStepBefore = fLoops[iLoop];
	fLoops[iLoop] = SLoop();
	Trace("Lupo: clear loop ^0", iLoop + 1);
}

// Makes iDestination an exact copy of iSource, as a step: the destination
// keeps what it held until the step is no longer the step. Recording stops
// first. The copy gets memory of its own and is copied into it a piece per
// batch, playing from the source's memory until then.
void CLupo::Duplicate(int iSource, int iDestination) {
	if (iSource == iDestination) {
		return;
	}
	if (fRecording) {
		StopRecording(false);
	}
	EndStep();
	SLoop& source = fLoops[iSource];
	if (source.fMerging >= 0) {
		FinishMerge(source);
	}
	if (source.fCopyFrom >= 0) {
		FinishCopy(source);
	}
	if (IsEmpty(iSource) && IsEmpty(iDestination)) {
		return;
	}
	fStep = kDuplicateStep;
	fStepLoop = iDestination;
	fStepBefore = fLoops[iDestination];
	// A source still being copied itself, its memory not yet there, is
	// copied from what it is a copy of.
	int from = source.fCopyFrom >= 0 ? source.fCopyFrom : source.fBase;
	SLoop copy;
	if (IsReady(from)) {
		copy.fFrames = source.fFrames;
		copy.fBars = source.fBars;
		copy.fBase = RequestSlot(source.fFrames);
		copy.fCopyFrom = from;
		Use(from);
	}
	fLoops[iDestination] = copy;
	TJBox_Value values[] = { JBox_MakeNumber(iSource + 1), JBox_MakeNumber(iDestination + 1) };
	JBOX_TRACEVALUES("Lupo: duplicate loop ^0 onto loop ^1", values, 2);
}

void CLupo::FinishMerge(SLoop& ioLoop) {
	// An overdub on a duplicate is added once the copy is done.
	if (ioLoop.fCopyFrom >= 0) {
		FinishCopy(ioLoop);
	}
	if (IsReady(ioLoop.fBase) && IsReady(ioLoop.fMerging)) {
		float* base = fSlots[ioLoop.fBase].fBuffer->Samples();
		const float* layer = fSlots[ioLoop.fMerging].fBuffer->Samples();
		for (TJBox_UInt32 i = 2 * ioLoop.fMerged; i < 2 * ioLoop.fFrames; ++i) {
			base[i] += layer[i];
		}
	}
	Release(ioLoop.fMerging);
	ioLoop.fMerging = -1;
	ioLoop.fMerged = 0;
}

// Copies a duplicate's source into its memory up to iEnd.
void CLupo::CopyPiece(SLoop& ioLoop, TJBox_UInt32 iEnd) {
	if (!IsReady(ioLoop.fBase) || !IsReady(ioLoop.fCopyFrom)) {
		return;
	}
	float* copy = fSlots[ioLoop.fBase].fBuffer->Samples();
	const float* source = fSlots[ioLoop.fCopyFrom].fBuffer->Samples();
	for (TJBox_UInt32 i = 2 * ioLoop.fCopied; i < 2 * iEnd; ++i) {
		copy[i] = source[i];
	}
	ioLoop.fCopied = iEnd;
	if (iEnd >= ioLoop.fFrames) {
		Release(ioLoop.fCopyFrom);
		ioLoop.fCopyFrom = -1;
		ioLoop.fCopied = 0;
	}
}

void CLupo::FinishCopy(SLoop& ioLoop) {
	CopyPiece(ioLoop, ioLoop.fFrames);
}

// Adds a piece of each overdub being kept to its loop, and copies a piece of
// each duplicate.
void CLupo::Merge() {
	for (SLoop& loop : fLoops) {
		if (loop.fCopyFrom >= 0) {
			TJBox_UInt32 end = loop.fCopied + kMergeFrames;
			CopyPiece(loop, end < loop.fFrames ? end : loop.fFrames);
			continue;
		}
		if (loop.fMerging < 0) {
			continue;
		}
		if (!IsReady(loop.fBase) || !IsReady(loop.fMerging)) {
			continue;
		}
		TJBox_UInt32 end = loop.fMerged + kMergeFrames;
		if (end >= loop.fFrames) {
			FinishMerge(loop);
			continue;
		}
		float* base = fSlots[loop.fBase].fBuffer->Samples();
		const float* layer = fSlots[loop.fMerging].fBuffer->Samples();
		for (TJBox_UInt32 i = 2 * loop.fMerged; i < 2 * end; ++i) {
			base[i] += layer[i];
		}
		loop.fMerged = end;
	}
}

// Where the song is, Reason's or the device's own, and which loop plays:
// when that changes, or the song jumps, the loop that played fades out and
// the new one fades in.
void CLupo::UpdatePosition() {
	bool playing = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fTransport, kJBox_TransportPlaying));
	fFollowing = fRunning && playing;
	// Started with RUN while Reason is stopped, loops play from their
	// first bar.
	if (fRunning && !fFollowing && (!fWasRunning || fWasFollowing)) {
		fOwnPosition = 0.0;
	}
	fPosition = fFollowing ? JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportPlayPos) : fOwnPosition;

	if (!fRunning && fRecording) {
		StopRecording(false);
		// REC stays on and records again once the device runs.
		if (fSource == kPanel) {
			fStartAtBar = true;
		}
	}

	bool carryOn = fRunning && fWasRunning && fFollowing == fWasFollowing;
	const TJBox_Float64 expected = fPreviousPosition + kBatchSize * fTicksPerFrame;
	if (carryOn && fFollowing) {
		const TJBox_Float64 distance = fPosition - expected;
		carryOn = distance <= kJumpTolerance && distance >= -kJumpTolerance;
	}
	int loop = fRunning ? fSelection.Selected() : -1;
	if (!carryOn || loop != fVoiceLoop) {
		if (fVoiceLoop >= 0 && fWasRunning) {
			fFadingLoop = fVoiceLoop;
			fFadingPosition = expected;
			fFadingLeft = fFadeFrames;
		}
		fVoiceLoop = loop;
		fVoiceFade = 0;
		if (fRecording) {
			fWriter.Restart();
		}
	}
}

// What a loop holds at a frame, apart from the step's layer.
float CLupo::KeptSampleAt(const SLoop& iLoop, TJBox_UInt32 iFrame, int iChannel) {
	float sample = 0.0f;
	if (iLoop.fCopyFrom >= 0 && iFrame >= iLoop.fCopied) {
		// Not copied yet: the source's memory, until the copy has its own.
		if (IsReady(iLoop.fCopyFrom)) {
			sample += fSlots[iLoop.fCopyFrom].fBuffer->Samples()[2 * iFrame + iChannel];
		}
	}
	else if (IsReady(iLoop.fBase)) {
		sample += fSlots[iLoop.fBase].fBuffer->Samples()[2 * iFrame + iChannel];
	}
	if (iFrame >= iLoop.fMerged && IsReady(iLoop.fMerging)) {
		sample += fSlots[iLoop.fMerging].fBuffer->Samples()[2 * iFrame + iChannel];
	}
	return sample;
}

float CLupo::SampleAt(const SLoop& iLoop, int iLoopIndex, TJBox_UInt32 iFrame, int iChannel) {
	float sample = KeptSampleAt(iLoop, iFrame, iChannel);
	if (iLoopIndex == fStepLoop && IsReady(fStepLayer)) {
		sample += fSlots[fStepLayer].fBuffer->Samples()[2 * iFrame + iChannel];
	}
	return sample;
}

// A loop plays as fast as the song's tempo is to the tempo it was recorded
// at, like tape (docs/adr/0005).
void CLupo::Read(int iLoopIndex, TJBox_Float64 iPosition, float& oLeft, float& oRight) {
	oLeft = 0.0f;
	oRight = 0.0f;
	if (iLoopIndex < 0) {
		return;
	}
	const SLoop& loop = fLoops[iLoopIndex];
	const TJBox_Float64 length = LoopLength(iLoopIndex);
	if (loop.fFrames == 0 || length <= 0.0) {
		return;
	}
	const TJBox_Float64 position = LoopClock::PositionInLoop(iPosition, length);
	const TJBox_Float64 recordedTicksPerFrame = length / loop.fFrames;
	const TJBox_Float64 speed = fTicksPerFrame / recordedTicksPerFrame;
	if (std::fabs(speed - 1.0) < kSameTempo) {
		TJBox_UInt32 frame = LoopClock::FrameAt(position, length, loop.fFrames);
		oLeft = SampleAt(loop, iLoopIndex, frame, 0);
		oRight = SampleAt(loop, iLoopIndex, frame, 1);
		return;
	}
	const TJBox_Float64 exact = position / recordedTicksPerFrame;
	TJBox_UInt32 first = static_cast<TJBox_UInt32>(exact);
	if (first >= loop.fFrames) {
		first = loop.fFrames - 1;
	}
	const float part = static_cast<float>(exact - first);
	const TJBox_UInt32 second = first + 1 < loop.fFrames ? first + 1 : 0;
	oLeft = SampleAt(loop, iLoopIndex, first, 0) * (1.0f - part) + SampleAt(loop, iLoopIndex, second, 0) * part;
	oRight = SampleAt(loop, iLoopIndex, first, 1) * (1.0f - part) + SampleAt(loop, iLoopIndex, second, 1) * part;
}

// Off: nothing comes out. Bypassed: the input, unchanged, as for any Reason
// effect. On: the input if THRU is on, and the selected loop. A mono input,
// on the left alone, comes out on the left alone (docs/adr/0001).
void CLupo::RenderAudio(TJBox_Int32 iOnOffBypass) {
	if (iOnOffBypass == kJBox_EnabledOff) {
		return;
	}
	TJBox_AudioSample inLeft[kBatchSize] = {};
	TJBox_AudioSample inRight[kBatchSize] = {};
	if (IsConnected(fAudioInLeft, kJBox_AudioInputConnected)) {
		JBox_GetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioInLeft, kJBox_AudioInputBuffer), 0, kBatchSize, inLeft);
	}
	if (IsConnected(fAudioInRight, kJBox_AudioInputConnected)) {
		JBox_GetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioInRight, kJBox_AudioInputBuffer), 0, kBatchSize, inRight);
	}
	const bool leftOut = IsConnected(fAudioOutLeft, kJBox_AudioOutputConnected);
	const bool rightOut = IsConnected(fAudioOutRight, kJBox_AudioOutputConnected);
	if (iOnOffBypass != kJBox_EnabledOn) {
		if (leftOut) {
			JBox_SetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioOutLeft, kJBox_AudioOutputBuffer), 0, kBatchSize, inLeft);
		}
		if (rightOut) {
			JBox_SetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioOutRight, kJBox_AudioOutputBuffer), 0, kBatchSize, inRight);
		}
		return;
	}

	const bool thru = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fCustomProperties, kThruTag));
	const float inputGain = static_cast<float>(Level(kInputLevelTag));
	const float loopGain = static_cast<float>(Level(kLoopLevelTag));
	// REC waits for the next bar to start or end recording.
	int barStart = -1;
	if (fRunning && (fStartAtBar || fStopAtBar)) {
		barStart = LoopClock::BarStart(fPosition, fTicksPerFrame, fBarLength, kBatchSize);
	}
	TJBox_AudioSample outLeft[kBatchSize];
	TJBox_AudioSample outRight[kBatchSize];
	for (TJBox_UInt32 i = 0; i < kBatchSize; ++i) {
		const TJBox_Float64 position = fPosition + i * fTicksPerFrame;
		if (static_cast<int>(i) == barStart) {
			if (fStopAtBar && fRecording) {
				StopRecording(true);
			}
			else if (fStartAtBar) {
				StartRecording(kPanel, CControlInput::kDefaultBars);
			}
		}
		float left = thru ? inLeft[i] : 0.0f;
		float right = thru ? inRight[i] : 0.0f;
		float loopLeft;
		float loopRight;
		if (fVoiceLoop >= 0) {
			Read(fVoiceLoop, position, loopLeft, loopRight);
			float fade = fVoiceFade < fFadeFrames ? static_cast<float>(fVoiceFade) / fFadeFrames : 1.0f;
			if (fVoiceFade < fFadeFrames) {
				++fVoiceFade;
			}
			left += loopLeft * loopGain * fade;
			right += loopRight * loopGain * fade;
		}
		if (fFadingLeft > 0) {
			Read(fFadingLoop, fFadingPosition, loopLeft, loopRight);
			float fade = static_cast<float>(fFadingLeft) / fFadeFrames;
			--fFadingLeft;
			fFadingPosition += fTicksPerFrame;
			left += loopLeft * loopGain * fade;
			right += loopRight * loopGain * fade;
		}
		outLeft[i] = left;
		outRight[i] = right;

		// Recording comes after playing, so that what is recorded is heard
		// from the next round on, not twice now.
		if (fRunning && (fRecording || fFadeOut > 0) && IsReady(fStepLayer)) {
			const SLoop& loop = fLoops[fStepLoop];
			float gain = inputGain;
			if (fRecording) {
				if (fFadeIn < fFadeFrames) {
					gain *= static_cast<float>(fFadeIn) / fFadeFrames;
					++fFadeIn;
				}
			}
			else {
				gain *= static_cast<float>(fFadeOut) / fFadeFrames;
				--fFadeOut;
			}
			const TJBox_Float64 length = LoopLength(fStepLoop);
			TJBox_UInt32 frame = LoopClock::FrameAt(LoopClock::PositionInLoop(position, length), length, loop.fFrames);
			fWriter.Write(fSlots[fStepLayer].fBuffer->Samples(), loop.fFrames, frame, inLeft[i], inRight[i], gain);
		}
	}
	if (leftOut) {
		JBox_SetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioOutLeft, kJBox_AudioOutputBuffer), 0, kBatchSize, outLeft);
	}
	if (rightOut) {
		JBox_SetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioOutRight, kJBox_AudioOutputBuffer), 0, kBatchSize, outRight);
	}
}

// A bar is as many of the time signature's beats as its numerator says.
TJBox_Int32 CLupo::BarLength() const {
	int numerator = static_cast<int>(JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTimeSignatureNumerator));
	int denominator = static_cast<int>(JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTimeSignatureDenominator));
	if (numerator <= 0 || denominator <= 0) {
		numerator = 4;
		denominator = 4;
	}
	const TJBox_Int32 beat = static_cast<TJBox_Int32>(kPPQPerCrotchet) * 4 / denominator;
	return numerator * beat;
}

// A level knob's gain: 0.7 is 0 dB, on an x^3 curve (motherboard_def.lua).
TJBox_Float64 CLupo::Level(TJBox_Tag iTag) const {
	const TJBox_Float64 value = JBox_LoadMOMPropertyAsNumber(fCustomProperties, iTag) / 0.7;
	return value * value * value;
}

// The buttons look inactive while the device is off or bypassed.
void CLupo::StoreLights(bool iActive) {
	int run = iActive ? (fRunning ? 1 : 0) : 2;
	// REC flashes while armed or waiting for the next bar, changing every
	// quarter of a second.
	++fBatches;
	const TJBox_UInt64 quarter = static_cast<TJBox_UInt64>(fSampleRate / 4 / kBatchSize) + 1;
	bool flash = (fBatches / quarter) % 2 == 0;
	bool waiting = (fArmed || fStartAtBar) && !fRecording;
	int rec = iActive ? ((fRecording || (waiting && flash)) ? 1 : 0) : 2;
	int undo = iActive && fStep != kNoStep ? 0 : 2;
	int loop = fSelection.Selected() + 1;
	if (run != fLastRunLightFrame) {
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kRunLightFrameTag, run);
		fLastRunLightFrame = run;
	}
	if (rec != fLastRecLightFrame) {
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kRecLightFrameTag, rec);
		fLastRecLightFrame = rec;
	}
	if (undo != fLastUndoLightFrame) {
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kUndoLightFrameTag, undo);
		fLastUndoLightFrame = undo;
	}
	if (loop != fLastLoopLightFrame) {
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kLoopLightFrameTag, loop);
		fLastLoopLightFrame = loop;
	}
}
