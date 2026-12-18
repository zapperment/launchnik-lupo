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
	  fCustomProperties(JBox_GetMotherboardObjectRef("/custom_properties")),
	  fTransport(JBox_GetMotherboardObjectRef("/transport")),
	  fAudioInLeft(JBox_GetMotherboardObjectRef("/audio_inputs/left")),
	  fAudioInRight(JBox_GetMotherboardObjectRef("/audio_inputs/right")),
	  fAudioOutLeft(JBox_GetMotherboardObjectRef("/audio_outputs/left")),
	  fAudioOutRight(JBox_GetMotherboardObjectRef("/audio_outputs/right")),
	  fRunning(false),
	  fRec(false),
	  fSelectedLoop(1),
	  fLastRunLightFrame(-1),
	  fLastRecLightFrame(-1),
	  fLastUndoLightFrame(-1),
	  fLastLoopLightFrame(-1) {}

void CLupo::RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	HandleDiffs(iPropertyDiffs, iDiffCount);
	TJBox_Int32 onOffBypass = static_cast<TJBox_Int32>(
		JBox_LoadMOMPropertyAsNumber(fCustomProperties, kJBox_CustomPropertiesOnOffBypass));
	RenderAudio(onOffBypass);
	StoreLights(onOffBypass == kJBox_EnabledOn);
}

void CLupo::HandleDiffs(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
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
			fSelectedLoop = static_cast<int>(diff.fPropertyTag - kLoopHeldTag) + 1;
		}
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
	int rec = iActive ? (fRec ? 1 : 0) : 2;
	int undo = 2;
	int loop = fSelectedLoop;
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
