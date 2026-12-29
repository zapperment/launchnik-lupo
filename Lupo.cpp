#include "Lupo.h"

#include <cmath>
#include <cstring>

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
// The display's playhead runs from 1 at a loop's start to this at its end.
const int kLastPosition = 4096;
// The meters' lights come on at these levels, in dB; the last is clipping.
const float kMeterLevels[] = { -48.0f, -40.0f, -33.0f, -27.0f, -21.0f, -16.0f, -12.0f, -9.0f, -6.0f, -3.0f, -1.0f, 0.0f };
const int kMeterLights = sizeof(kMeterLevels) / sizeof(kMeterLevels[0]);
// How fast the meters fall back, in dB per second.
const float kMeterFall = 24.0f;

// Appends iNumber's digits to oText at ioAt.
void AppendNumber(long long iNumber, char oText[], int& ioAt) {
	char digits[20];
	int count = 0;
	do {
		digits[count++] = static_cast<char>('0' + iNumber % 10);
		iNumber /= 10;
	} while (iNumber > 0 && count < 20);
	while (count > 0) {
		oText[ioAt++] = digits[--count];
	}
}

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
	  fStepLane(0),
	  fStepLaneWasEmpty(false),
	  fStepLaneClicked(false),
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
	  fDisplayInfo(JBox_MakePropertyRef(fCustomProperties, "display_info")),
	  fDisplayKept(JBox_MakePropertyRef(fCustomProperties, "display_kept")),
	  fDisplayStep(JBox_MakePropertyRef(fCustomProperties, "display_step")),
	  fDisplayDuration(JBox_MakePropertyRef(fCustomProperties, "display_duration")),
	  fDisplayLanes(JBox_MakePropertyRef(fCustomProperties, "display_lanes")),
	  // Not what any string can be, so the first writes happen.
	  fShownKeptLength(-1),
	  fShownStepLength(-1),
	  fShownDuration(-1),
	  fShownLanesLength(-1),
	  fShownPosition(-1),
	  fBatchesSinceDisplay(0),
	  // 30 ms, to stay clear of the host's 25.
	  fBatchesBetweenDisplays(static_cast<int>(0.03 * iSampleRate / kBatchSize) + 1),
	  fInLevel(0.0f),
	  fOutLevel(0.0f),
	  fLastInMeterFrame(-1),
	  fLastOutMeterFrame(-1),
	  fLastRunLightFrame(-1),
	  fLastRecLightFrame(-1),
	  fLastUndoLightFrame(-1),
	  fLastLoopLightFrame(-1) {
	std::memset(fStepPeaks, 0, sizeof(fStepPeaks));
	std::memset(fShownInfo, 0, sizeof(fShownInfo));
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		fLaneGain[lane] = 1.0f;
		fFadingGain[lane] = 1.0f;
		fLaneTurn[lane] = 0;
	}
}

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
	StoreDisplay();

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
		bool laneButton = diff.fPropertyTag >= kLaneHeldTag &&
			diff.fPropertyTag < kLaneHeldTag + kLaneButtonCount * Lanes::kCount;
		bool button = laneButton || diff.fPropertyTag == kRunHeldTag || diff.fPropertyTag == kRecHeldTag ||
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
		else if (laneButton) {
			const int which = static_cast<int>(diff.fPropertyTag - kLaneHeldTag);
			ClickLane(which / Lanes::kCount, which % Lanes::kCount);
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
				for (SLane& lane : loop.fLanes) {
					if (lane.fBase == slot) {
						lane.fBase = -1;
						ReleaseLane(lane);
						lane = SLane();
					}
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

void CLupo::ReleaseLane(SLane& ioLane) {
	Release(ioLane.fBase);
	Release(ioLane.fMerging);
	Release(ioLane.fCopyFrom);
}

void CLupo::ReleaseLoop(SLoop& ioLoop) {
	for (SLane& lane : ioLoop.fLanes) {
		ReleaseLane(lane);
	}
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
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		if (!IsLaneEmpty(iLoop, lane)) {
			return false;
		}
	}
	return true;
}

bool CLupo::IsLaneEmpty(int iLoop, int iLane) const {
	const SLane& lane = fLoops[iLoop].fLanes[iLane];
	return lane.fBase < 0 && lane.fMerging < 0 && lane.fCopyFrom < 0 &&
		!((fStep == kTakeStep || fStep == kOverdubStep) && fStepLoop == iLoop && fStepLane == iLane);
}

// The lane the next recording into loop iLoop goes into.
int CLupo::NextLane(int iLoop) const {
	bool empty[Lanes::kCount];
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		empty[lane] = IsLaneEmpty(iLoop, lane);
	}
	return Lanes::Next(empty, fLoops[iLoop].fSelected, fLoops[iLoop].fClicked);
}

