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

Lanes::SMarkers Markers(int iStart, int iEnd) {
	Lanes::SMarkers markers;
	markers.fStart = iStart;
	markers.fEnd = iEnd;
	return markers;
}

void TestTheGridInNotes() {
	CHECK(Lanes::Units(4 * 15360.0) == 32);
	CHECK(Lanes::Units(16 * 3 * 15360.0) == 384);
	CHECK(Lanes::Units(0.0) == 1);
	CHECK(Lanes::GridUnits(0, 24) == 24);
	CHECK(Lanes::GridUnits(1, 32) == 16);
	CHECK(Lanes::GridUnits(2, 32) == 8);
	CHECK(Lanes::GridUnits(5, 32) == 1);
}

void TestMarkersKeepTheirPlaceInAnotherCount() {
	CHECK(Lanes::Convert(1, 1, 128) == 128);
	CHECK(Lanes::Convert(24, 128, 128) == 24);
	CHECK(Lanes::Convert(16, 32, 24) == 12);
}

void TestADraggedMarkerSnapsToTheGrid() {
	const Lanes::SMarkers whole = Markers(0, 128);
	CHECK(Lanes::Snap(whole, false, 21.0, 8, 128) == 24);
	CHECK(Lanes::Snap(whole, false, 19.0, 8, 128) == 16);
	CHECK(Lanes::Snap(whole, true, 90.0, 8, 128) == 88);
	CHECK(Lanes::Snap(whole, true, 90.0, 1, 128) == 90);
	// Far beyond the loop.
	CHECK(Lanes::Snap(whole, false, -40.0, 8, 128) == 0);
	CHECK(Lanes::Snap(whole, true, 400.0, 8, 128) == 128);
}

void TestMarkersKeepSomethingBetweenThem() {
	const Lanes::SMarkers markers = Markers(32, 56);
	CHECK(Lanes::Snap(markers, false, 100.0, 8, 128) == 48);
	CHECK(Lanes::Snap(markers, true, 0.0, 8, 128) == 40);
	// Off a grid that was made coarser.
	CHECK(Lanes::Snap(Markers(3, 5), false, 100.0, 8, 128) == 0);
	CHECK(Lanes::Snap(Markers(3, 5), true, 0.0, 8, 128) == 8);
}

void TestTheLoopsEndIsAlwaysALine() {
	// A bar of three quarters, on a grid of halves.
	CHECK(Lanes::Snap(Markers(0, 24), true, 23.0, 16, 24) == 24);
	CHECK(Lanes::Snap(Markers(0, 24), true, 17.0, 16, 24) == 16);
	CHECK(Lanes::Snap(Markers(16, 24), true, 17.0, 16, 24) == 24);
}

void TestARequestSaysWhatItAsksFor() {
	int previous = 0;
	for (int loop = 0; loop < 8; ++loop) {
		for (int unit = 0; unit <= Lanes::kMostUnits; unit += 5) {
			for (int end = 0; end < 2; ++end) {
				const int first = Lanes::Request(loop, end == 1, unit, previous);
				const int again = Lanes::Request(loop, end == 1, unit, first);
				CHECK(first != previous && again != first);
				CHECK(first >= 1 && first <= Lanes::kMostRequests && again >= 1 && again <= Lanes::kMostRequests);
				int readLoop = -1;
				bool readEnd = false;
				int readUnit = -1;
				CHECK(Lanes::ReadRequest(first, readLoop, readEnd, readUnit) && readLoop == loop && readEnd == (end == 1) && readUnit == unit);
				CHECK(Lanes::ReadRequest(again, readLoop, readEnd, readUnit) && readLoop == loop && readEnd == (end == 1) && readUnit == unit);
				previous = again;
			}
		}
	}
	int loop;
	bool end;
	int unit;
	CHECK(!Lanes::ReadRequest(0, loop, end, unit));
}

}

int main() {
	TestRecordingsFillTheLanesInTurn();
	TestAGapIsFilledFirst();
	TestAClickedLaneIsUsedEvenIfItHoldsAudio();
	TestTheSelectedLaneIsUsedWhenAllAreFull();
	TestMutedLanesAreNotHeard();
	TestSoloedLanesAreTheOnlyOnesHeardEvenIfMuted();
	TestTheGridInNotes();
	TestMarkersKeepTheirPlaceInAnotherCount();
	TestADraggedMarkerSnapsToTheGrid();
	TestMarkersKeepSomethingBetweenThem();
	TestTheLoopsEndIsAlwaysALine();
	TestARequestSaysWhatItAsksFor();
	return ReportChecks("LanesTest");
}
