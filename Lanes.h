#pragma once

// Vocabulary follows GLOSSARY.md: lane, selected lane, mute, solo, marker.
//
// The rules for the three lanes of a loop. They know nothing of the host, so
// that they can be tested on the command line.
namespace Lanes {

const int kCount = 3;
// Markers are counted in 32nd notes, this many ticks each, from the loop's
// start; no loop is counted as longer than kMostUnits of them.
const double kUnitTicks = 1920.0;
const int kMostUnits = 4095;

// The 32nd notes in a loop, or a bar, of iTicks ticks.
int Units(double iTicks);

// iValue in iFrom equal steps as the nearest in iTo.
int Convert(int iValue, int iFrom, int iTo);

// GRID: 0 a bar, 1 a half note, 2 a quarter, 3 an eighth, 4 a sixteenth, 5 a
// 32nd; in 32nd notes.
const int kGrids = 6;
int GridUnits(int iGrid, int iBarUnits);

// A lane's start and end marker: it plays from fStart up to, not including,
// fEnd.
struct SMarkers {
	int fStart = 0;
	int fEnd = 1;
};

// Where the start or end marker lands when it is dragged to iUnit, in a loop
// of iLoopUnits: on the nearest line of the grid, or the loop's end, that
// leaves something between the markers.
int Snap(const SMarkers& iMarkers, bool iEnd, double iUnit, int iGridUnits, int iLoopUnits);

// The display asks the realtime code with a number to move a marker of loop
// iLoop (0 to 7) to iUnit; it is different from iPrevious, the number
// before, even if it asks for the same. 0 asks for nothing.
const int kMostRequests = 131072;
int Request(int iLoop, bool iEnd, int iUnit, int iPrevious);
bool ReadRequest(int iRequest, int& oLoop, bool& oEnd, int& oUnit);

// The lane the next recording goes into: iSelected if it was clicked
// (iClicked) or if no lane is empty, otherwise the first empty one.
int Next(const bool iEmpty[kCount], int iSelected, bool iClicked);

// Whether iLane is heard: if any lane is soloed, only the soloed ones are,
// muted or not; otherwise all but the muted ones (as Launchnik's tracks).
bool IsHeard(const bool iMuted[kCount], const bool iSoloed[kCount], int iLane);

}
