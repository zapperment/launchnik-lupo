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

int BarsUntilStart(double iPosition, double iLength, double iBarLength) {
	if (iLength <= 0.0 || iBarLength <= 0.0) {
		return 1;
	}
	const double left = iLength - PositionInLoop(iPosition, iLength);
	const int bars = static_cast<int>(std::ceil(left / iBarLength - kTolerance));
	return bars < 1 ? 1 : bars;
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

namespace {

bool Fits(const SPart& iPart) {
	const int steps = iPart.fEnd - iPart.fStart;
	return steps > 0 && iPart.fOf % steps == 0;
}

}

bool IsSameStretch(const SPart& iA, const SPart& iB) {
	return static_cast<long long>(iA.fStart) * iB.fOf == static_cast<long long>(iB.fStart) * iA.fOf &&
		static_cast<long long>(iA.fEnd) * iB.fOf == static_cast<long long>(iB.fEnd) * iA.fOf;
}

int TakeOver(double iPosition, double iTicksPerFrame, double iLength, const SPart& iOld, const SPart& iNext, int iFrames, double& oAnchor) {
	const double old = iLength * (iOld.fEnd - iOld.fStart) / iOld.fOf;
	const double next = iLength * (iNext.fEnd - iNext.fStart) / iNext.fOf;
	oAnchor = 0.0;
	if (!Fits(iNext)) {
		const int frame = BarStart(iPosition - iOld.fAnchor, iTicksPerFrame, old, iFrames);
		if (frame >= 0) {
			// Exactly where the old repeat ended, not at the frame after.
			oAnchor = iOld.fAnchor + std::floor((iPosition + frame * iTicksPerFrame - iOld.fAnchor) / old + 0.5) * old;
		}
		return frame;
	}
	const int frame = BarStart(iPosition, iTicksPerFrame, next, iFrames);
	if (frame < 0 || !Fits(iOld)) {
		return frame;
	}
	const double start = std::floor((iPosition + frame * iTicksPerFrame) / next + 0.5) * next;
	const double within = PositionInLoop(start - iOld.fAnchor, old);
	return within < 1.0 || within > old - 1.0 ? frame : -1;
}

double WithinPart(double iPosition, double iLength, const SPart& iPart) {
	const double part = iLength * (iPart.fEnd - iPart.fStart) / iPart.fOf;
	return part > 0.0 ? PositionInLoop(iPosition - iPart.fAnchor, part) / part : 0.0;
}

double PositionInPart(double iPosition, double iLength, const SPart& iPart, double iFrameLength) {
	const double start = iLength * iPart.fStart / iPart.fOf;
	const double part = iLength * (iPart.fEnd - iPart.fStart) / iPart.fOf;
	const double within = PositionInLoop(iPosition - iPart.fAnchor, part);
	if (!iPart.fReversed) {
		return start + within;
	}
	const double backwards = part - iFrameLength - within;
	return start + (backwards > 0.0 ? backwards : 0.0);
}

double SeamOfPart(double iPosition, double iLength, const SPart& iPart, double iFrameLength, double iFade, double& oPosition) {
	const double part = iLength * (iPart.fEnd - iPart.fStart) / iPart.fOf;
	oPosition = 0.0;
	if (part >= iLength || part <= 0.0 || iFade <= 0.0) {
		return 0.0;
	}
	const double within = PositionInLoop(iPosition - iPart.fAnchor, part);
	if (within >= iFade) {
		return 0.0;
	}
	const double start = iLength * iPart.fStart / iPart.fOf;
	oPosition = PositionInLoop(iPart.fReversed ? start - iFrameLength - within : start + part + within, iLength);
	return 1.0 - within / iFade;
}

}
