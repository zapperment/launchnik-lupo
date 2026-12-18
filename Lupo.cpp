#include "Lupo.h"

#include "Tags.h"

namespace {

const TJBox_UInt32 kBatchSize = 64;

bool IsPress(const TJBox_PropertyDiff& iDiff) {
	return JBox_GetBoolean(iDiff.fCurrentValue);
}

void Copy(TJBox_ObjectRef iFrom, TJBox_ObjectRef iTo) {
	TJBox_AudioSample samples[kBatchSize];
	TJBox_Value in = JBox_LoadMOMPropertyByTag(iFrom, kJBox_AudioInputBuffer);
	JBox_GetDSPBufferData(in, 0, kBatchSize, samples);
	TJBox_Value out = JBox_LoadMOMPropertyByTag(iTo, kJBox_AudioOutputBuffer);
	JBox_SetDSPBufferData(out, 0, kBatchSize, samples);
}

bool IsConnected(TJBox_ObjectRef iSocket, TJBox_Tag iTag) {
	return JBox_GetBoolean(JBox_LoadMOMPropertyByTag(iSocket, iTag));
}

}

CLupo::CLupo(TJBox_Float64 iSampleRate)
	: fSampleRate(iSampleRate),
	  fBatches(0),
	  fCustomProperties(JBox_GetMotherboardObjectRef("/custom_properties")),
	  fTransport(JBox_GetMotherboardObjectRef("/transport")),
	  fAudioInLeft(JBox_GetMotherboardObjectRef("/audio_inputs/left")),
	  fAudioInRight(JBox_GetMotherboardObjectRef("/audio_inputs/right")),
	  fAudioOutLeft(JBox_GetMotherboardObjectRef("/audio_outputs/left")),
	  fAudioOutRight(JBox_GetMotherboardObjectRef("/audio_outputs/right")),
	  fControlIn(JBox_GetMotherboardObjectRef("/cv_inputs/control")),
	  fLoopIn(JBox_GetMotherboardObjectRef("/cv_inputs/loop")),
	  fRunning(false),
	  fRec(false),
	  fArmed(false),
	  fLastRunLightFrame(-1),
	  fLastRecLightFrame(-1),
	  fLastUndoLightFrame(-1),
	  fLastLoopLightFrame(-1) {}

void CLupo::RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	HandleInputs(HandleDiffs(iPropertyDiffs, iDiffCount));
	TJBox_Int32 onOffBypass = static_cast<TJBox_Int32>(
		JBox_LoadMOMPropertyAsNumber(fCustomProperties, kJBox_CustomPropertiesOnOffBypass));
	RenderAudio(onOffBypass);
	StoreLights(onOffBypass == kJBox_EnabledOn);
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
			(diff.fPropertyTag >= kLoopHeldTag && diff.fPropertyTag < kLoopHeldTag + 8);
		if (diff.fObjectRef != fCustomProperties || !button || !IsPress(diff)) {
			continue;
		}
		if (diff.fPropertyTag == kRunHeldTag) {
			fRunning = !fRunning;
		}
		else if (diff.fPropertyTag == kRecHeldTag) {
			fRec = !fRec;
		}
		else if (diff.fPropertyTag >= kLoopHeldTag && diff.fPropertyTag < kLoopHeldTag + 8) {
			clicked = static_cast<int>(diff.fPropertyTag - kLoopHeldTag);
		}
	}
	return clicked;
}

// The loop input and the control input, once a batch. What Launchnik's
// messages will do to the loops is only traced for now.
void CLupo::HandleInputs(int iClicked) {
	bool loopIn = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fLoopIn, kJBox_CVInputConnected));
	double loopValue = loopIn ? JBox_LoadMOMPropertyAsNumber(fLoopIn, kJBox_CVInputValue) : 0.0;
	if (fSelection.Update(iClicked, loopIn, loopValue)) {
		TJBox_Value values[] = { JBox_MakeNumber(fSelection.Selected() + 1) };
		JBOX_TRACEVALUES("Lupo: selected loop ^0", values, 1);
	}

	bool controlIn = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fControlIn, kJBox_CVInputConnected));
	float controlValue = controlIn ? static_cast<float>(JBox_LoadMOMPropertyAsNumber(fControlIn, kJBox_CVInputValue)) : 0.0f;
	fControl.Receive(controlIn, controlValue);
	switch (fControl.RecordMessage()) {
	case CControlInput::kRecordArmed: {
		fArmed = true;
		TJBox_Value values[] = { JBox_MakeNumber(fControl.RecordBars()) };
		JBOX_TRACEVALUES("Lupo: record armed, ^0 bars", values, 1);
		break;
	}
	case CControlInput::kRecord:
		fArmed = false;
		fRec = true;
		JBOX_TRACE("Lupo: record");
		break;
	case CControlInput::kRecordStop:
		fArmed = false;
		fRec = false;
		JBOX_TRACE("Lupo: record stop");
		break;
	default:
		break;
	}
	if (fControl.LoopToClear() >= 0) {
		TJBox_Value values[] = { JBox_MakeNumber(fControl.LoopToClear() + 1) };
		JBOX_TRACEVALUES("Lupo: clear loop ^0", values, 1);
	}
	if (fControl.DuplicateSource() >= 0) {
		TJBox_Value values[] = { JBox_MakeNumber(fControl.DuplicateSource() + 1), JBox_MakeNumber(fControl.DuplicateDestination() + 1) };
		JBOX_TRACEVALUES("Lupo: duplicate loop ^0 onto loop ^1", values, 2);
	}
	if (fControl.UndoRequested()) {
		JBOX_TRACE("Lupo: undo");
	}
}

// Off: nothing comes out. Bypassed: the input, unchanged, as for any Reason
// effect. On: the input if THRU is on, the loops (none yet) always. A mono
// input, on the left alone, comes out on the left alone (docs/adr/0001).
void CLupo::RenderAudio(TJBox_Int32 iOnOffBypass) {
	if (iOnOffBypass == kJBox_EnabledOff) {
		return;
	}
	bool thru = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fCustomProperties, kThruTag));
	if (iOnOffBypass == kJBox_EnabledOn && !thru) {
		return;
	}
	bool leftIn = IsConnected(fAudioInLeft, kJBox_AudioInputConnected);
	bool rightIn = IsConnected(fAudioInRight, kJBox_AudioInputConnected);
	if (leftIn && IsConnected(fAudioOutLeft, kJBox_AudioOutputConnected)) {
		Copy(fAudioInLeft, fAudioOutLeft);
	}
	if (rightIn && IsConnected(fAudioOutRight, kJBox_AudioOutputConnected)) {
		Copy(fAudioInRight, fAudioOutRight);
	}
}

// The buttons look inactive while the device is off or bypassed.
void CLupo::StoreLights(bool iActive) {
	int run = iActive ? (fRunning ? 1 : 0) : 2;
	// REC flashes while armed, changing every quarter of a second.
	++fBatches;
	const TJBox_UInt64 quarter = static_cast<TJBox_UInt64>(fSampleRate / 4 / kBatchSize) + 1;
	bool flash = (fBatches / quarter) % 2 == 0;
	int rec = iActive ? ((fRec || (fArmed && flash)) ? 1 : 0) : 2;
	int undo = 2;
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
