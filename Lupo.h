#pragma once

#include "Jukebox.h"

#include "ControlInput.h"
#include "LayerWriter.h"
#include "LoopBuffer.h"
#include "LoopSelection.h"
#include "Tags.h"

// Vocabulary follows GLOSSARY.md.
//
// The device's realtime state: it records takes and overdubs into its eight
// loops and plays the selected one in step with the song, passes its input
// on as THRU says, follows the loop input and Launchnik's messages, and
// remembers one step to undo. Clear and duplicate come next; until then
// they are only traced.
//
// Every recording goes into a layer of its own, which starts out silent, so
// that undoing it is dropping the layer. When the next step begins, a
// take's layer becomes its loop, and an overdub's layer is added to its
// loop a piece per batch (docs/adr/0006).
class CLupo {
public:
	explicit CLupo(TJBox_Float64 iSampleRate);

	void RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);

private:
	// A memory slot (docs/adr/0002).
	enum ESlotState {
		kFree,
		// Asked for; the realtime controller has not made it yet.
		kRequested,
		kReady
	};
	struct SSlot {
		ESlotState fState = kFree;
		TJBox_UInt32 fSerial = 0;
		// Frames asked for, rounded up to whole blocks.
		TJBox_UInt32 fCapacity = 0;
		// This batch's pointer, while ready.
		SLoopBuffer* fBuffer = nullptr;
	};

	struct SLoop {
		// The slot holding what is kept, or -1 for none.
		int fBase = -1;
		// The slot of an overdub still being added to fBase, or -1, and
		// how many frames have been added.
		int fMerging = -1;
		TJBox_UInt32 fMerged = 0;
		// Frames played, at the tempo the take was recorded at, and bars.
		TJBox_UInt32 fFrames = 0;
		int fBars = 0;
	};

	enum ESource {
		kNoSource,
		kLaunchnik,
		kPanel
	};

	// Returns the loop button clicked in this batch, 0 to 7, or -1.
	int HandleDiffs(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);
	void HandleInputs(int iClicked);
	void UpdateSlots();
	void UpdatePosition();
	void Merge();
	void RenderAudio(TJBox_Int32 iOnOffBypass);
	void StoreLights(bool iActive);

	int RequestSlot(TJBox_UInt32 iFrames);
	void FreeSlot(int iSlot);
	bool IsReady(int iSlot) const;
	void AskForSpare(int iBars);
	int TakeSpare(TJBox_UInt32 iFrames);

	bool IsEmpty(int iLoop) const;
	TJBox_Float64 LoopLength(int iLoop) const;
	TJBox_UInt32 FramesFor(int iBars) const;
	void StartRecording(ESource iSource, int iBars);
	void StopRecording(bool iFadeOut);
	void EndStep();
	void Undo();
	void FinishMerge(SLoop& ioLoop);

	// What loop iLoop plays at song position iPosition, left and right.
	void Read(int iLoop, TJBox_Float64 iPosition, float& oLeft, float& oRight);
	float SampleAt(const SLoop& iLoop, int iLoopIndex, TJBox_UInt32 iFrame, int iChannel);
	TJBox_Int32 BarLength() const;
	TJBox_Float64 Level(TJBox_Tag iTag) const;

	TJBox_Float64 fSampleRate;
	// Frames of an anti-click fade.
	TJBox_UInt32 fFadeFrames;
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
	SSlot fSlots[kBufferSlots];
	SLoop fLoops[8];

	// This batch's tempo, as ticks per frame, and bar length.
	TJBox_Float64 fTicksPerFrame;
	TJBox_Float64 fBarLength;

	// Running: with Reason's transport, or on its own after RUN while Reason
	// is stopped; RUN pauses it while Reason plays (GLOSSARY.md, RUN).
	bool fRunning;
	bool fWasRunning;
	bool fWasFollowing;
	// Whether it follows Reason's transport, and the song position at the
	// start of this batch, Reason's or its own.
	bool fFollowing;
	TJBox_Float64 fPosition;
	TJBox_Float64 fOwnPosition;
	TJBox_Float64 fPreviousPosition;

	// The step: the loop it changed and its layer (a slot, or -1), and
	// whether it is a take.
	int fStepLoop;
	int fStepLayer;
	bool fStepTake;
	// Memory asked for ahead of a recording, or -1.
	int fSpare;

	// Recording: what started it, the bars an empty loop gets, and changes
	// waiting for the next bar (REC on the panel).
	bool fRecording;
	ESource fSource;
	int fSourceBars;
	bool fStartAtBar;
	bool fStopAtBar;
	bool fArmed;
	CLayerWriter fWriter;
	// Frames into the fade at the start of a recording, and frames left of
	// the one after its end.
	TJBox_UInt32 fFadeIn;
	TJBox_UInt32 fFadeOut;
	bool fUndoClicked;

	// The loop playing, the frames into its fade-in, and the loop fading
	// out, where it is and the frames left of its fade.
	int fVoiceLoop;
	TJBox_UInt32 fVoiceFade;
	int fFadingLoop;
	TJBox_Float64 fFadingPosition;
	TJBox_UInt32 fFadingLeft;

	int fLastRunLightFrame;
	int fLastRecLightFrame;
	int fLastUndoLightFrame;
	int fLastLoopLightFrame;
};
