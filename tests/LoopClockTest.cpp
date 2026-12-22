// Command-line tests for the timing helpers. Run with tests/run.sh.

#include "../LoopClock.h"

#include "Check.h"

namespace {

const double kBar = 4 * 15360.0;
// 120 BPM at 48 kHz.
const double kTicksPerFrame = 2.0 * 15360.0 / 48000.0;

void TestPositionsWrapAtTheLoopsEnd() {
	CHECK(LoopClock::PositionInLoop(0.0, kBar) == 0.0);
	CHECK(LoopClock::PositionInLoop(kBar, kBar) == 0.0);
	CHECK(LoopClock::PositionInLoop(kBar * 2.5, kBar) == kBar * 0.5);
	CHECK(LoopClock::PositionInLoop(-kBar * 0.25, kBar) == kBar * 0.75);
	CHECK(LoopClock::PositionInLoop(100.0, 0.0) == 0.0);
}

void TestABarStartsAtTheFirstFrameOnABarLine() {
	CHECK(LoopClock::BarStart(0.0, kTicksPerFrame, kBar, 64) == 0);
	CHECK(LoopClock::BarStart(kBar * 3, kTicksPerFrame, kBar, 64) == 0);
}

void TestABarStartsLaterInTheBatch() {
	// Ten frames before the bar line.
	CHECK(LoopClock::BarStart(kBar - 10 * kTicksPerFrame, kTicksPerFrame, kBar, 64) == 10);
	// Half a frame before it: the next frame is on it or past it.
	CHECK(LoopClock::BarStart(kBar - 0.5 * kTicksPerFrame, kTicksPerFrame, kBar, 64) == 1);
}

void TestNoBarStartsInTheBatch() {
	CHECK(LoopClock::BarStart(kBar * 0.5, kTicksPerFrame, kBar, 64) == -1);
	CHECK(LoopClock::BarStart(kBar - 64 * kTicksPerFrame, kTicksPerFrame, kBar, 64) == -1);
	CHECK(LoopClock::BarStart(0.0, kTicksPerFrame, 0.0, 64) == -1);
}

void TestFramesForALoop() {
	// Four bars at 120 BPM take eight seconds.
	CHECK(LoopClock::FramesFor(4 * kBar, kTicksPerFrame) == 384000);
	CHECK(LoopClock::FramesFor(0.0, kTicksPerFrame) == 0);
}

void TestFrameAtAPosition() {
	CHECK(LoopClock::FrameAt(0.0, kBar, 96000) == 0);
	CHECK(LoopClock::FrameAt(kBar * 0.5, kBar, 96000) == 48000);
	CHECK(LoopClock::FrameAt(kBar * 0.99999999, kBar, 96000) == 95999);
	CHECK(LoopClock::FrameAt(kBar, kBar, 96000) == 95999);
	// The frame recorded at a position is the one played at it, at the
	// same tempo.
	unsigned frames = LoopClock::FramesFor(kBar, kTicksPerFrame);
	for (int frame = 0; frame < 1000; ++frame) {
		double position = LoopClock::PositionInLoop(frame * kTicksPerFrame, kBar);
		CHECK(LoopClock::FrameAt(position, kBar, frames) == static_cast<unsigned>(frame));
	}
}


void TestSizesCutTheLoopInSlices() {
	CHECK(LoopClock::Divisions(0) == 1);
	CHECK(LoopClock::Divisions(1) == 2);
	CHECK(LoopClock::Divisions(2) == 4);
	CHECK(LoopClock::Divisions(4) == 16);
	CHECK(LoopClock::Divisions(9) == 16);
	CHECK(LoopClock::Divisions(-1) == 1);
}

void TestStartFallsInTheSliceThatHoldsIt() {
	CHECK(LoopClock::SliceOf(7, 1) == 0);
	CHECK(LoopClock::SliceOf(7, 2) == 0);
	CHECK(LoopClock::SliceOf(8, 2) == 1);
	CHECK(LoopClock::SliceOf(7, 4) == 1);
	CHECK(LoopClock::SliceOf(15, 4) == 3);
	CHECK(LoopClock::SliceOf(5, 16) == 5);
	CHECK(LoopClock::SliceOf(20, 16) == 15);
}

void TestASliceRepeatsInStepWithTheSong() {
	const double loop = 4 * kBar;
	// Whole: the loop as it is.
	CHECK(LoopClock::PositionInSlice(kBar * 5.5, loop, 1, 0) == kBar * 1.5);
	// Quarters of a 4-bar loop are bars; slice 2 is the third bar, heard
	// in every bar, at the same place within the bar as the song.
	CHECK(LoopClock::PositionInSlice(0.0, loop, 4, 2) == kBar * 2);
	CHECK(LoopClock::PositionInSlice(kBar * 0.25, loop, 4, 2) == kBar * 2.25);
	CHECK(LoopClock::PositionInSlice(kBar * 7.25, loop, 4, 2) == kBar * 2.25);
	// Where the slice is the part the song is at, it plays as the whole
	// loop would.
	CHECK(LoopClock::PositionInSlice(kBar * 6.5, loop, 4, 2) == LoopClock::PositionInLoop(kBar * 6.5, loop));
	// A slice out of range is the nearest one.
	CHECK(LoopClock::PositionInSlice(0.0, loop, 4, 9) == kBar * 3);
}

}

int main() {
	TestPositionsWrapAtTheLoopsEnd();
	TestABarStartsAtTheFirstFrameOnABarLine();
	TestABarStartsLaterInTheBatch();
	TestNoBarStartsInTheBatch();
	TestFramesForALoop();
	TestFrameAtAPosition();
	TestSizesCutTheLoopInSlices();
	TestStartFallsInTheSliceThatHoldsIt();
	TestASliceRepeatsInStepWithTheSong();
	return ReportChecks("LoopClockTest");
}
