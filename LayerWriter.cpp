#include "LayerWriter.h"

void CLayerWriter::Write(float* ioSamples, unsigned iFrames, unsigned iFrame, float iLeft, float iRight, float iGain) {
	if (iFrames == 0 || iFrame >= iFrames) {
		return;
	}
	unsigned count = 1;
	unsigned first = iFrame;
	if (fHasLast) {
		unsigned distance = (iFrame + iFrames - fLast) % iFrames;
		if (distance == 0) {
			return;
		}
		if (distance <= kMaxFill) {
			count = distance;
			first = (fLast + 1) % iFrames;
		}
	}
	for (unsigned i = 0; i < count; ++i) {
		unsigned frame = (first + i) % iFrames;
		ioSamples[2 * frame] += iLeft * iGain;
		ioSamples[2 * frame + 1] += iRight * iGain;
	}
	fHasLast = true;
	fLast = iFrame;
}
