#pragma once

#include "Jukebox.h"

#include "ControlInput.h"
#include "LoopSelection.h"

// The device's realtime state. For now it passes its input on as THRU says,
// follows the loop input and Launchnik's record messages, and shows on its
// buttons what they would do; recording and the loops come next (see
// GLOSSARY.md and docs/adr).
class CLupo {
public:
	explicit CLupo(TJBox_Float64 iSampleRate);

	void RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);

private:
	// Returns the loop button clicked in this batch, 0 to 7, or -1.
	int HandleDiffs(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);
	void HandleInputs(int iClicked);
	void RenderAudio(TJBox_Int32 iOnOffBypass);
	void StoreLights(bool iActive);

	TJBox_Float64 fSampleRate;
	// Batches rendered, for flashing lights.
	TJBox_UInt64 fBatches;
	TJBox_ObjectRef fCustomProperties;
	TJBox_ObjectRef fTransport;
	TJBox_ObjectRef fAudioInLeft;
	TJBox_ObjectRef fAudioInRight;
	TJBox_ObjectRef fAudioOutLeft;
	TJBox_ObjectRef fAudioOutRight;
	TJBox_ObjectRef fControlIn;
	TJBox_ObjectRef fLoopIn;

	CControlInput fControl;
	CLoopSelection fSelection;

	// Running: with Reason's transport, or on its own after RUN while Reason
	// is stopped; RUN pauses it while Reason plays (GLOSSARY.md, RUN).
	bool fRunning;
	// Whether REC is on, and whether Launchnik has armed it. Nothing is
	// recorded yet.
	bool fRec;
	bool fArmed;

	int fLastRunLightFrame;
	int fLastRecLightFrame;
	int fLastUndoLightFrame;
	int fLastLoopLightFrame;
};