bool CLupo::IsHeard(int iLoop, int iLane) const {
	bool muted[Lanes::kCount];
	bool soloed[Lanes::kCount];
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		muted[lane] = fLoops[iLoop].fLanes[lane].fMuted;
		soloed[lane] = fLoops[iLoop].fLanes[lane].fSoloed;
	}
	return Lanes::IsHeard(muted, soloed, iLane);
}

// Also during the fade after a recording.
bool CLupo::IsRecordingInto(int iLoop, int iLane) const {
	return (fRecording || (fRunning && fFadeOut > 0)) && fStepLoop == iLoop && fStepLane == iLane;
}

// A click on a button of one of the selected loop's lanes. Selecting a lane
// that was clicked already leaves the choice to the device again.
void CLupo::ClickLane(int iButton, int iLane) {
	const int loopIndex = fSelection.Selected();
	if (loopIndex < 0) {
		return;
	}
	SLoop& loop = fLoops[loopIndex];
	SLane& lane = loop.fLanes[iLane];
	switch (iButton) {
	case kLaneSelect:
		loop.fClicked = !(loop.fClicked && loop.fSelected == iLane);
		loop.fSelected = iLane;
		break;
	case kLaneReverse:
		lane.fReverseWanted = !lane.fReverseWanted;
		break;
	case kLaneMute:
		lane.fMuted = !lane.fMuted;
		break;
	case kLaneSolo:
		lane.fSoloed = !lane.fSoloed;
		break;
	default:
		break;
	}
}

// Lanes whose reverse button was clicked turn round, fading over if they are
// heard, unless they are being recorded into.
void CLupo::TurnLanes() {
	for (int loop = 0; loop < 8; ++loop) {
		for (int lane = 0; lane < Lanes::kCount; ++lane) {
			SLane& each = fLoops[loop].fLanes[lane];
			if (each.fReversed == each.fReverseWanted || IsRecordingInto(loop, lane)) {
				continue;
			}
			each.fReversed = each.fReverseWanted;
			if (loop == fVoiceLoop) {
				fLaneTurn[lane] = fFadeFrames;
			}
		}
	}
}

TJBox_Float64 CLupo::LoopLength(int iLoop) const {
	return fLoops[iLoop].fBars * fBarLength;
}

// Where in loop iLoop, as ticks from its start, a lane plays at song
// position iPosition. Backwards, it stays in step with the song: the loop's
// end is heard where its start would be (docs/adr/0009).
TJBox_Float64 CLupo::PositionIn(int iLoop, TJBox_Float64 iPosition, bool iReversed) const {
	const TJBox_Float64 length = LoopLength(iLoop);
	const TJBox_Float64 position = LoopClock::PositionInLoop(iPosition, length);
	const TJBox_UInt32 frames = fLoops[iLoop].fFrames;
	return iReversed && frames > 0 ? LoopClock::Reversed(position, length, length / frames) : position;
}

TJBox_UInt32 CLupo::FramesFor(int iBars) const {
	TJBox_UInt32 frames = LoopClock::FramesFor(iBars * fBarLength, fTicksPerFrame);
	const TJBox_UInt32 most = kMaxBlocks * kBlockFrames;
	return frames > most ? most : frames;
}

// Starts a take, in an empty loop, or an overdub in the selected loop, in its
// next lane; the step before is kept.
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
	const int lane = NextLane(loopIndex);
	fStepLaneWasEmpty = IsLaneEmpty(loopIndex, lane);
	fStep = take ? kTakeStep : kOverdubStep;
	std::memset(fStepPeaks, 0, sizeof(fStepPeaks));
	fStepLoop = loopIndex;
	fStepLane = lane;
	fStepLaneClicked = loop.fClicked;
	loop.fSelected = lane;
	loop.fClicked = false;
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
	Trace("Lupo: into lane ^0", lane + 1);
}

// Recording ends; with iFadeOut, it records on for a short fade, so that its
// end does not click.
void CLupo::StopRecording(bool iFadeOut) {
	fRecording = false;
	fStopAtBar = false;
	fFadeOut = iFadeOut && fStepLayer >= 0 ? fFadeFrames : 0;
	JBOX_TRACE("Lupo: recording stops");
}

