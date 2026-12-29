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
// which a bar of iBarLength ticks starts, or -1 if none does.
int BarStart(double iPosition, double iTicksPerFrame, double iBarLength, int iFrames);

// How many frames a loop of iLength ticks takes at iTicksPerFrame.
unsigned FramesFor(double iLength, double iTicksPerFrame);

// Which of a loop's iFrames frames iPosition (within the loop, as
// PositionInLoop gives it) falls on.
unsigned FrameAt(double iPosition, double iLength, unsigned iFrames);

// Where a loop of iLength ticks plays backwards when it would play iPosition
// (within the loop, as PositionInLoop gives it) forwards: its last frame at
// its start, and the other way round. iFrameLength is how many ticks one of
// the loop's frames lasts.
double Reversed(double iPosition, double iLength, double iFrameLength);

}
