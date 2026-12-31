#include "LoopSelection.h"

int CLoopSelection::StepOf(double iValue) {
	const double scaled = iValue * kLoopCount + 0.5;
	if (scaled < 1.0) {
		return 0;
	}
	if (scaled >= kLoopCount) {
		return kLoopCount;
	}
	return static_cast<int>(scaled);
}

bool CLoopSelection::Update(int iClicked, bool iConnected, double iValue) {
	const int before = fSelected;
	if (iClicked >= 0 && iClicked < kLoopCount) {
		fSelected = iClicked;
	}
	if (!iConnected) {
		fInputStep = -1;
	}
	else {
		const int step = StepOf(iValue);
		if (step != fInputStep) {
			fInputStep = step;
			fSelected = step - 1;
		}
	}
	return fSelected != before;
}
