#include <cstring>
#include "DisplayPanel.h"
#include "Jukebox.h"
#include "LoopBuffer.h"
#include "Lupo.h"
#include "Playhead.h"

void* JBox_Export_CreateNativeObject(const char iOperation[], const TJBox_Value iParams[], TJBox_UInt32 iCount) {
	if (std::strcmp(iOperation, "Instance") == 0 && iCount >= 1) {
		// iParams[0] is the sample rate, passed by init_instance in
		// realtime_controller.lua.
		return new CLupo(JBox_GetNumber(iParams[0]));
	}
	if (std::strcmp(iOperation, "Playhead") == 0) {
		return new SPlayheads();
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

// The display and its playhead are drawn here; the playhead's, on top, takes
// the drags.
void JBox_Export_Draw(const TJBox_DisplayArgs* iArgs) {
	if (iArgs->fDisplayInfo.fID == kDisplayID_Display) {
		DrawDisplay(*iArgs);
	}
	else if (iArgs->fDisplayInfo.fID == kDisplayID_Playhead) {
		DrawPlayhead(*iArgs);
	}
}

void JBox_Export_Gesture(TJBox_GestureArgs* iArgs) {
	if (iArgs->fDisplayInfo.fID == kDisplayID_Playhead) {
		DragMarkers(*iArgs);
	}
}

// The playhead is drawn again every 20 ms while the device runs.
void JBox_Export_DisplaySetup(const TJBox_DisplayArgs* iArgs) {
	if (iArgs->fDisplayInfo.fID == kDisplayID_Playhead) {
		JBox_SetNotifyRequest(kJBox_NotifyPeriodical, kJBox_Periodical20MS);
	}
}

void JBox_Export_Notify(TJBox_NotifyArgs* iArgs) {
	if (iArgs->fDisplayArgs.fDisplayInfo.fID == kDisplayID_Playhead && iArgs->fCall == kJBox_OnPeriodical) {
		iArgs->fDrawFlag = IsPlayheadMoving(iArgs->fDisplayArgs);
	}
}