// The step is kept: a layer recorded into an empty lane becomes the lane, one
// recorded onto a lane is added to it from now on, a piece per batch, and
// what a clear or a duplicate replaced is let go of.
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
		SLane& lane = loop.fLanes[fStepLane];
		if (fStepLaneWasEmpty) {
			lane.fBase = fStepLayer;
			std::memcpy(lane.fPeaks, fStepPeaks, sizeof(fStepPeaks));
		}
		else {
			if (lane.fMerging >= 0) {
				FinishMerge(lane, loop.fFrames);
			}
			lane.fMerging = fStepLayer;
			lane.fMerged = 0;
			// Near enough: the loudest of the two, not of their sum.
			for (int column = 0; column < kColumns; ++column) {
				if (fStepPeaks[column] > lane.fPeaks[column]) {
					lane.fPeaks[column] = fStepPeaks[column];
				}
			}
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
		std::memset(fStepPeaks, 0, sizeof(fStepPeaks));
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
		else {
			// The next recording goes into the same lane again.
			loop.fSelected = fStepLane;
			loop.fClicked = fStepLaneClicked;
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
	for (SLane& lane : source.fLanes) {
		if (lane.fMerging >= 0) {
			FinishMerge(lane, source.fFrames);
		}
		if (lane.fCopyFrom >= 0) {
			FinishCopy(lane, source.fFrames);
		}
	}
	if (IsEmpty(iSource) && IsEmpty(iDestination)) {
		return;
	}
	fStep = kDuplicateStep;
	fStepLoop = iDestination;
	fStepBefore = fLoops[iDestination];
	SLoop copy;
	bool copied = false;
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		const SLane& original = source.fLanes[lane];
		SLane& each = copy.fLanes[lane];
		each.fReversed = original.fReversed;
		each.fReverseWanted = original.fReverseWanted;
		each.fMuted = original.fMuted;
		each.fSoloed = original.fSoloed;
		// A source still being copied itself, its memory not yet there, is
		// copied from what it is a copy of.
		const int from = original.fCopyFrom >= 0 ? original.fCopyFrom : original.fBase;
		if (IsReady(from)) {
			each.fBase = RequestSlot(source.fFrames);
			each.fCopyFrom = from;
			Use(from);
			std::memcpy(each.fPeaks, original.fPeaks, sizeof(each.fPeaks));
			copied = true;
		}
	}
	if (copied) {
		copy.fFrames = source.fFrames;
		copy.fBars = source.fBars;
		copy.fSelected = source.fSelected;
	}
	else {
		copy = SLoop();
	}
	fLoops[iDestination] = copy;
	TJBox_Value values[] = { JBox_MakeNumber(iSource + 1), JBox_MakeNumber(iDestination + 1) };
	JBOX_TRACEVALUES("Lupo: duplicate loop ^0 onto loop ^1", values, 2);
}

void CLupo::FinishMerge(SLane& ioLane, TJBox_UInt32 iFrames) {
	// An overdub on a duplicate is added once the copy is done.
	if (ioLane.fCopyFrom >= 0) {
		FinishCopy(ioLane, iFrames);
	}
	if (IsReady(ioLane.fBase) && IsReady(ioLane.fMerging)) {
		float* base = fSlots[ioLane.fBase].fBuffer->Samples();
		const float* layer = fSlots[ioLane.fMerging].fBuffer->Samples();
		for (TJBox_UInt32 i = 2 * ioLane.fMerged; i < 2 * iFrames; ++i) {
			base[i] += layer[i];
		}
	}
	Release(ioLane.fMerging);
	ioLane.fMerging = -1;
	ioLane.fMerged = 0;
}

// Copies a duplicate's source into its memory up to iEnd of iFrames.
void CLupo::CopyPiece(SLane& ioLane, TJBox_UInt32 iEnd, TJBox_UInt32 iFrames) {
	if (!IsReady(ioLane.fBase) || !IsReady(ioLane.fCopyFrom)) {
		return;
	}
	float* copy = fSlots[ioLane.fBase].fBuffer->Samples();
	const float* source = fSlots[ioLane.fCopyFrom].fBuffer->Samples();
	for (TJBox_UInt32 i = 2 * ioLane.fCopied; i < 2 * iEnd; ++i) {
		copy[i] = source[i];
	}
	ioLane.fCopied = iEnd;
	if (iEnd >= iFrames) {
		Release(ioLane.fCopyFrom);
		ioLane.fCopyFrom = -1;
		ioLane.fCopied = 0;
	}
}

