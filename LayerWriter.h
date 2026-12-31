#pragma once

// Vocabulary follows GLOSSARY.md: take, overdub, step.
//
// Adds what is recorded to a layer: the stereo frames, left and right
// interleaved, that a take or an overdub records into. A layer starts out
// silent, so adding is all recording ever does, and a later round of the
// same step adds to the one before. When the song's tempo differs from the
// loop's recorded tempo, a frame of the song can fall on more than one frame
// of the layer, or none: each layer frame from the one after the last
// written up to the new one gets the sample, and a frame already written is
// not written again. Knows nothing of the host, so that it can be tested on
// the command line.
class CLayerWriter {
public:
	// More layer frames than this between two writes is a jump, not a
	// faster tempo: only the new frame is written.
	static const unsigned kMaxFill = 16;

	// The next write is the first of a new recording.
	void Restart() { fHasLast = false; }

	// Adds iLeft and iRight, times iGain, at iFrame of the iFrames frames of
	// ioSamples. iBackwards says that the writes go from the layer's end to
	// its start, as in reverse, so that skipped frames are filled that way;
	// call Restart when it changes.
	void Write(float* ioSamples, unsigned iFrames, unsigned iFrame, float iLeft, float iRight, float iGain, bool iBackwards = false);

private:
	bool fHasLast = false;
	unsigned fLast = 0;
};
