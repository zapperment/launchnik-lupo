#pragma once

// Vocabulary follows GLOSSARY.md: loop, length, slice.
//
// Timing helpers that know nothing of the host, so that they can be tested
// on the command line. Positions and lengths are in Reason's PPQ ticks
// (15360 to a crotchet).
namespace LoopClock {

// Where iPosition (a song position) is within a loop of iLength ticks that
// starts at the song's first bar: 0 up to, not including, iLength.
double PositionInLoop(double iPosition, double iLength);

// The first of iFrames frames, from iPosition on and iTicksPerFrame apart, at
// which a bar of iBarLength ticks starts, or -1 if none does.
int BarStart(double iPosition, double iTicksPerFrame, double iBarLength, int iFrames);

// How many frames a loop of iLength ticks takes at iTicksPerFrame.
unsigned FramesFor(double iLength, double iTicksPerFrame);

// Which of a loop's iFrames frames iPosition (within the loop, as
// PositionInLoop gives it) falls on.
unsigned FrameAt(double iPosition, double iLength, unsigned iFrames);

// How many slices a loop is cut into at SIZE iSize: 0 whole, 1 halves, 2
// quarters, 3 eighths, 4 sixteenths.
int Divisions(int iSize);

// Which of iDivisions slices START iStart (0 to 15, in sixteenths of the
// loop) falls in: the slice that holds that sixteenth.
int SliceOf(int iStart, int iDivisions);

// Where iPosition (a song position) is within a loop of iLength ticks that
// plays only slice iSlice of iDivisions: the slice repeats in step with the
// song, as if it were a loop of its own starting at the song's first bar,
// and the result is where that is in the whole loop.
double PositionInSlice(double iPosition, double iLength, int iDivisions, int iSlice);

}