void CLupo::FinishCopy(SLane& ioLane, TJBox_UInt32 iFrames) {
	CopyPiece(ioLane, iFrames, iFrames);
}

// One batch's worth of adding overdubs to their lanes and of copying
// duplicates, for one lane at a time.
void CLupo::Merge() {
	for (SLoop& loop : fLoops) {
		for (SLane& lane : loop.fLanes) {
			if (lane.fCopyFrom >= 0) {
				if (!IsReady(lane.fBase) || !IsReady(lane.fCopyFrom)) {
					continue;
				}
				const TJBox_UInt32 end = lane.fCopied + kMergeFrames;
				CopyPiece(lane, end < loop.fFrames ? end : loop.fFrames, loop.fFrames);
				return;
			}
			if (lane.fMerging < 0 || !IsReady(lane.fBase) || !IsReady(lane.fMerging)) {
				continue;
			}
			const TJBox_UInt32 end = lane.fMerged + kMergeFrames;
			if (end >= loop.fFrames) {
				FinishMerge(lane, loop.fFrames);
				return;
			}
			float* base = fSlots[lane.fBase].fBuffer->Samples();
			const float* layer = fSlots[lane.fMerging].fBuffer->Samples();
			for (TJBox_UInt32 i = 2 * lane.fMerged; i < 2 * end; ++i) {
				base[i] += layer[i];
			}
			lane.fMerged = end;
			return;
		}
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
			std::memcpy(fFadingGain, fLaneGain, sizeof(fFadingGain));
			fFadingLeft = fFadeFrames;
		}
		fVoiceLoop = loop;
		fVoiceFade = 0;
		for (int lane = 0; lane < Lanes::kCount; ++lane) {
			fLaneGain[lane] = loop >= 0 && IsHeard(loop, lane) ? 1.0f : 0.0f;
			fLaneTurn[lane] = 0;
		}
		if (fRecording) {
			fWriter.Restart();
		}
	}
	TurnLanes();
}

// What a lane holds at a frame, apart from the step's layer.
float CLupo::KeptSampleAt(const SLane& iLane, TJBox_UInt32 iFrame, int iChannel) {
	float sample = 0.0f;
	if (iLane.fCopyFrom >= 0 && iFrame >= iLane.fCopied) {
		// Not copied yet: the source's memory, until the copy has its own.
		if (IsReady(iLane.fCopyFrom)) {
			sample += fSlots[iLane.fCopyFrom].fBuffer->Samples()[2 * iFrame + iChannel];
		}
	}
	else if (IsReady(iLane.fBase)) {
		sample += fSlots[iLane.fBase].fBuffer->Samples()[2 * iFrame + iChannel];
	}
	if (iFrame >= iLane.fMerged && IsReady(iLane.fMerging)) {
		sample += fSlots[iLane.fMerging].fBuffer->Samples()[2 * iFrame + iChannel];
	}
	return sample;
}

float CLupo::SampleAt(int iLoop, int iLane, TJBox_UInt32 iFrame, int iChannel) {
	float sample = KeptSampleAt(fLoops[iLoop].fLanes[iLane], iFrame, iChannel);
	if (iLoop == fStepLoop && iLane == fStepLane && IsReady(fStepLayer)) {
		sample += fSlots[fStepLayer].fBuffer->Samples()[2 * iFrame + iChannel];
	}
	return sample;
}

