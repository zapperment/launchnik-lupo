#include "LayerWriter.h"

void CLayerWriter::Write(float* ioSamples, unsigned iFrames, unsigned iFrame, float iLeft, float iRight, float iGain, bool iBackwards) {
	if (iFrames == 0 || iFrame >= iFrames) {
		return;
	}
	unsigned count = 1;
	if (fHasLast) {
		unsigned distance = (iBackwards ? fLast + iFrames - iFrame : iFrame + iFrames - fLast) % iFrames;
		if (distance == 0) {
			return;
		}
		if (distance <= kMaxFill) {
			count = distance;
		}
	}
	for (unsigned i = 0; i < count; ++i) {
		// From the new frame back towards the last one written.
		unsigned frame = (iBackwards ? iFrame + i : iFrame + iFrames - i) % iFrames;
		ioSamples[2 * frame] += iLeft * iGain;
		ioSamples[2 * frame + 1] += iRight * iGain;
	}
	fHasLast = true;
	fLast = iFrame;
}
