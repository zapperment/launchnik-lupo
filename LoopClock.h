#pragma once

// Vocabulary follows GLOSSARY.md: loop, length.
//
// Timing helpers that know nothing of the host, so that they can be tested
// on the command line. Positions and lengths are in Reason's PPQ ticks
// (15360 to a crotchet).
namespace LoopClock {

// Where iPosition (a song position) is within a loop of iLength ticks that
// starts at the song's first bar: 0 up to, not including, iLength.
double PositionInLoop(double iPosition, double iLength);

// The first of iFrames frames, from iPosition on and iTicksPerFrame apart, at
// which a bar of iBarLength ticks starts, or -1 if none does. The same goes for
// a loop, given its length.
int BarStart(double iPosition, double iTicksPerFrame, double iBarLength, int iFrames);

// How many bars of iBarLength ticks it takes from iPosition until a loop of
// iLength ticks starts, the bar that is playing included: at least 1.
int BarsUntilStart(double iPosition, double iLength, double iBarLength);

// How many frames a loop of iLength ticks takes at iTicksPerFrame.
unsigned FramesFor(double iLength, double iTicksPerFrame);

// Which of a loop's iFrames frames iPosition (within the loop, as
// PositionInLoop gives it) falls on.
unsigned FrameAt(double iPosition, double iLength, unsigned iFrames);

// The part of a loop that a lane plays: from fStart up to fEnd, in fOf equal
// steps of the loop, over and over, forwards or backwards. It repeats at its own
// length, in step with the song, so one that does not fit the loop a
// whole number of times shifts against it (docs/adr/0010).
struct SPart {
	int fStart = 0;
	int fEnd = 1;
	int fOf = 1;
	bool fReversed = false;
	// The song position a repeat started at: 0 for the song's first bar, or
	// where the part took over from another. Not part of what it is.
	double fAnchor = 0.0;
	bool operator==(const SPart& iOther) const {
		return fStart == iOther.fStart && fEnd == iOther.fEnd && fOf == iOther.fOf && fReversed == iOther.fReversed;
	}
	bool operator!=(const SPart& iOther) const { return !(*this == iOther); }
};

// Whether two parts are the same stretch of the loop, forwards or not.
bool IsSameStretch(const SPart& iA, const SPart& iB);

// The first of iFrames frames, from iPosition (a song position) on and
// iTicksPerFrame apart, at which iNext takes over from iOld, or -1 if it does
// not yet; oAnchor is then its anchor. It waits for iOld to finish a repeat
// and starts from its own beginning. If it fits the loop a whole number of
// times, it keeps to the bars: it waits until it would start there, and if
// iOld does not fit, that may cut iOld's repeat short.
int TakeOver(double iPosition, double iTicksPerFrame, double iLength, const SPart& iOld, const SPart& iNext, int iFrames, double& oAnchor);

// How far into iPart, of a loop of iLength ticks, it is at iPosition (a song
// position): 0 at the start of a repeat up to 1 at its end.
double WithinPart(double iPosition, double iLength, const SPart& iPart);

// Where in the loop iPart plays at iPosition (a song position). Backwards,
// the part's last frame is heard at the start of a repeat; iFrameLength is
// how many ticks one of the loop's frames lasts.
double PositionInPart(double iPosition, double iLength, const SPart& iPart, double iFrameLength);

// Where a part starts again, the sound would jump and click. During the first
// iFade ticks of each repeat, what would have come after the one before is
// heard as well, fading out: this returns how loud, 1 down to 0, and where in
// the loop it is. It is 0 for the whole loop, which starts again by itself.
double SeamOfPart(double iPosition, double iLength, const SPart& iPart, double iFrameLength, double iFade, double& oPosition);

}