// A loop plays as fast as the song's tempo is to the tempo it was recorded
// at, like tape (docs/adr/0005).
void CLupo::Read(int iLoop, int iLane, TJBox_Float64 iPosition, bool iReversed, float& oLeft, float& oRight) {
	oLeft = 0.0f;
	oRight = 0.0f;
	if (iLoop < 0) {
		return;
	}
	const TJBox_UInt32 frames = fLoops[iLoop].fFrames;
	const TJBox_Float64 length = LoopLength(iLoop);
	if (frames == 0 || length <= 0.0 || IsLaneEmpty(iLoop, iLane)) {
		return;
	}
	const TJBox_Float64 position = PositionIn(iLoop, iPosition, iReversed);
	const TJBox_Float64 recordedTicksPerFrame = length / frames;
	const TJBox_Float64 speed = fTicksPerFrame / recordedTicksPerFrame;
	if (std::fabs(speed - 1.0) < kSameTempo) {
		TJBox_UInt32 frame = LoopClock::FrameAt(position, length, frames);
		oLeft = SampleAt(iLoop, iLane, frame, 0);
		oRight = SampleAt(iLoop, iLane, frame, 1);
		return;
	}
	const TJBox_Float64 exact = position / recordedTicksPerFrame;
	TJBox_UInt32 first = static_cast<TJBox_UInt32>(exact);
	if (first >= frames) {
		first = frames - 1;
	}
	const float part = static_cast<float>(exact - first);
	const TJBox_UInt32 second = first + 1 < frames ? first + 1 : 0;
	oLeft = SampleAt(iLoop, iLane, first, 0) * (1.0f - part) + SampleAt(iLoop, iLane, second, 0) * part;
	oRight = SampleAt(iLoop, iLane, first, 1) * (1.0f - part) + SampleAt(iLoop, iLane, second, 1) * part;
}

// Off: nothing comes out. Bypassed: the input, unchanged, as for any Reason
// effect. On: the input if THRU is on, and the selected loop. A mono input,
// on the left alone, comes out on the left alone (docs/adr/0001).
void CLupo::RenderAudio(TJBox_Int32 iOnOffBypass) {
	if (iOnOffBypass == kJBox_EnabledOff) {
		StoreMeters(0.0f, 0.0f);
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
		float peak = 0.0f;
		for (TJBox_UInt32 i = 0; i < kBatchSize; ++i) {
			peak = std::fmax(peak, std::fmax(std::fabs(inLeft[i]), std::fabs(inRight[i])));
		}
		StoreMeters(peak, peak);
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
	bool heard[Lanes::kCount] = {};
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		heard[lane] = fVoiceLoop >= 0 && IsHeard(fVoiceLoop, lane);
	}
	const float fadeStep = 1.0f / fFadeFrames;
	TJBox_AudioSample outLeft[kBatchSize];
	TJBox_AudioSample outRight[kBatchSize];
	float inPeak = 0.0f;
	float outPeak = 0.0f;
	for (TJBox_UInt32 i = 0; i < kBatchSize; ++i) {
		inPeak = std::fmax(inPeak, std::fmax(std::fabs(inLeft[i]), std::fabs(inRight[i])) * inputGain);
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
			float fade = fVoiceFade < fFadeFrames ? static_cast<float>(fVoiceFade) / fFadeFrames : 1.0f;
			if (fVoiceFade < fFadeFrames) {
				++fVoiceFade;
			}
			for (int lane = 0; lane < Lanes::kCount; ++lane) {
				float& gain = fLaneGain[lane];
				gain = heard[lane] ? std::fmin(gain + fadeStep, 1.0f) : std::fmax(gain - fadeStep, 0.0f);
				if (gain <= 0.0f) {
					fLaneTurn[lane] = 0;
					continue;
				}
				const bool reversed = fLoops[fVoiceLoop].fLanes[lane].fReversed;
				Read(fVoiceLoop, lane, position, reversed, loopLeft, loopRight);
				if (fLaneTurn[lane] > 0) {
					float oldLeft;
					float oldRight;
					Read(fVoiceLoop, lane, position, !reversed, oldLeft, oldRight);
					const float old = static_cast<float>(fLaneTurn[lane]) / fFadeFrames;
					--fLaneTurn[lane];
					loopLeft += (oldLeft - loopLeft) * old;
					loopRight += (oldRight - loopRight) * old;
				}
				left += loopLeft * loopGain * fade * gain;
				right += loopRight * loopGain * fade * gain;
			}
		}
		if (fFadingLeft > 0) {
			float fade = static_cast<float>(fFadingLeft) / fFadeFrames;
			--fFadingLeft;
			for (int lane = 0; lane < Lanes::kCount; ++lane) {
				if (fFadingGain[lane] <= 0.0f) {
					continue;
				}
				Read(fFadingLoop, lane, fFadingPosition, fLoops[fFadingLoop].fLanes[lane].fReversed, loopLeft, loopRight);
				left += loopLeft * loopGain * fade * fFadingGain[lane];
				right += loopRight * loopGain * fade * fFadingGain[lane];
			}
			fFadingPosition += fTicksPerFrame;
		}
		outLeft[i] = left;
		outRight[i] = right;
		outPeak = std::fmax(outPeak, std::fmax(std::fabs(left), std::fabs(right)));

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
			// Into a reversed lane it is recorded backwards, so that it is
			// heard the way it was played.
			const bool reversed = loop.fLanes[fStepLane].fReversed;
			TJBox_UInt32 frame = LoopClock::FrameAt(PositionIn(fStepLoop, position, reversed), length, loop.fFrames);
			float* layer = fSlots[fStepLayer].fBuffer->Samples();
			fWriter.Write(layer, loop.fFrames, frame, inLeft[i], inRight[i], gain, reversed);
			NotePeak(fStepPeaks, loop.fFrames, frame, layer[2 * frame], layer[2 * frame + 1]);
		}
	}
	if (leftOut) {
		JBox_SetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioOutLeft, kJBox_AudioOutputBuffer), 0, kBatchSize, outLeft);
	}
	if (rightOut) {
		JBox_SetDSPBufferData(JBox_LoadMOMPropertyByTag(fAudioOutRight, kJBox_AudioOutputBuffer), 0, kBatchSize, outRight);
	}
	StoreMeters(inPeak, outPeak);
}

