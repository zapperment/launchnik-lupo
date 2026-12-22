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
// remembers one step to undo: a take, an overdub, a clear or a duplicate.
//
// Every recording goes into a layer of its own, which starts out silent, so
// that undoing it is dropping the layer. When the next step begins, a
// take's layer becomes its loop, and an overdub's layer is added to its
// loop a piece per batch. A cleared loop, and a duplicate's destination,
// keep their memory until the step is no longer the step. A duplicate gets
// memory of its own and is copied into it a piece per batch, playing from
// its source until then (docs/adr/0006). Memory slots count who uses them,
// and are given back when no one does.
class CLupo {
public:
	// The display's overview of a loop: this many columns, each the loudest
	// moment in it as a character from '0' (silence) to '0' + kPeakTop
	// (docs/adr/0004).
	static const int kColumns = 400;
	static const int kPeakTop = 63;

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
		// How many loops, steps and copies use it.
		int fUsers = 0;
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
		// The slot of a loop this one is a duplicate of, still being copied
		// into fBase, or -1, and how many frames have been copied.
		int fCopyFrom = -1;
		TJBox_UInt32 fCopied = 0;
		// Frames played, at the tempo the take was recorded at, and bars.
		TJBox_UInt32 fFrames = 0;
		int fBars = 0;
		// The display's overview of what it keeps.
		unsigned char fPeaks[kColumns] = {};
	};

	// The slice of a loop that plays (docs/adr/0008): slice fIndex of
	// fDivisions; one division is the whole loop.
	struct SSlice {
		int fDivisions = 1;
		int fIndex = 0;
		bool operator==(const SSlice& iOther) const {
			return fDivisions == iOther.fDivisions && fIndex == iOther.fIndex;
		}
		bool operator!=(const SSlice& iOther) const { return !(*this == iOther); }
	};

	enum EStep {
		kNoStep,
		kTakeStep,
		kOverdubStep,
		kClearStep,
		kDuplicateStep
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
	void StoreDisplay();
	void StoreMeters(float iIn, float iOut);
	void NotePeak(unsigned char ioPeaks[], TJBox_UInt32 iFrames, TJBox_UInt32 iFrame, float iLeft, float iRight);

	int RequestSlot(TJBox_UInt32 iFrames);
	void Use(int iSlot);
	void Release(int iSlot);
	void FreeSlot(int iSlot);
	void ReleaseLoop(SLoop& ioLoop);
	bool IsReady(int iSlot) const;
	void AskForSpare(int iBars);
	int TakeSpare(TJBox_UInt32 iFrames);

	bool IsEmpty(int iLoop) const;
	TJBox_Float64 LoopLength(int iLoop) const;
	SSlice SliceFor(int iLoop) const;
	TJBox_Float64 PositionIn(int iLoop, TJBox_Float64 iPosition, const SSlice& iSlice) const;
	TJBox_UInt32 FramesFor(int iBars) const;
	void StartRecording(ESource iSource, int iBars);
	void StopRecording(bool iFadeOut);
	void EndStep();
	void Undo();
	void Clear(int iLoop);
	void Duplicate(int iSource, int iDestination);
	void FinishMerge(SLoop& ioLoop);
	void FinishCopy(SLoop& ioLoop);
	void CopyPiece(SLoop& ioLoop, TJBox_UInt32 iEnd);

	// What slice iSlice of loop iLoop plays at song position iPosition,
	// left and right.
	void Read(int iLoop, TJBox_Float64 iPosition, const SSlice& iSlice, float& oLeft, float& oRight);
	float SampleAt(const SLoop& iLoop, int iLoopIndex, TJBox_UInt32 iFrame, int iChannel);
	float KeptSampleAt(const SLoop& iLoop, TJBox_UInt32 iFrame, int iChannel);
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

	// The step: what it is, the loop it changed, its layer (a slot, or -1)
	// for a take or an overdub, and what the loop was before a clear or a
	// duplicate.
	EStep fStep;
	int fStepLoop;
	int fStepLayer;
	SLoop fStepBefore;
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
	// The slices they play: a new slice fades in, like a new loop.
	SSlice fVoiceSlice;
	SSlice fFadingSlice;

	// The overview of the step's layer, while it is a take or an overdub.
	unsigned char fStepPeaks[kColumns];

	// The display's strings (motherboard_def.lua), what was written to them
	// last, and batches since then: the host takes at most one write every
	// 25 ms.
	TJBox_PropertyRef fDisplayInfo;
	TJBox_PropertyRef fDisplayKept;
	TJBox_PropertyRef fDisplayStep;
	TJBox_PropertyRef fDisplayDuration;
	TJBox_PropertyRef fDisplaySlice;
	char fShownInfo[32];
	char fShownKept[kColumns];
	char fShownStep[kColumns];
	int fShownKeptLength;
	int fShownStepLength;
	long long fShownDuration;
	SSlice fShownSlice;
	int fShownPosition;
	int fBatchesSinceDisplay;
	int fBatchesBetweenDisplays;

	// The meters: the loudest of the input (as recorded) and of the
	// output, falling back slowly, and the frames shown.
	float fInLevel;
	float fOutLevel;
	int fLastInMeterFrame;
	int fLastOutMeterFrame;

	int fLastRunLightFrame;
	int fLastRecLightFrame;
	int fLastUndoLightFrame;
	int fLastLoopLightFrame;
};
