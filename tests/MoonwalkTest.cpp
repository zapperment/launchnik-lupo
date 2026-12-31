// Command-line tests for the moonwalk. Run with tests/run.sh.

#include "../Moonwalk.h"

#include <cmath>
#include <cstring>
#include <initializer_list>

#include "Check.h"

namespace {

const double kSixteenth = 3840.0;
const double kBar = 16 * kSixteenth;
const int kSixteenthGrid = 2;
// About a batch at 120 BPM, and not a divisor of a bar.
const double kBatch = 41.7;

// What was heard of each sixteenth: '<' backwards, '>' forwards.
struct SHeard {
	char fText[256] = {};
	int fLength = 0;
	bool operator==(const char* iText) const { return std::strcmp(fText, iText) == 0; }
	// Whether every bar sounds as iText, a bar long.
	bool Repeats(const char* iText) const {
		for (int at = 0; at < fLength; ++at) {
			if (fText[at] != iText[at % 16]) {
				return false;
			}
		}
		return fLength > 0 && fLength % 16 == 0;
	}
};

// A press of the button, from and to song positions in sixteenths.
struct SPress {
	double fFrom;
	double fTo;
};

// Plays a moonwalk from iFrom for iTicks, pressing as iPresses say. Returns
// what each sixteenth sounded like in its middle.
SHeard Play(CMoonwalk& ioMoonwalk, double iFrom, double iTicks, std::initializer_list<SPress> iPresses, double iLength = kBar) {
	SHeard heard;
	double next = (std::floor(iFrom / kSixteenth) + 0.5) * kSixteenth;
	double before = iFrom - kBatch;
	for (double position = iFrom; position < iFrom + iTicks; position += kBatch) {
		const double at = std::fmod(position, iLength);
		ioMoonwalk.Advance(kBatch);
		for (const SPress& press : iPresses) {
			const double from = press.fFrom * kSixteenth;
			const double to = press.fTo * kSixteenth;
			if (from > before && from <= position) {
				ioMoonwalk.Press(at, iLength, kSixteenthGrid);
			}
			if (to > before && to <= position) {
				ioMoonwalk.Release();
			}
		}
		if (position >= next && heard.fLength < 255) {
			heard.fText[heard.fLength++] = ioMoonwalk.IsReversed(at, iLength) ? '<' : '>';
			next += kSixteenth;
		}
		before = position;
	}
	return heard;
}

void TestTheMoonwalkRepeatsWhatWasHeld() {
	CMoonwalk moonwalk;
	CHECK(Play(moonwalk, 0.0, kBar, { { 3, 6 }, { 11, 13 } }) == ">>><<<>>>>><<>>>");
	CHECK(moonwalk.IsListening());
	CHECK(Play(moonwalk, kBar, 3 * kBar, {}).Repeats(">>><<<>>>>><<>>>"));
	CHECK(!moonwalk.IsListening() && moonwalk.IsOn() && moonwalk.Count() == 4);
}

void TestItIsBackwardsAtOnce() {
	CMoonwalk moonwalk;
	moonwalk.Press(3.7 * kSixteenth, kBar, kSixteenthGrid);
	CHECK(moonwalk.IsReversed(3.7 * kSixteenth, kBar));
}

void TestStretchesSnapToTheGrid() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 2 * kBar, { { 2.7, 5.7 }, { 8.3, 10.3 } });
	CHECK(Play(moonwalk, 2 * kBar, kBar, {}) == ">>><<<>><<>>>>>>");
}

void TestAShortPressIsAStep() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 2 * kBar, { { 3.8, 4.1 }, { 8.1, 8.2 }, { 15.1, 15.2 } });
	CHECK(Play(moonwalk, 2 * kBar, kBar, {}) == ">>>><>>><>>>>>><");
}