// The loudest moment so far in a column of the step's overview.
void CLupo::NotePeak(unsigned char ioPeaks[], TJBox_UInt32 iFrames, TJBox_UInt32 iFrame, float iLeft, float iRight) {
	if (iFrames == 0) {
		return;
	}
	const int column = static_cast<int>(static_cast<TJBox_UInt64>(iFrame) * kColumns / iFrames);
	float level = std::fmax(std::fabs(iLeft), std::fabs(iRight));
	if (level > 1.0f) {
		level = 1.0f;
	}
	// The square root shows quiet parts better.
	const unsigned char peak = static_cast<unsigned char>(std::sqrt(level) * kPeakTop + 0.5f);
	if (column < kColumns && peak > ioPeaks[column]) {
		ioPeaks[column] = peak;
	}
}

// Each meter lights as many lights as its level reaches, and falls back
// slowly.
void CLupo::StoreMeters(float iIn, float iOut) {
	const float fall = std::pow(10.0f, -kMeterFall / 20.0f * kBatchSize / static_cast<float>(fSampleRate));
	fInLevel = std::fmax(iIn, fInLevel * fall);
	fOutLevel = std::fmax(iOut, fOutLevel * fall);
	const float levels[2] = { fInLevel, fOutLevel };
	int* shown[2] = { &fLastInMeterFrame, &fLastOutMeterFrame };
	const TJBox_Tag tags[2] = { kInMeterFrameTag, kOutMeterFrameTag };
	for (int meter = 0; meter < 2; ++meter) {
		const float dB = levels[meter] > 1e-6f ? 20.0f * std::log10(levels[meter]) : -120.0f;
		int lit = 0;
		while (lit < kMeterLights && dB >= kMeterLevels[lit]) {
			++lit;
		}
		if (lit != *shown[meter]) {
			JBox_StoreMOMPropertyAsNumber(fCustomProperties, tags[meter], lit);
			*shown[meter] = lit;
		}
	}
}

