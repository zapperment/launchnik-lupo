#include "Lanes.h"

namespace Lanes {

int Next(const bool iEmpty[kCount], int iSelected, bool iClicked) {
	if (!iClicked) {
		for (int lane = 0; lane < kCount; ++lane) {
			if (iEmpty[lane]) {
				return lane;
			}
		}
	}
	return iSelected >= 0 && iSelected < kCount ? iSelected : 0;
}

bool IsHeard(const bool iMuted[kCount], const bool iSoloed[kCount], int iLane) {
	for (int lane = 0; lane < kCount; ++lane) {
		if (iSoloed[lane]) {
			return iSoloed[iLane];
		}
	}
	return !iMuted[iLane];
}

}
