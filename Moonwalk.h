#pragma once

// Vocabulary follows GLOSSARY.md: moonwalk, grid.
//
// A lane's moonwalk (docs/adr/0011): the stretches of its loop that it
// plays backwards. It is played with a button while the loop plays: the lane
// is backwards for as long as the button is held. Positions and lengths are
// in Reason's PPQ ticks, from the loop's start. Knows nothing of the host, so
// that it can be tested on the command line.
class CMoonwalk {
public:
	// Turns, from forwards to backwards or back, in a loop; a stretch that
	// would make more is not kept.
	static const int kMost = 64;

	// The button goes down at iPosition of a loop of iLength ticks. The lane
	// is backwards at once, and the stretch is kept between the nearest lines
	// of a grid of iGrid 32nd notes, at least one step of it. The first press
	// begins a new moonwalk in place of the one there was, and later ones add to
	// it until the loop has come round to it.
	void Press(double iPosition, double iLength, int iGrid);
	void Release();

	// Once a batch, before Press and Release: the loop has played on for
	// iTicks.
	void Advance(double iTicks);

	// Waits for no more presses; what was played so far is the moonwalk.
	void StopListening();

	bool IsListening() const { return fHeld || fLeft > 0.0; }
	bool IsOn() const { return IsListening() || fCount > 0; }

	// Whether the lane plays backwards at iPosition of iLength ticks.
	bool IsReversed(double iPosition, double iLength) const;

	int Count() const { return fCount; }
	// Where turn iTurn is, in a loop of iUnits 32nd notes: the first is to
	// backwards, the next to forwards, and so on.
	int Turn(int iTurn, int iUnits) const;

	// Switches the stretch that iUnit of iUnits is in off, or on again: while it
	// is off, it is kept but plays forwards. Returns false if there is none.
	bool Switch(int iUnit, int iUnits);
	// Adds a stretch of its own, the step of iGrid that iUnit of a loop of
	// iLength ticks is in, as far as no other stretch is there.
	void AddStep(int iUnit, double iLength, int iGrid);
	// Stretch iStretch is the one from turn 2 * iStretch to the next.
	bool IsOff(int iStretch) const { return iStretch >= 0 && iStretch < kMost / 2 && fOff[iStretch]; }

private:
	int Line(double iAt) const;
	void Keep(int iEnd);
	void Add(int iStart, int iEnd);

	// In order, in 32nd notes of a loop of fUnits.
	short fTurns[kMost] = {};
	int fCount = 0;
	bool fOff[kMost / 2] = {};
	int fUnits = 1;
	double fUnitTicks = 1.0;
	int fGrid = 1;
	// Ticks left in which presses are taken, and the first one's line.
	double fLeft = 0.0;
	int fFirst = 0;
	// While held: the line it started on and where it is now, in 32nd notes,
	// which go on past the loop's end.
	bool fHeld = false;
	int fStart = 0;
	double fNow = 0.0;
};
