// Command-line tests for which loop is selected. Run with tests/run.sh.

#include "../LoopSelection.h"

#include "Check.h"

namespace {

// The value Launchnik's output A emits for loop n in Rec'n'Run mode.
double ValueOf(int iLoop) {
	return iLoop / 8.0;
}

void TestStepsAreReadAsACombinatorDoes() {
	CHECK(CLoopSelection::StepOf(0.0) == 0);
	CHECK(CLoopSelection::StepOf(-1.0) == 0);
	CHECK(CLoopSelection::StepOf(ValueOf(1)) == 1);
	CHECK(CLoopSelection::StepOf(ValueOf(8)) == 8);
	CHECK(CLoopSelection::StepOf(2.0) == 8);
	// Just either side of the half-way point between loops 2 and 3.
	CHECK(CLoopSelection::StepOf(2.49 / 8) == 2);
	CHECK(CLoopSelection::StepOf(2.51 / 8) == 3);
}

void TestANewDeviceHasLoop1() {
	CLoopSelection selection;
	CHECK(selection.Selected() == 0);
}

void TestButtonsSelect() {
	CLoopSelection selection;
	CHECK(selection.Update(3, false, 0.0));
	CHECK(selection.Selected() == 3);
	CHECK(!selection.Update(-1, false, 0.0));
	CHECK(selection.Selected() == 3);
}

void TestTheLoopInputSelectsOnAChange() {
	CLoopSelection selection;
	CHECK(selection.Update(-1, true, ValueOf(2)));
	CHECK(selection.Selected() == 1);
	// A button wins until the input changes again.
	CHECK(selection.Update(6, true, ValueOf(2)));
	CHECK(selection.Selected() == 6);
	CHECK(!selection.Update(-1, true, ValueOf(2)));
	CHECK(selection.Selected() == 6);
	CHECK(selection.Update(-1, true, ValueOf(3)));
	CHECK(selection.Selected() == 2);
	// 0 selects no loop, as a stopped Launchnik track says.
	CHECK(selection.Update(-1, true, 0.0));
	CHECK(selection.Selected() == -1);
}

void TestTheInputWinsInTheSameBatch() {
	CLoopSelection selection;
	selection.Update(4, true, ValueOf(2));
	CHECK(selection.Selected() == 1);
}

void TestUnpluggingChangesNothingAndPluggingInSelects() {
	CLoopSelection selection;
	selection.Update(-1, true, ValueOf(5));
	CHECK(!selection.Update(-1, false, 0.0));
	CHECK(selection.Selected() == 4);
	CHECK(selection.Update(-1, true, ValueOf(7)));
	CHECK(selection.Selected() == 6);
}

} // namespace

int main() {
	TestStepsAreReadAsACombinatorDoes();
	TestANewDeviceHasLoop1();
	TestButtonsSelect();
	TestTheLoopInputSelectsOnAChange();
	TestTheInputWinsInTheSameBatch();
	TestUnpluggingChangesNothingAndPluggingInSelects();
	return ReportChecks("LoopSelectionTest");
}
