#include "LoopClock.h"

#include <cmath>

namespace LoopClock {

namespace {
// Rounding errors in song positions, in ticks.
const double kTolerance = 1e-6;
}

double PositionInLoop(double iPosition, double iLength) {
	if (iLength <= 0.0) {
		return 0.0;
	}
	double position = std::fmod(iPosition, iLength);
	if (position < 0.0) {
		position += iLength;
	}
	if (position >= iLength) {
		position = 0.0;
	}
	return position;
}

int BarStart(double iPosition, double iTicksPerFrame, double iBarLength, int iFrames) {
	if (iBarLength <= 0.0 || iTicksPerFrame <= 0.0) {
		return -1;
	}
	double next = std::ceil((iPosition - kTolerance) / iBarLength) * iBarLength;
	double frame = std::ceil((next - iPosition) / iTicksPerFrame - kTolerance);
	if (frame < 0.0) {
		frame = 0.0;
	}
	return frame < iFrames ? static_cast<int>(frame) : -1;
}

unsigned FramesFor(double iLength, double iTicksPerFrame) {
	if (iLength <= 0.0 || iTicksPerFrame <= 0.0) {
		return 0;
	}
	return static_cast<unsigned>(std::ceil(iLength / iTicksPerFrame - kTolerance));
}

unsigned FrameAt(double iPosition, double iLength, unsigned iFrames) {
	if (iLength <= 0.0 || iFrames == 0) {
		return 0;
	}
	// A position on a frame, give or take rounding, falls on that frame.
	double frame = std::floor(iPosition / iLength * iFrames + 1e-6);
	if (frame < 0.0) {
		return 0;
	}
	return frame >= iFrames ? iFrames - 1 : static_cast<unsigned>(frame);
}

int Divisions(int iSize) {
	if (iSize <= 0) {
		return 1;
	}
	return 1 << (iSize > 4 ? 4 : iSize);
}

int SliceOf(int iStart, int iDivisions) {
	if (iDivisions <= 1 || iStart <= 0) {
		return 0;
	}
	if (iStart > 15) {
		iStart = 15;
	}
	return iStart * iDivisions / 16;
}

double PositionInSlice(double iPosition, double iLength, int iDivisions, int iSlice) {
	if (iDivisions <= 1) {
		return PositionInLoop(iPosition, iLength);
	}
	if (iSlice < 0) {
		iSlice = 0;
	}
	if (iSlice >= iDivisions) {
		iSlice = iDivisions - 1;
	}
	const double slice = iLength / iDivisions;
	return iSlice * slice + PositionInLoop(iPosition, slice);
}

}
