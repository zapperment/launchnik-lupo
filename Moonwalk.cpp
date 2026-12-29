#include "Moonwalk.h"

#include "Lanes.h"

namespace {
// Rounding errors in song positions, in ticks.
const double kTolerance = 1e-3;
}

void CMoonwalk::Press(double iPosition, double iLength, int iGrid) {
	if (iLength <= 0.0 || fHeld) {
		return;
	}
	const bool first = !IsListening();
	if (first) {
		*this = CMoonwalk();
		fUnits = Lanes::Units(iLength);
		fUnitTicks = iLength / fUnits;
		fGrid = iGrid > 0 ? iGrid : 1;
	}
	const double at = iPosition / fUnitTicks;
	const int line = Line(at);
	if (first) {
		fFirst = line % fUnits;
		fLeft = iLength + (line - at + fGrid / 2.0) * fUnitTicks;
	}
	else if (line % fUnits == fFirst && fLeft <= fGrid * fUnitTicks && fGrid < fUnits) {
		// The round is over and this is its first press again, by someone
		// playing on: it is in the moonwalk already.
		return;
	}
	fHeld = true;
	fStart = line;
	fNow = at;
}

void CMoonwalk::Release() {
	if (!fHeld) {
		return;
	}
	const int end = Line(fNow);
	// A short press is a step long; the loop's end cuts a step short.
	const int within = fStart % fUnits;
	const int step = within + fGrid < fUnits ? fGrid : fUnits - within;
	Keep(end > fStart ? end : fStart + step);
	fHeld = false;
}

void CMoonwalk::Advance(double iTicks) {
	if (fLeft > 0.0) {
		fLeft -= iTicks;
	}
	if (fHeld) {
		// Kept as it goes, up to the last line passed, so that it is seen.
		fNow += iTicks / fUnitTicks;
		const int round = static_cast<int>(fNow) / fUnits * fUnits;
		Keep(round + (static_cast<int>(fNow) - round) / fGrid * fGrid);
	}
}

void CMoonwalk::StopListening() {
	fHeld = false;
	fLeft = 0.0;
}

bool CMoonwalk::IsReversed(double iPosition, double iLength) const {
	bool reversed = false;
	for (int turn = 0; turn < fCount && fTurns[turn] * iLength <= (iPosition + kTolerance) * fUnits; ++turn) {
		reversed = !reversed;
	}
	return fHeld || reversed;
}

int CMoonwalk::Turn(int iTurn, int iUnits) const {
	return iTurn >= 0 && iTurn < fCount ? Lanes::Convert(fTurns[iTurn], fUnits, iUnits) : 0;
}

// The line of the grid nearest to iAt. Every round starts on one, also if the
// loop's length is not a whole number of steps.
int CMoonwalk::Line(double iAt) const {
	const int round = static_cast<int>(iAt) / fUnits * fUnits;
	const double at = iAt - round;
	const int line = static_cast<int>(at / fGrid + 0.5) * fGrid;
	const double off = at > line ? at - line : line - at;
	return round + (line > fUnits || fUnits - at < off ? fUnits : line);
}

// The stretch being held, up to iEnd, which may be past the loop's end.
void CMoonwalk::Keep(int iEnd) {
	if (iEnd <= fStart) {
		return;
	}
	if (iEnd - fStart >= fUnits) {
		Add(0, fUnits);
		return;
	}
	const int start = fStart % fUnits;
	const int end = start + iEnd - fStart;
	Add(start, end < fUnits ? end : fUnits);
	if (end > fUnits) {
		Add(0, end - fUnits);
	}
}

// Makes everything from iStart up to iEnd backwards.
void CMoonwalk::Add(int iStart, int iEnd) {
	short turns[kMost + 2];
	int count = 0;
	int turn = 0;
	while (turn < fCount && fTurns[turn] < iStart) {
		turns[count++] = fTurns[turn++];
	}
	if (count % 2 == 0) {
		turns[count++] = static_cast<short>(iStart);
	}
	while (turn < fCount && fTurns[turn] <= iEnd) {
		++turn;
	}
	// Forwards again from iEnd, unless it was backwards there already.
	if (turn % 2 == 0 && iEnd < fUnits) {
		turns[count++] = static_cast<short>(iEnd);
	}
	if (count + fCount - turn > kMost) {
		return;
	}
	while (turn < fCount) {
		turns[count++] = fTurns[turn++];
	}
	for (int each = 0; each < count; ++each) {
		fTurns[each] = turns[each];
	}
	fCount = count;
}
