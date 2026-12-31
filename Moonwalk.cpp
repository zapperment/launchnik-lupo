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
	int turn = 0;
	while (turn < fCount && fTurns[turn] * iLength <= (iPosition + kTolerance) * fUnits) {
		++turn;
	}
	return fHeld || (turn % 2 == 1 && !IsOff(turn / 2));
}

int CMoonwalk::Turn(int iTurn, int iUnits) const {
	return iTurn >= 0 && iTurn < fCount ? Lanes::Convert(fTurns[iTurn], fUnits, iUnits) : 0;
}

bool CMoonwalk::Switch(int iUnit, int iUnits) {
	for (int turn = 0; turn < fCount; turn += 2) {
		if (iUnit >= Turn(turn, iUnits) && (turn + 1 == fCount || iUnit < Turn(turn + 1, iUnits))) {
			fOff[turn / 2] = !fOff[turn / 2];
			return true;
		}
	}
	return false;
}

void CMoonwalk::AddStep(int iUnit, double iLength, int iGrid) {
	if (iLength <= 0.0) {
		return;
	}
	const int units = Lanes::Units(iLength);
	if (!IsOn()) {
		*this = CMoonwalk();
		fUnits = units;
		fUnitTicks = iLength / fUnits;
	}
	const int grid = iGrid > 0 ? iGrid : 1;
	const int step = iUnit / grid * grid;
	int start = Lanes::Convert(step, units, fUnits);
	int end = step + grid < units ? Lanes::Convert(step + grid, units, fUnits) : fUnits;
	const int at = Lanes::Convert(iUnit, units, fUnits);
	int turn = 0;
	while (turn < fCount && fTurns[turn] <= at) {
		++turn;
	}
	if (turn % 2 == 1) {
		return;
	}
	if (turn > 0 && start < fTurns[turn - 1]) {
		start = fTurns[turn - 1];
	}
	if (turn < fCount && end > fTurns[turn]) {
		end = fTurns[turn];
	}
	// Only the last stretch can lack an end, by lasting to the loop's.
	const int added = turn == fCount && end >= fUnits ? 1 : 2;
	if (end <= start || fCount + added > kMost) {
		return;
	}
	for (int each = fCount - 1; each >= turn; --each) {
		fTurns[each + added] = fTurns[each];
	}
	for (int each = kMost / 2 - 1; each > turn / 2; --each) {
		fOff[each] = fOff[each - 1];
	}
	fTurns[turn] = static_cast<short>(start);
	if (added == 2) {
		fTurns[turn + 1] = static_cast<short>(end);
	}
	fOff[turn / 2] = false;
	fCount += added;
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

// Makes everything from iStart up to iEnd backwards. A stretch that is off and
// meets it becomes part of it, and so is on again.
void CMoonwalk::Add(int iStart, int iEnd) {
	short turns[kMost + 2];
	bool off[kMost / 2 + 1] = {};
	int count = 0;
	int turn = 0;
	while (turn < fCount && fTurns[turn] < iStart) {
		off[count / 2] = fOff[turn / 2];
		turns[count++] = fTurns[turn++];
	}
	const int stretch = count / 2;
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
		off[count / 2] = fOff[turn / 2];
		turns[count++] = fTurns[turn++];
	}
	off[stretch] = false;
	for (int each = 0; each < count; ++each) {
		fTurns[each] = turns[each];
	}
	for (int each = 0; each < kMost / 2; ++each) {
		fOff[each] = off[each];
	}
	fCount = count;
}