void TestAStretchGoesOnPastTheLoopsEnd() {
	CMoonwalk moonwalk;
	CHECK(Play(moonwalk, 0.0, 2 * kBar, { { 14, 18 } }) == ">>>>>>>>>>>>>><<<<>>>>>>>>>>>><<");
	CHECK(Play(moonwalk, 2 * kBar, 2 * kBar, {}).Repeats("<<>>>>>>>>>>>><<"));
	// Pressed a little before the one.
	Play(moonwalk, 4 * kBar, 2 * kBar, { { 79.8, 83 } });
	CHECK(Play(moonwalk, 6 * kBar, kBar, {}) == "<<<>>>>>>>>>>>>>");
}

void TestPlayingAcrossTheLoopsEnd() {
	CMoonwalk moonwalk;
	CHECK(Play(moonwalk, 0.0, 2 * kBar, { { 12, 13 }, { 18, 20 }, { 24, 25 } }) == ">>>>>>>>>>>><>>>>><<>>>><>>><>>>");
	CHECK(Play(moonwalk, 2 * kBar, kBar, {}) == ">><<>>>><>>><>>>");
}

void TestHeldForTheWholeLoop() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 4 * kBar, { { 5, 40 } });
	CHECK(Play(moonwalk, 4 * kBar, kBar, {}) == "<<<<<<<<<<<<<<<<");
	CHECK(moonwalk.Count() == 1 && moonwalk.Turn(0, 32) == 0 && !moonwalk.IsListening());
}

void TestPlayingOnPastTheRoundKeepsTheFirstPress() {
	for (double off : { -0.3, 0.0, 0.3 }) {
		CMoonwalk moonwalk;
		Play(moonwalk, 0.0, 3 * kBar, { { 4, 6 }, { 8, 9 }, { 20 + off, 22 } });
		CHECK(Play(moonwalk, 3 * kBar, kBar, {}) == ">>>><<>><>>>>>>>");
	}
}

void TestALaterPressStartsAnew() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 2 * kBar, { { 4, 6 } });
	Play(moonwalk, 2 * kBar, 2 * kBar, { { 34, 35 } });
	CHECK(Play(moonwalk, 4 * kBar, kBar, {}) == ">><>>>>>>>>>>>>>");
}

void TestStretchesThatMeetBecomeOne() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 2 * kBar, { { 4, 6 }, { 6.2, 8 } });
	CHECK(moonwalk.Count() == 2);
	CHECK(Play(moonwalk, 2 * kBar, kBar, {}) == ">>>><<<<>>>>>>>>");
}

void TestStoppingKeepsWhatWasPlayed() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 7 * kSixteenth, { { 4, 9 } });
	moonwalk.StopListening();
	CHECK(!moonwalk.IsListening() && moonwalk.IsOn());
	CHECK(moonwalk.Count() == 2 && moonwalk.Turn(0, 32) == 8 && moonwalk.Turn(1, 32) >= 12);
	CHECK(!moonwalk.IsReversed(0.0, kBar) && moonwalk.IsReversed(4 * kSixteenth, kBar));
}

void TestMoreStretchesThanFitAreLeftOut() {
	CMoonwalk moonwalk;
	for (int step = 0; step < 50; ++step) {
		moonwalk.Advance(kSixteenth);
		moonwalk.Press(2 * step * kSixteenth, 8 * kBar, kSixteenthGrid);
		moonwalk.Advance(kSixteenth);
		moonwalk.Release();
	}
	CHECK(moonwalk.Count() == CMoonwalk::kMost);
	CHECK(moonwalk.IsReversed(62.5 * kSixteenth, 8 * kBar) && !moonwalk.IsReversed(64.5 * kSixteenth, 8 * kBar));
}

void TestALoopThatEndsOffTheGrid() {
	// Three quarters on a grid of halves: near the end is the start, and the
	// second step is a short one.
	CMoonwalk start;
	start.Press(11.5 * kSixteenth, 12 * kSixteenth, 16);
	start.Release();
	CHECK(start.Count() == 2 && start.Turn(0, 24) == 0 && start.Turn(1, 24) == 16);
	CMoonwalk last;
	last.Press(8 * kSixteenth, 12 * kSixteenth, 16);
	last.Release();
	CHECK(last.Count() == 1 && last.Turn(0, 24) == 16);
}

