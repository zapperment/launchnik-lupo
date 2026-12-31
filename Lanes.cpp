#include "Lanes.h"

namespace Lanes {

int Units(double iTicks) {
	const int units = static_cast<int>(iTicks / kUnitTicks + 0.5);
	return units < 1 ? 1 : (units > kMostUnits ? kMostUnits : units);
}

int Convert(int iValue, int iFrom, int iTo) {
	return iFrom > 0 ? static_cast<int>((2LL * iValue * iTo + iFrom) / (2LL * iFrom)) : 0;
}

int GridUnits(int iGrid, int iBarUnits) {
	if (iGrid <= 0) {
		return iBarUnits > 0 ? iBarUnits : 1;
	}
	return 32 >> (iGrid < kGrids ? iGrid : kGrids - 1);
}

int Snap(const SMarkers& iMarkers, bool iEnd, double iUnit, int iGridUnits, int iLoopUnits) {
	const int grid = iGridUnits > 0 ? iGridUnits : 1;
	const double unit = iUnit > 0.0 ? iUnit : 0.0;
	int line = static_cast<int>(unit / grid + 0.5) * grid;
	if (iEnd) {
		const int first = (iMarkers.fStart / grid + 1) * grid;
		if (line < first) {
			line = first;
		}
		// The loop's end counts as a line, also if it is not on the grid.
		return line > iLoopUnits || iLoopUnits - unit < (unit > line ? unit - line : line - unit) ? iLoopUnits : line;
	}
	const int last = (iMarkers.fEnd - 1) / grid * grid;
	return line > last ? last : line;
}

int Request(int iLoop, bool iEnd, int iUnit, int iPrevious) {
	// Requests for the same come in two kinds, used in turn: odd and even.
	const int request = 1 + 2 * ((iLoop * 2 + (iEnd ? 1 : 0)) * (kMostUnits + 1) + iUnit);
	return iPrevious % 2 == 1 ? request + 1 : request;
}

bool ReadRequest(int iRequest, int& oLoop, bool& oEnd, int& oUnit) {
	if (iRequest < 1 || iRequest > kMostRequests) {
		return false;
	}
	const int request = (iRequest - 1) / 2;
	oUnit = request % (kMostUnits + 1);
	oEnd = request / (kMostUnits + 1) % 2 == 1;
	oLoop = request / (kMostUnits + 1) / 2;
	return true;
}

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
