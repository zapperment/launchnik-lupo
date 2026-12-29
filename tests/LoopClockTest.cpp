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


void TestReverseGoesBackwardsFrameByFrame() {
	const unsigned frames = LoopClock::FramesFor(kBar, kTicksPerFrame);
	const double frameLength = kBar / frames;
	for (unsigned frame = 0; frame < frames; ++frame) {
		const double forwards = LoopClock::PositionInLoop(frame * kTicksPerFrame, kBar);
		const double backwards = LoopClock::Reversed(forwards, kBar, frameLength);
		CHECK(LoopClock::FrameAt(backwards, kBar, frames) == frames - 1 - frame);
		// Twice reversed is forwards again.
		CHECK(LoopClock::FrameAt(LoopClock::Reversed(backwards, kBar, frameLength), kBar, frames) == frame);
	}
}

void TestReverseStaysWithinTheLoop() {
	CHECK(LoopClock::Reversed(0.0, kBar, 1.0) == kBar - 1.0);
	// Between the last frame and the loop's end.
	CHECK(LoopClock::Reversed(kBar - 0.25, kBar, 1.0) == 0.0);
}

}

int main() {
	TestPositionsWrapAtTheLoopsEnd();
	TestABarStartsAtTheFirstFrameOnABarLine();
	TestABarStartsLaterInTheBatch();
	TestNoBarStartsInTheBatch();
	TestFramesForALoop();
	TestFrameAtAPosition();
	TestReverseGoesBackwardsFrameByFrame();
	TestReverseStaysWithinTheLoop();
	return ReportChecks("LoopClockTest");
}