void TestTurnsMoveWithTheTimeSignature() {
	CMoonwalk moonwalk;
	moonwalk.Press(8 * kSixteenth, kBar, kSixteenthGrid);
	moonwalk.Release();
	CHECK(moonwalk.Turn(0, 32) == 16 && moonwalk.Turn(0, 24) == 12);
}

}

void TestAStretchCanBeSwitchedOffAndOn() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 2 * kBar, { { 3, 6 }, { 11, 13 } });
	const int units = 32;
	moonwalk.Switch(6, units);
	CHECK(moonwalk.IsOff(0) && !moonwalk.IsOff(1) && moonwalk.Count() == 4);
	CHECK(Play(moonwalk, 2 * kBar, 2 * kBar, {}).Repeats(">>>>>>>>>>><<>>>"));
	// Its end is not in it, and neither is what lies between.
	moonwalk.Switch(12, units);
	moonwalk.Switch(26, units);
	CHECK(moonwalk.IsOff(0) && !moonwalk.IsOff(1));
	moonwalk.Switch(25, units);
	CHECK(Play(moonwalk, 4 * kBar, kBar, {}).Repeats(">>>>>>>>>>>>>>>>"));
	CHECK(moonwalk.IsOn());
	moonwalk.Switch(11, units);
	moonwalk.Switch(22, units);
	CHECK(Play(moonwalk, 5 * kBar, kBar, {}).Repeats(">>><<<>>>>><<>>>"));
}

void TestTheLastStretchCanBeSwitchedOff() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 2 * kBar, { { 12, 16 } });
	CHECK(moonwalk.Count() == 1);
	moonwalk.Switch(31, 32);
	CHECK(Play(moonwalk, 2 * kBar, kBar, {}).Repeats(">>>>>>>>>>>>>>>>"));
}

void TestPlayingOnKeepsOtherStretchesOff() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 9 * kSixteenth, { { 5, 7 } });
	moonwalk.Switch(10, 32);
	// One after it, and, in the next round, one before it.
	Play(moonwalk, 9 * kSixteenth, 7 * kSixteenth, { { 11, 13 } });
	Play(moonwalk, kBar, kBar, { { 17, 18 } });
	CHECK(moonwalk.Count() == 6 && !moonwalk.IsOff(0) && moonwalk.IsOff(1) && !moonwalk.IsOff(2));
	CHECK(Play(moonwalk, 2 * kBar, kBar, {}).Repeats("><>>>>>>>>><<>>>"));
}

void TestAStretchPlayedAgainIsOn() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 6 * kSixteenth, { { 4, 5 } });
	moonwalk.Switch(8, 32);
	CHECK(moonwalk.IsOff(0));
	// Up to where it starts, in the next round.
	Play(moonwalk, 6 * kSixteenth, 15 * kSixteenth, { { 16 + 2, 16 + 4 } });
	CHECK(moonwalk.Count() == 2 && !moonwalk.IsOff(0));
}

void TestANewMoonwalkHasNothingOff() {
	CMoonwalk moonwalk;
	Play(moonwalk, 0.0, 2 * kBar, { { 3, 6 } });
	moonwalk.Switch(6, 32);
	Play(moonwalk, 2 * kBar, kBar, { { 32 + 8, 32 + 9 } });
	CHECK(moonwalk.Count() == 2 && !moonwalk.IsOff(0));
}

