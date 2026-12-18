#include <cstring>
#include "Jukebox.h"
#include "LoopBuffer.h"
#include "Lupo.h"

void* JBox_Export_CreateNativeObject(const char iOperation[], const TJBox_Value iParams[], TJBox_UInt32 iCount) {
	if (std::strcmp(iOperation, "Instance") == 0 && iCount >= 1) {
		// iParams[0] is the sample rate, passed by init_instance in
		// realtime_controller.lua.
		return new CLupo(JBox_GetNumber(iParams[0]));
	}
	if (std::strcmp(iOperation, "Buffer") == 0 && iCount >= 2) {
		// iParams are the frames and the request's serial, passed by
		// make_buffer in realtime_controller.lua.
		return MakeLoopBuffer(static_cast<TJBox_UInt32>(JBox_GetNumber(iParams[0])),
			static_cast<TJBox_UInt32>(JBox_GetNumber(iParams[1])));
	}
	return nullptr;
}

void JBox_Export_RenderRealtime(void* iPrivateState, const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	if (iPrivateState == nullptr) {
		return;
	}
	static_cast<CLupo*>(iPrivateState)->RenderBatch(iPropertyDiffs, iDiffCount);
}

void JBox_Export_Draw(const TJBox_DisplayArgs* /*iArgs*/) {}

void JBox_Export_Gesture(TJBox_GestureArgs* /*iArgs*/) {}

void JBox_Export_DisplaySetup(const TJBox_DisplayArgs* /*iArgs*/) {}

void JBox_Export_Notify(TJBox_NotifyArgs* /*iArgs*/) {}
