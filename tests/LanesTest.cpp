// Command-line tests for the rules of the lanes. Run with tests/run.sh.

#include "../Lanes.h"

#include "Check.h"

namespace {

void TestRecordingsFillTheLanesInTurn() {
	const bool none[] = { true, true, true };
	const bool one[] = { false, true, true };
	const bool two[] = { false, false, true };
	CHECK(Lanes::Next(none, 0, false) == 0);
	CHECK(Lanes::Next(one, 0, false) == 1);
	CHECK(Lanes::Next(two, 1, false) == 2);
}

void TestAGapIsFilledFirst() {
	const bool gap[] = { false, true, false };
	CHECK(Lanes::Next(gap, 2, false) == 1);
}

void TestAClickedLaneIsUsedEvenIfItHoldsAudio() {
	const bool one[] = { false, true, true };
	CHECK(Lanes::Next(one, 0, true) == 0);
	CHECK(Lanes::Next(one, 2, true) == 2);
}

void TestTheSelectedLaneIsUsedWhenAllAreFull() {
	const bool full[] = { false, false, false };
	CHECK(Lanes::Next(full, 2, false) == 2);
	CHECK(Lanes::Next(full, 1, true) == 1);
	CHECK(Lanes::Next(full, 7, false) == 0);
}

void TestMutedLanesAreNotHeard() {
	const bool muted[] = { false, true, false };
	const bool soloed[] = { false, false, false };
	CHECK(Lanes::IsHeard(muted, soloed, 0));
	CHECK(!Lanes::IsHeard(muted, soloed, 1));
	CHECK(Lanes::IsHeard(muted, soloed, 2));
}

void TestSoloedLanesAreTheOnlyOnesHeardEvenIfMuted() {
	const bool muted[] = { false, true, false };
	const bool soloed[] = { false, true, true };
	CHECK(!Lanes::IsHeard(muted, soloed, 0));
	CHECK(Lanes::IsHeard(muted, soloed, 1));
	CHECK(Lanes::IsHeard(muted, soloed, 2));
}

}

int main() {
	TestRecordingsFillTheLanesInTurn();
	TestAGapIsFilledFirst();
	TestAClickedLaneIsUsedEvenIfItHoldsAudio();
	TestTheSelectedLaneIsUsedWhenAllAreFull();
	TestMutedLanesAreNotHeard();
	TestSoloedLanesAreTheOnlyOnesHeardEvenIfMuted();
	return ReportChecks("LanesTest");
}
