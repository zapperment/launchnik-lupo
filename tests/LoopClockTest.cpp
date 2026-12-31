// Command-line tests for the timing helpers. Run with tests/run.sh.

#include <cmath>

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

void TestALoopStartsWhereItsLengthHasGoneBy() {
	const double loop = 4 * kBar;
	CHECK(LoopClock::BarStart(kBar, kTicksPerFrame, loop, 64) == -1);
	CHECK(LoopClock::BarStart(loop, kTicksPerFrame, loop, 64) == 0);
	CHECK(LoopClock::BarStart(3 * loop - 10 * kTicksPerFrame, kTicksPerFrame, loop, 64) == 10);
}

void TestBarsUntilALoopStarts() {
	const double loop = 4 * kBar;
	CHECK(LoopClock::BarsUntilStart(0.0, loop, kBar) == 4);
	CHECK(LoopClock::BarsUntilStart(kBar * 0.5, loop, kBar) == 4);
	CHECK(LoopClock::BarsUntilStart(kBar, loop, kBar) == 3);
	CHECK(LoopClock::BarsUntilStart(kBar * 3.5, loop, kBar) == 1);
	CHECK(LoopClock::BarsUntilStart(loop - 0.001, loop, kBar) == 1);
	CHECK(LoopClock::BarsUntilStart(loop + kBar * 2, loop, kBar) == 2);
	CHECK(LoopClock::BarsUntilStart(kBar * 0.5, kBar, kBar) == 1);
	CHECK(LoopClock::BarsUntilStart(0.0, 0.0, kBar) == 1);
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


LoopClock::SPart Part(int iStart, int iEnd, bool iReversed) {
	LoopClock::SPart part;
	part.fStart = iStart;
	part.fEnd = iEnd;
	part.fOf = 16;
	part.fReversed = iReversed;
	return part;
}

void TestReverseGoesBackwardsFrameByFrame() {
	const unsigned frames = LoopClock::FramesFor(kBar, kTicksPerFrame);
	const double frameLength = kBar / frames;
	for (unsigned frame = 0; frame < frames; ++frame) {
		const double position = LoopClock::PositionInLoop(frame * kTicksPerFrame, kBar);
		CHECK(LoopClock::FrameAt(LoopClock::PositionInPart(position, kBar, Part(0, 16, false), frameLength), kBar, frames) == frame);
		CHECK(LoopClock::FrameAt(LoopClock::PositionInPart(position, kBar, Part(0, 16, true), frameLength), kBar, frames) == frames - 1 - frame);
	}
	// Between the last frame and the loop's end.
	CHECK(LoopClock::PositionInPart(kBar - 0.25, kBar, Part(0, 16, true), 1.0) == 0.0);
}

void TestAPartRepeatsAtItsOwnLength() {
	const double step = kBar / 16;
	const LoopClock::SPart part = Part(4, 7, false);
	const LoopClock::SPart reversed = Part(4, 7, true);
	// Three steps shift against the loop's sixteen, and meet it again after
	// three rounds.
	for (int at = 0; at < 48; ++at) {
		CHECK(LoopClock::PositionInPart(at * step, kBar, part, 1.0) == (4 + at % 3) * step);
		CHECK(LoopClock::PositionInPart(at * step, kBar, reversed, 1.0) == (7 - at % 3) * step - 1.0);
	}
	CHECK(LoopClock::PositionInPart(16 * step, kBar, part, 1.0) != LoopClock::PositionInPart(0.0, kBar, part, 1.0));
	CHECK(LoopClock::PositionInPart(48 * step, kBar, part, 1.0) == LoopClock::PositionInPart(0.0, kBar, part, 1.0));
	// Four steps fit: every round is the same.
	for (int at = 0; at < 16; ++at) {
		CHECK(LoopClock::PositionInPart((16 + at) * step, kBar, Part(4, 8, false), 1.0) == LoopClock::PositionInPart(at * step, kBar, Part(4, 8, false), 1.0));
	}
}

void TestHowFarIntoAPart() {
	const double step = kBar / 16;
	CHECK(LoopClock::WithinPart(0.0, kBar, Part(4, 8, false)) == 0.0);
	CHECK(LoopClock::WithinPart(18 * step, kBar, Part(4, 8, false)) == 0.5);
	CHECK(LoopClock::WithinPart(kBar * 1.25, kBar, Part(0, 16, true)) == 0.25);
}

void TestTheSeamCarriesOnWhereTheRepeatBeforeEnded() {
	const double step = kBar / 16;
	const double fade = 100.0;
	double position = -1.0;
	// The whole loop has none.
	CHECK(LoopClock::SeamOfPart(0.0, kBar, Part(0, 16, false), 1.0, fade, position) == 0.0);
	// The second repeat of steps 4 to 7 comes after step 7.
	CHECK(LoopClock::SeamOfPart(3 * step, kBar, Part(4, 7, false), 1.0, fade, position) == 1.0);
	CHECK(position == 7 * step);
	CHECK(LoopClock::SeamOfPart(3 * step + 50.0, kBar, Part(4, 7, false), 1.0, fade, position) == 0.5);
	CHECK(position == 7 * step + 50.0);
	CHECK(LoopClock::SeamOfPart(3 * step + fade, kBar, Part(4, 7, false), 1.0, fade, position) == 0.0);
	// Where the loop starts again, in the middle of a repeat, there is none.
	CHECK(LoopClock::SeamOfPart(kBar, kBar, Part(4, 7, false), 1.0, fade, position) == 0.0);
	// Backwards, it carries on below the part's start, also across the
	// loop's.
	CHECK(LoopClock::SeamOfPart(3 * step, kBar, Part(4, 7, true), 1.0, fade, position) == 1.0);
	CHECK(position == 4 * step - 1.0);
	CHECK(LoopClock::SeamOfPart(4 * step, kBar, Part(0, 4, true), 1.0, fade, position) == 1.0);
	CHECK(position == kBar - 1.0);
}

// The step, of sixteen, at which iNext takes over when it is asked to at
// iFrom, and its anchor in steps.
double TakesOverAt(int iFrom, const LoopClock::SPart& iOld, const LoopClock::SPart& iNext, double& oAnchor) {
	const double step = kBar / 16;
	for (int batch = 0; batch < 20000; ++batch) {
		const double position = (iFrom + 0.3) * step + batch * 64 * kTicksPerFrame;
		const int frame = LoopClock::TakeOver(position, kTicksPerFrame, kBar, iOld, iNext, 64, oAnchor);
		if (frame >= 0) {
			oAnchor /= step;
			return std::floor((position + frame * kTicksPerFrame) / step * 100.0 + 0.5) / 100.0;
		}
	}
	return -1.0;
}

void TestANewPartWaitsForTheOldOneToFinish() {
	double anchor = -1.0;
	// From the whole loop: at its end, from the new part's beginning.
	CHECK(TakesOverAt(5, Part(0, 16, false), Part(4, 7, false), anchor) == 16.0);
	CHECK(anchor == 16.0);
	CHECK(TakesOverAt(5, Part(0, 16, false), Part(4, 8, false), anchor) == 16.0);
	CHECK(anchor == 0.0);
	// From a part of four steps to one of five, and of eight, which starts
	// every eight steps.
	CHECK(TakesOverAt(5, Part(0, 4, false), Part(0, 5, false), anchor) == 8.0);
	CHECK(anchor == 8.0);
	CHECK(TakesOverAt(9, Part(0, 4, false), Part(8, 16, false), anchor) == 16.0);
	CHECK(TakesOverAt(9, Part(0, 8, false), Part(8, 10, false), anchor) == 16.0);
	// From one that does not fit: to another at its end, wherever that is,
	// and back to one that does where that starts.
	LoopClock::SPart odd = Part(0, 3, false);
	odd.fAnchor = kBar;
	CHECK(TakesOverAt(20, odd, Part(0, 5, false), anchor) == 22.0);
	CHECK(anchor == 22.0);
	CHECK(TakesOverAt(20, odd, Part(0, 16, false), anchor) == 32.0);
	CHECK(anchor == 0.0);
}

void TestAPartStartsAtItsAnchor() {
	const double step = kBar / 16;
	LoopClock::SPart part = Part(4, 7, false);
	part.fAnchor = 16 * step;
	CHECK(LoopClock::PositionInPart(16 * step, kBar, part, 1.0) == 4 * step);
	CHECK(LoopClock::PositionInPart(20 * step, kBar, part, 1.0) == 5 * step);
	// Also after the song went back.
	CHECK(LoopClock::PositionInPart(15 * step, kBar, part, 1.0) == 6 * step);
	CHECK(LoopClock::IsSameStretch(part, Part(4, 7, true)));
	CHECK(!LoopClock::IsSameStretch(part, Part(4, 8, false)));
	CHECK(LoopClock::IsSameStretch(LoopClock::SPart(), Part(0, 16, false)));
}

}

int main() {
	TestPositionsWrapAtTheLoopsEnd();
	TestABarStartsAtTheFirstFrameOnABarLine();
	TestABarStartsLaterInTheBatch();
	TestNoBarStartsInTheBatch();
	TestALoopStartsWhereItsLengthHasGoneBy();
	TestBarsUntilALoopStarts();
	TestFramesForALoop();
	TestFrameAtAPosition();
	TestReverseGoesBackwardsFrameByFrame();
	TestAPartRepeatsAtItsOwnLength();
	TestHowFarIntoAPart();
	TestTheSeamCarriesOnWhereTheRepeatBeforeEnded();
	TestANewPartWaitsForTheOldOneToFinish();
	TestAPartStartsAtItsAnchor();
	return ReportChecks("LoopClockTest");
}
