#include "Playhead.h"

const double CPlayhead::kJumpDistance = 0.05;
const double CPlayhead::kJumpSeconds = 0.1;
const double CPlayhead::kPull = 0.25;

namespace {

// iValue wrapped into 0 to 1.
double Wrap(double iValue) {
	double wrapped = iValue - static_cast<double>(static_cast<long long>(iValue));
	if (wrapped < 0.0) {
		wrapped += 1.0;
	}
	return wrapped;
}

} // namespace

double CPlayhead::Update(double iReported, double iSpeed, long long iNowUS) {
	if (iReported < 0.0) {
		fShown = false;
		fLastReported = -1.0;
		return -1.0;
	}
	const double speed = iSpeed > 0.0 ? iSpeed : 0.0;
	if (!fShown) {
		fShown = true;
		fLastReported = iReported;
		fBase = iReported;
		fBaseUS = iNowUS;
		return fBase;
	}
	double now = Wrap(fBase + speed * static_cast<double>(iNowUS - fBaseUS) / 1e6);
	if (iReported != fLastReported) {
		fLastReported = iReported;
		// The shorter way round, so that a report just after the pattern
		// starts again is close to a playhead just before its end.
		double error = iReported - now;
		if (error > 0.5) {
			error -= 1.0;
		}
		else if (error < -0.5) {
			error += 1.0;
		}
		const double jump = speed * kJumpSeconds > kJumpDistance ? speed * kJumpSeconds : kJumpDistance;
		now = error > jump || error < -jump ? iReported : Wrap(now + error * kPull);
	}
	fBase = now;
	fBaseUS = iNowUS;
	return now;
}
