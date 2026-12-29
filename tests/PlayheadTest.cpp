// Tests of where the display draws the playhead (see CPlayhead).

#include <cmath>

#include "../Playhead.h"
#include "Check.h"

namespace {

bool Near(double iA, double iB) {
	return std::fabs(iA - iB) < 1e-9;
}

// A pattern that passes a quarter of itself per second.
const double kSpeed = 0.25;

void TestHiddenWhileNotRunning() {
	CPlayhead playhead;
	CHECK(playhead.Update(-1.0, kSpeed, 0) < 0.0);
}

void TestTheFirstReportPlacesIt() {
	CPlayhead playhead;
	CHECK(Near(playhead.Update(0.5, kSpeed, 1000000), 0.5));
}

void TestItMovesOnBetweenReports() {
	CPlayhead playhead;
	playhead.Update(0.1, kSpeed, 0);
	CHECK(Near(playhead.Update(0.1, kSpeed, 20000), 0.105));
	CHECK(Near(playhead.Update(0.1, kSpeed, 40000), 0.11));
}

void TestAReportPullsItAQuarterOfTheWay() {
	CPlayhead playhead;
	playhead.Update(0.1, kSpeed, 0);
	// At 0.2 s it is at 0.15; a report of 0.17 pulls it to 0.155.
	CHECK(Near(playhead.Update(0.17, kSpeed, 200000), 0.155));
	// The same report again does not pull it any more.
	CHECK(Near(playhead.Update(0.17, kSpeed, 240000), 0.165));
}

void TestAFarReportMovesItAtOnce() {
	CPlayhead playhead;
	playhead.Update(0.1, kSpeed, 0);
	CHECK(Near(playhead.Update(0.6, kSpeed, 20000), 0.6));
}

void TestALateReportDoesNotMakeAShortPatternJerk() {
	// An eighth of a second long: a report 30 ms late is a quarter of it
	// behind, and pulls the playhead, but does not move it there.
	CPlayhead playhead;
	playhead.Update(0.1, 8.0, 0);
	CHECK(Near(playhead.Update(0.26, 8.0, 50000), 0.44));
}

void TestItWrapsAtTheEndOfThePattern() {
	CPlayhead playhead;
	playhead.Update(0.99, kSpeed, 0);
	CHECK(Near(playhead.Update(0.99, kSpeed, 80000), 0.01));
	// A report just after the start is close, the shorter way round.
	CHECK(Near(playhead.Update(0.02, kSpeed, 80000), 0.0125));
}

void TestStoppingHidesItAndStartingAgainPlacesIt() {
	CPlayhead playhead;
	playhead.Update(0.5, kSpeed, 0);
	CHECK(playhead.Update(-1.0, kSpeed, 20000) < 0.0);
	CHECK(Near(playhead.Update(0.0, kSpeed, 40000), 0.0));
}

} // namespace

int main() {
	TestHiddenWhileNotRunning();
	TestTheFirstReportPlacesIt();
	TestItMovesOnBetweenReports();
	TestAReportPullsItAQuarterOfTheWay();
	TestAFarReportMovesItAtOnce();
	TestALateReportDoesNotMakeAShortPatternJerk();
	TestItWrapsAtTheEndOfThePattern();
	TestStoppingHidesItAndStartingAgainPlacesIt();
	return ReportChecks("Playhead");
}
