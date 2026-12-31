#pragma once

#include "Jukebox.h"

#include "ControlInput.h"
#include "Lanes.h"
#include "LayerWriter.h"
#include "LoopBuffer.h"
#include "LoopClock.h"
#include "LoopSelection.h"
#include "Moonwalk.h"
#include "Tags.h"

// Vocabulary follows GLOSSARY.md.
//
// The device's realtime state: it records takes and overdubs into its eight
// loops and plays the selected one in step with the song, passes its input
// on as THRU says, follows the loop input and Launchnik's messages, and
// remembers one step to undo: a take, an overdub, a clear or a duplicate.
//
// A loop has three lanes that play together, each reversed, muted and soloed
// on its own (docs/adr/0009). Every recording goes into a layer of its own,
// which starts out silent, so that undoing it is dropping the layer. When the
// next step begins, a layer recorded into an empty lane becomes the lane, and
// one recorded onto a lane is added to it a piece per batch. A cleared loop, and a duplicate's destination,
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
	// What the display is told of each lane (motherboard_def.lua).
	static const int kLaneCharacters = 10;
	static const int kLanesCharacters = kLaneCharacters * Lanes::kCount + 5;
	// Added to the first character of where a stretch of a moonwalk starts, in
	// display_moonwalk, while it is off.
	static const int kStretchOff = 32;
	static const int kMoonwalkCharacters = (1 + 2 * CMoonwalk::kMost) * Lanes::kCount;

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
		// How many lanes, steps and copies use it.
		int fUsers = 0;
		// Frames asked for, rounded up to whole blocks.
		TJBox_UInt32 fCapacity = 0;
		// This batch's pointer, while ready.
		SLoopBuffer* fBuffer = nullptr;
	};

	struct SLane {
		// The slot holding what is kept, or -1 for none.
		int fBase = -1;
		// The slot of an overdub still being added to fBase, or -1, and
		// how many frames have been added.
		int fMerging = -1;
		TJBox_UInt32 fMerged = 0;
		// The slot of a lane this one is a duplicate of, still being copied
		// into fBase, or -1, and how many frames have been copied.
		int fCopyFrom = -1;
		TJBox_UInt32 fCopied = 0;
		// The display's overview of what it keeps.
		unsigned char fPeaks[kColumns] = {};
		// The part of it that plays, and the one its markers and reverse
		// button say: a change waits for the end of a recording into the
		// lane, which would be torn in two.
		LoopClock::SPart fPart;
		LoopClock::SPart fWanted;
		// Turns it round in place of the reverse button, while there is one.
		CMoonwalk fMoonwalk;
		bool fMuted = false;
		bool fSoloed = false;
	};

	struct SLoop {
		SLane fLanes[Lanes::kCount];
		// Frames played, at the tempo the take was recorded at, and bars.
		TJBox_UInt32 fFrames = 0;
		int fBars = 0;
		// The lane last clicked or recorded into, and whether it was clicked
		// for the next recording.
		int fSelected = 0;
		bool fClicked = false;
	};

	enum EStep {
		kNoStep,
		kTakeStep,
		kOverdubStep,
		kClearStep,
		kClearLaneStep,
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
	void ReleaseLane(SLane& ioLane);
	void ReleaseLoop(SLoop& ioLoop);
	bool IsReady(int iSlot) const;
	void AskForSpare(int iBars);
	void SwitchRecording(bool iOn);
	TJBox_Float64 RecordingGrid() const;
	int TakeSpare(TJBox_UInt32 iFrames);

	bool IsEmpty(int iLoop) const;
	bool IsLaneEmpty(int iLoop, int iLane) const;
	int NextLane(int iLoop) const;
	bool IsHeard(int iLoop, int iLane) const;
	bool IsRecordingInto(int iLoop, int iLane) const;
	void ClickLane(int iButton, int iLane);
	void MoveMarkers(int iLane, int iRequest);
	void MoonwalkLanes();
	void ClickMoonwalk(int iLane, int iRequest);
	bool IsToBeReversed(int iLoop, int iLane) const;
	void TurnLanes();
	int TakeOverAt(int iLane, TJBox_Float64& oAnchor) const;
	TJBox_Float64 LoopLength(int iLoop) const;
	TJBox_Float64 PositionIn(int iLoop, TJBox_Float64 iPosition, const LoopClock::SPart& iPart) const;
	TJBox_UInt32 FramesFor(int iBars) const;
	void StartRecording(ESource iSource, int iBars);
	void StopRecording(bool iFadeOut);
	void EndStep();
	void Undo();
	void Clear(int iLoop);
	void ClearLane(int iLoop, int iLane);
	void ClearFadedLane();
	void Duplicate(int iSource, int iDestination);
	void FinishMerge(SLane& ioLane, TJBox_UInt32 iFrames);
	void FinishCopy(SLane& ioLane, TJBox_UInt32 iFrames);
	void CopyPiece(SLane& ioLane, TJBox_UInt32 iEnd, TJBox_UInt32 iFrames);

	// What part iPart of lane iLane of loop iLoop plays at song position
	// iPosition, left and right; and what the lane holds at a position in the
	// loop.
	void Read(int iLoop, int iLane, TJBox_Float64 iPosition, const LoopClock::SPart& iPart, float& oLeft, float& oRight);
	void ReadAt(int iLoop, int iLane, TJBox_Float64 iPosition, float& oLeft, float& oRight);
	float SampleAt(int iLoop, int iLane, TJBox_UInt32 iFrame, int iChannel);
	float KeptSampleAt(const SLane& iLane, TJBox_UInt32 iFrame, int iChannel);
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

	// The step: what it is, the loop it changed; for a take or an overdub its
	// layer (a slot, or -1), the lane it went into, whether that lane was
	// empty and whether it was clicked; for a clear of one lane, that lane; and
	// what the loop was before a clear or a duplicate, or only the lane.
	EStep fStep;
	int fStepLoop;
	int fStepLane;
	bool fStepLaneWasEmpty;
	bool fStepLaneClicked;
	int fStepLayer;
	SLoop fStepBefore;
	// The lane whose CLEAR was clicked, or -1, its loop, and the batches left
	// for it to fade out in before it is cleared.
	int fClearLane;
	int fClearLoop;
	int fClearBatches;
	// Memory asked for ahead of a recording, or -1.
	int fSpare;

	// Recording: what started it, the bars an empty loop gets, and changes
	// waiting for the next bar or the loop's start (REC, see RecordingGrid).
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
	// Where recording into a lane went before its moonwalk turned it round, and
	// the frames left of the fade over from there.
	CLayerWriter fWriterBefore;
	LoopClock::SPart fWriteBefore;
	TJBox_UInt32 fWriteTurn;
	// Lanes whose MOONWALK went down, and up again, in this batch.
	bool fPressed[Lanes::kCount];
	bool fReleased[Lanes::kCount];

	// The loop playing, the frames into its fade-in, and the loop fading
	// out, where it is and the frames left of its fade.
	int fVoiceLoop;
	TJBox_UInt32 fVoiceFade;
	int fFadingLoop;
	TJBox_Float64 fFadingPosition;
	TJBox_UInt32 fFadingLeft;
	// How loud each of their lanes is, 0 to 1, fading as lanes are muted and
	// soloed, and the frames left of a lane's fade from the part it played
	// before, and that part.
	float fLaneGain[Lanes::kCount];
	float fFadingGain[Lanes::kCount];
	LoopClock::SPart fFadingPart[Lanes::kCount];
	TJBox_UInt32 fLaneTurn[Lanes::kCount];
	LoopClock::SPart fLaneBefore[Lanes::kCount];

	// How much of the input THRU passes on, from 0 to 1. A change of THRU
	// fades it over an anti-click fade instead of switching at once; below
	// zero until the first batch, which takes THRU as it is.
	float fThruGain;

	// The overview of the step's layer, while it is a take or an overdub.
	unsigned char fStepPeaks[kColumns];

	// The display's strings (motherboard_def.lua), what was written to them
	// last, and batches since then: the host takes at most one write every
	// 25 ms.
	TJBox_PropertyRef fDisplayInfo;
	TJBox_PropertyRef fDisplayKept;
	TJBox_PropertyRef fDisplayStep;
	TJBox_PropertyRef fDisplayDuration;
	TJBox_PropertyRef fDisplayLanes;
	TJBox_PropertyRef fDisplayMoonwalk;
	char fShownInfo[32];
	char fShownKept[Lanes::kCount * kColumns];
	char fShownStep[kColumns];
	int fShownKeptLength;
	int fShownStepLength;
	long long fShownDuration;
	char fShownLanes[kLanesCharacters];
	int fShownLanesLength;
	char fShownMoonwalk[kMoonwalkCharacters];
	int fShownMoonwalkLength;
	int fShownPosition[Lanes::kCount];
	int fShownLoopPosition;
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
