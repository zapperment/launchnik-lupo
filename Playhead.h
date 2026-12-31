#pragma once

// Vocabulary follows GLOSSARY.md: display, running. Copied from Rec'n'Run,
// where "pattern" is what a loop is here.
//
// Where the display draws the playhead. The realtime code reports where the
// pattern is, but the host passes that on to the display only now and then,
// at uneven times, so drawing just that makes the playhead jerk. Instead the
// playhead moves on at the pattern's speed between reports, and each report
// pulls it a quarter of the way towards where the report says it should be;
// a report far from it (a jump, a new pattern) moves it there at once.
// Knows nothing of the host, so that it can be tested on the command line;
// DisplayPanel.cpp keeps one in a native object of the display.
class CPlayhead {
public:
	// A report further than this from where the playhead is, as a part of
	// the pattern, moves it there at once.
	static const double kJumpDistance;
	// Or, if that is longer, than it moves in this many seconds: reports come
	// late by more than a short pattern's distance.
	static const double kJumpSeconds;
	// How much of the way towards a report a report pulls the playhead.
	static const double kPull;

	// Where to draw the playhead at iNowUS (microseconds of the system clock),
	// from 0 at the pattern's first beat to 1 at its end, or -1 to hide it.
	// iReported is the last report, from 0 to 1, or negative while the device
	// is not running; iSpeed is how much of the pattern passes per second.
	double Update(double iReported, double iSpeed, long long iNowUS);

private:
	bool fShown = false;
	double fLastReported = -1.0;
	// Where the playhead was at fBaseUS.
	double fBase = 0.0;
	long long fBaseUS = 0;
};
