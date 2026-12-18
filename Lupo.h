#pragma once

#include "Jukebox.h"

// The device's realtime state. For now it passes its input on as THRU says
// and shows on its buttons what they would do; loops come later (see
// GLOSSARY.md and docs/adr).
class CLupo {
public:
	explicit CLupo(TJBox_Float64 iSampleRate);

	void RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);

private:
	void HandleDiffs(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);
	void RenderAudio(TJBox_Int32 iOnOffBypass);
	void StoreLights(bool iActive);

	// Not used yet: loops will be sized by it.
	[[maybe_unused]] TJBox_Float64 fSampleRate;
	TJBox_ObjectRef fCustomProperties;
	TJBox_ObjectRef fTransport;
	TJBox_ObjectRef fAudioInLeft;
	TJBox_ObjectRef fAudioInRight;
	TJBox_ObjectRef fAudioOutLeft;
	TJBox_ObjectRef fAudioOutRight;

	// Running: with Reason's transport, or on its own after RUN while Reason
	// is stopped; RUN pauses it while Reason plays (GLOSSARY.md, RUN).
	bool fRunning;
	// Whether REC is on. Nothing is recorded yet.
	bool fRec;
	// 0 for none, else 1 to 8.
	int fSelectedLoop;

	int fLastRunLightFrame;
	int fLastRecLightFrame;
	int fLastUndoLightFrame;
	int fLastLoopLightFrame;
};