void TestStepsCanBeAdded() {
	CMoonwalk moonwalk;
	// Anywhere in the third sixteenth, and in the last one.
	moonwalk.AddStep(5, kBar, kSixteenthGrid);
	moonwalk.AddStep(31, kBar, kSixteenthGrid);
	CHECK(moonwalk.IsOn() && !moonwalk.IsListening() && moonwalk.Count() == 3);
	CHECK(Play(moonwalk, 0.0, 2 * kBar, {}).Repeats(">><>>>>>>>>>>>><"));
	moonwalk.AddStep(20, kBar, 8);
	CHECK(Play(moonwalk, 0.0, kBar, {}).Repeats(">><>>>>><<<<>>><"));
}

void TestAddedStepsStaySeparate() {
	CMoonwalk moonwalk;
	moonwalk.AddStep(8, kBar, kSixteenthGrid);
	moonwalk.AddStep(12, kBar, kSixteenthGrid);
	moonwalk.AddStep(10, kBar, kSixteenthGrid);
	CHECK(moonwalk.Count() == 6);
	CHECK(Play(moonwalk, 0.0, kBar, {}).Repeats(">>>><<<>>>>>>>>>"));
	CHECK(moonwalk.Switch(11, 32));
	CHECK(moonwalk.IsOff(1) && Play(moonwalk, 0.0, kBar, {}).Repeats(">>>><><>>>>>>>>>"));
	// One in front of it moves on what is off.
	moonwalk.AddStep(0, kBar, kSixteenthGrid);
	CHECK(!moonwalk.IsOff(1) && moonwalk.IsOff(2) && !moonwalk.IsOff(3));
	CHECK(Play(moonwalk, 0.0, kBar, {}).Repeats("<>>><><>>>>>>>>>"));
}

void TestAStepOnlyFillsWhatIsFree() {
	CMoonwalk moonwalk;
	moonwalk.AddStep(4, kBar, kSixteenthGrid);
	moonwalk.AddStep(10, kBar, kSixteenthGrid);
	moonwalk.AddStep(8, kBar, 16);
	CHECK(moonwalk.Count() == 6 && moonwalk.Turn(2, 32) == 6 && moonwalk.Turn(3, 32) == 10);
	// Nothing to add on a stretch.
	moonwalk.AddStep(4, kBar, kSixteenthGrid);
	CHECK(moonwalk.Count() == 6);
	CHECK(!moonwalk.Switch(20, 32));
}

void TestNoMoreStepsThanFit() {
	CMoonwalk moonwalk;
	for (int unit = 0; unit < 4 * 32; unit += 2) {
		moonwalk.AddStep(unit, 4 * kBar, 1);
	}
	CHECK(moonwalk.Count() == CMoonwalk::kMost);
	CHECK(moonwalk.Turn(CMoonwalk::kMost - 1, 4 * 32) == CMoonwalk::kMost - 1);
}

int main() {
	TestTheMoonwalkRepeatsWhatWasHeld();
	TestItIsBackwardsAtOnce();
	TestStretchesSnapToTheGrid();
	TestAShortPressIsAStep();
	TestAStretchGoesOnPastTheLoopsEnd();
	TestPlayingAcrossTheLoopsEnd();
	TestHeldForTheWholeLoop();
	TestPlayingOnPastTheRoundKeepsTheFirstPress();
	TestALaterPressStartsAnew();
	TestStretchesThatMeetBecomeOne();
	TestStoppingKeepsWhatWasPlayed();
	TestMoreStretchesThanFitAreLeftOut();
	TestALoopThatEndsOffTheGrid();
	TestTurnsMoveWithTheTimeSignature();
	TestAStretchCanBeSwitchedOffAndOn();
	TestTheLastStretchCanBeSwitchedOff();
	TestPlayingOnKeepsOtherStretchesOff();
	TestAStretchPlayedAgainIsOn();
	TestANewMoonwalkHasNothingOff();
	TestStepsCanBeAdded();
	TestAddedStepsStaySeparate();
	TestAStepOnlyFillsWhatIsFree();
	TestNoMoreStepsThanFit();
	return ReportChecks("MoonwalkTest");
}
