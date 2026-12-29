// Command-line tests for writing into a layer. Run with tests/run.sh.

#include "../LayerWriter.h"

#include "Check.h"

namespace {

const unsigned kFrames = 8;

void Clear(float* oSamples) {
	for (unsigned i = 0; i < 2 * kFrames; ++i) {
		oSamples[i] = 0.0f;
	}
}

void TestFramesAreAddedLeftAndRight() {
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 2, 0.5f, -0.25f, 1.0f);
	CHECK(samples[4] == 0.5f);
	CHECK(samples[5] == -0.25f);
	CHECK(samples[0] == 0.0f && samples[6] == 0.0f);
}

void TestALaterRoundAddsToTheFirst() {
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	for (unsigned round = 0; round < 2; ++round) {
		for (unsigned frame = 0; frame < kFrames; ++frame) {
			writer.Write(samples, kFrames, frame, 0.25f, 0.25f, 1.0f);
		}
	}
	for (unsigned i = 0; i < 2 * kFrames; ++i) {
		CHECK(samples[i] == 0.5f);
	}
}

void TestTheGainScales() {
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 0, 1.0f, 1.0f, 0.5f);
	CHECK(samples[0] == 0.5f && samples[1] == 0.5f);
}

void TestASkippedFrameIsFilled() {
	// A faster song than the loop's recorded tempo.
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 1, 1.0f, 1.0f, 1.0f);
	writer.Write(samples, kFrames, 3, 0.5f, 0.5f, 1.0f);
	CHECK(samples[2] == 1.0f);
	CHECK(samples[4] == 0.5f);
	CHECK(samples[6] == 0.5f);
}

void TestAFrameIsWrittenOnce() {
	// A slower song than the loop's recorded tempo.
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 4, 1.0f, 1.0f, 1.0f);
	writer.Write(samples, kFrames, 4, 1.0f, 1.0f, 1.0f);
	CHECK(samples[8] == 1.0f);
}

void TestFillingWrapsAtTheEnd() {
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 7, 1.0f, 1.0f, 1.0f);
	writer.Write(samples, kFrames, 1, 0.5f, 0.5f, 1.0f);
	CHECK(samples[14] == 1.0f);
	CHECK(samples[0] == 0.5f);
	CHECK(samples[2] == 0.5f);
}

void TestAJumpIsNotFilled() {
	const unsigned frames = 100;
	float samples[2 * frames] = {};
	CLayerWriter writer;
	writer.Write(samples, frames, 0, 1.0f, 1.0f, 1.0f);
	writer.Write(samples, frames, 50, 1.0f, 1.0f, 1.0f);
	CHECK(samples[2 * 25] == 0.0f);
	CHECK(samples[2 * 50] == 1.0f);
}

void TestARestartIsNotFilled() {
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 1, 1.0f, 1.0f, 1.0f);
	writer.Restart();
	writer.Write(samples, kFrames, 3, 1.0f, 1.0f, 1.0f);
	CHECK(samples[4] == 0.0f);
	writer.Restart();
	writer.Write(samples, kFrames, 1, 1.0f, 1.0f, 1.0f);
	CHECK(samples[2] == 2.0f);
}

void TestSkippedFramesAreFilledBackwards() {
	// In reverse, with a faster song than the loop's recorded tempo.
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 5, 1.0f, 1.0f, 1.0f, true);
	writer.Write(samples, kFrames, 3, 0.5f, 0.5f, 1.0f, true);
	writer.Write(samples, kFrames, 3, 0.5f, 0.5f, 1.0f, true);
	CHECK(samples[2 * 5] == 1.0f);
	CHECK(samples[2 * 4] == 0.5f);
	CHECK(samples[2 * 3] == 0.5f);
	CHECK(samples[2 * 2] == 0.0f && samples[2 * 6] == 0.0f);
}

void TestFillingBackwardsWrapsAtTheStart() {
	float samples[2 * kFrames];
	Clear(samples);
	CLayerWriter writer;
	writer.Write(samples, kFrames, 0, 1.0f, 1.0f, 1.0f, true);
	writer.Write(samples, kFrames, 6, 0.5f, 0.5f, 1.0f, true);
	CHECK(samples[0] == 1.0f);
	CHECK(samples[2 * 7] == 0.5f);
	CHECK(samples[2 * 6] == 0.5f);
	CHECK(samples[2 * 1] == 0.0f);
}

}

int main() {
	TestFramesAreAddedLeftAndRight();
	TestALaterRoundAddsToTheFirst();
	TestTheGainScales();
	TestASkippedFrameIsFilled();
	TestAFrameIsWrittenOnce();
	TestFillingWrapsAtTheEnd();
	TestAJumpIsNotFilled();
	TestARestartIsNotFilled();
	TestSkippedFramesAreFilledBackwards();
	TestFillingBackwardsWrapsAtTheStart();
	return ReportChecks("LayerWriterTest");
}
