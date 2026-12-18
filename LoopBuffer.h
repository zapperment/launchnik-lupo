#pragma once

#include "Jukebox.h"

// Vocabulary follows GLOSSARY.md: loop, take, overdub.
//
// The memory a loop or a layer is recorded into: a native object that the
// realtime controller makes when the realtime code asks for it, because
// realtime code may not allocate memory itself (docs/adr/0002). The header
// is followed by fFrames stereo frames, left and right interleaved, which
// start out silent.
struct SLoopBuffer {
	// Stereo frames after the header; 0 if the memory could not be had.
	TJBox_UInt32 fFrames;
	// Which request made it: a slot's memory is ready once its serial is
	// the slot's.
	TJBox_UInt32 fSerial;

	float* Samples() { return reinterpret_cast<float*>(this + 1); }
};

// Makes a buffer of iFrames frames for request iSerial: never null.
SLoopBuffer* MakeLoopBuffer(TJBox_UInt32 iFrames, TJBox_UInt32 iSerial);
