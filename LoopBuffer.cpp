#include "LoopBuffer.h"

#include <cstring>
#include <new>

SLoopBuffer* MakeLoopBuffer(TJBox_UInt32 iFrames, TJBox_UInt32 iSerial) {
	std::size_t bytes = sizeof(SLoopBuffer) + static_cast<std::size_t>(iFrames) * 2 * sizeof(float);
	void* block = ::operator new(bytes, std::nothrow);
	if (block == nullptr) {
		// Out of memory: a buffer without frames says so.
		iFrames = 0;
		bytes = sizeof(SLoopBuffer);
		block = ::operator new(bytes);
	}
	// Silence, and every page of it touched now rather than while
	// recording.
	std::memset(block, 0, bytes);
	SLoopBuffer* buffer = static_cast<SLoopBuffer*>(block);
	buffer->fFrames = iFrames;
	buffer->fSerial = iSerial;
	return buffer;
}