// What the display shows of the selected loop (motherboard_def.lua): its
// number, bars, state and whether its step can be undone; the overviews of
// what it keeps and of the step's layer; how long it lasts now; and where
// it plays.
void CLupo::StoreDisplay() {
	if (++fBatchesSinceDisplay < fBatchesBetweenDisplays) {
		return;
	}
	fBatchesSinceDisplay = 0;
	const int loopIndex = fSelection.Selected();
	const bool empty = loopIndex < 0 || IsEmpty(loopIndex);
	const SLoop* loop = loopIndex >= 0 ? &fLoops[loopIndex] : nullptr;

	char info[32];
	int at = 0;
	AppendNumber(loopIndex + 1, info, at);
	info[at++] = ';';
	AppendNumber(loop != nullptr && !empty ? loop->fBars : 0, info, at);
	info[at++] = ';';
	char state = 'P';
	if (loopIndex < 0) {
		state = 'N';
	}
	else if (fRecording && fStepLoop == loopIndex) {
		state = fStep == kTakeStep ? 'T' : 'O';
	}
	else if ((fArmed || fStartAtBar) && !fRecording) {
		state = 'A';
	}
	else if (empty) {
		state = 'E';
	}
	else if (!fRunning) {
		state = 'S';
	}
	info[at++] = state;
	info[at++] = ';';
	info[at++] = fStep != kNoStep && fStepLoop == loopIndex ? 'U' : '-';
	info[at] = 0;
	if (std::strcmp(info, fShownInfo) != 0) {
		JBox_SetRTStringData(fDisplayInfo, static_cast<TJBox_SizeT>(at), reinterpret_cast<const TJBox_UInt8*>(info));
		std::memcpy(fShownInfo, info, at + 1);
	}

	char kept[Lanes::kCount * kColumns];
	const int keptLength = empty ? 0 : Lanes::kCount * kColumns;
	for (int column = 0; column < keptLength; ++column) {
		kept[column] = static_cast<char>('0' + loop->fLanes[column / kColumns].fPeaks[column % kColumns]);
	}
	if (keptLength != fShownKeptLength || std::memcmp(kept, fShownKept, keptLength) != 0) {
		JBox_SetRTStringData(fDisplayKept, static_cast<TJBox_SizeT>(keptLength), reinterpret_cast<const TJBox_UInt8*>(kept));
		std::memcpy(fShownKept, kept, keptLength);
		fShownKeptLength = keptLength;
	}

	char step[kColumns];
	const bool layered = (fStep == kTakeStep || fStep == kOverdubStep) && fStepLoop == loopIndex && loopIndex >= 0;
	const int stepLength = layered ? kColumns : 0;
	for (int column = 0; column < stepLength; ++column) {
		step[column] = static_cast<char>('0' + fStepPeaks[column]);
	}
	if (stepLength != fShownStepLength || std::memcmp(step, fShownStep, stepLength) != 0) {
		JBox_SetRTStringData(fDisplayStep, static_cast<TJBox_SizeT>(stepLength), reinterpret_cast<const TJBox_UInt8*>(step));
		std::memcpy(fShownStep, step, stepLength);
		fShownStepLength = stepLength;
	}

	// Two characters for each lane (motherboard_def.lua).
	char lanes[2 * Lanes::kCount];
	const int lanesLength = loop != nullptr ? 2 * Lanes::kCount : 0;
	if (loop != nullptr) {
		const bool recording = fRecording && fStepLoop == loopIndex;
		const int next = recording && !loop->fClicked ? fStepLane : NextLane(loopIndex);
		for (int lane = 0; lane < Lanes::kCount; ++lane) {
			const SLane& each = loop->fLanes[lane];
			lanes[2 * lane] = static_cast<char>('0' + (each.fReverseWanted ? 1 : 0) + (each.fMuted ? 2 : 0) +
				(each.fSoloed ? 4 : 0) + (IsHeard(loopIndex, lane) ? 8 : 0));
			lanes[2 * lane + 1] = static_cast<char>('0' + (IsLaneEmpty(loopIndex, lane) ? 1 : 0) +
				(recording && fStepLane == lane ? 2 : 0) + (layered && fStepLane == lane ? 4 : 0) +
				(next == lane ? 8 : 0) + (each.fReversed ? 16 : 0));
		}
	}
	if (lanesLength != fShownLanesLength || std::memcmp(lanes, fShownLanes, lanesLength) != 0) {
		JBox_SetRTStringData(fDisplayLanes, static_cast<TJBox_SizeT>(lanesLength), reinterpret_cast<const TJBox_UInt8*>(lanes));
		std::memcpy(fShownLanes, lanes, lanesLength);
		fShownLanesLength = lanesLength;
	}
	const TJBox_Float64 length = empty ? 0.0 : LoopLength(loopIndex);
	const long long duration = length > 0.0 && fTicksPerFrame > 0.0
		? static_cast<long long>(length / fTicksPerFrame / fSampleRate * 1e6) : 0;
	if (duration != fShownDuration) {
		char digits[24];
		int count = 0;
		AppendNumber(duration, digits, count);
		JBox_SetRTStringData(fDisplayDuration, static_cast<TJBox_SizeT>(count), reinterpret_cast<const TJBox_UInt8*>(digits));
		fShownDuration = duration;
	}

	int position = 0;
	if (fRunning && length > 0.0) {
		// 1 at the loop's start to 4096 at its end.
		position = 1 + static_cast<int>(LoopClock::PositionInLoop(fPosition, length) / length * (kLastPosition - 1));
	}
	if (position != fShownPosition) {
		JBox_StoreMOMPropertyAsNumber(fCustomProperties, kDisplayPositionTag, position);
		fShownPosition = position;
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
