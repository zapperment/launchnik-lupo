#pragma once

// Vocabulary follows GLOSSARY.md: lane, selected lane, mute, solo.
//
// The rules for the three lanes of a loop. They know nothing of the host, so
// that they can be tested on the command line.
namespace Lanes {

const int kCount = 3;

// The lane the next recording goes into: iSelected if it was clicked
// (iClicked) or if no lane is empty, otherwise the first empty one.
int Next(const bool iEmpty[kCount], int iSelected, bool iClicked);

// Whether iLane is heard: if any lane is soloed, only the soloed ones are,
// muted or not; otherwise all but the muted ones (as Launchnik's tracks).
bool IsHeard(const bool iMuted[kCount], const bool iSoloed[kCount], int iLane);

}
