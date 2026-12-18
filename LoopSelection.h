#pragma once

// Vocabulary follows GLOSSARY.md: selected loop, loop input.
//
// Which loop is the selected loop: chosen with a loop button or through the
// loop input, whichever changed last. The loop input's value is read as a
// Combinator reads pattern selection, the nearest of nine evenly spaced steps
// from 0 to 1: 0 for no loop, 1 to 8 for loops 1 to 8, as Rec'n'Run's
// pattern input does. No Jukebox calls, so that it can be tested without
// Reason.
class CLoopSelection {
public:
	static const int kLoopCount = 8;

	static int StepOf(double iValue);

	// Once a batch: the loop button clicked, 0 to 7, or -1 for none, and the
	// loop input. Returns true if the selection changed. If both change in the
	// same batch, the loop input wins. Unplugging the loop input changes
	// nothing; plugging it in chooses the loop it says.
	bool Update(int iClicked, bool iConnected, double iValue);

	// The selected loop, 0 to 7, or -1 for none.
	int Selected() const { return fSelected; }

private:
	// A new device has loop 1 selected.
	int fSelected = 0;
	// The loop input's last step, or -1 while no cable is in it.
	int fInputStep = -1;
};
