#pragma once

#include "Jukebox.h"

// Property tags of the custom properties, as set in motherboard_def.lua.
const TJBox_Tag kThruTag = 1;
const TJBox_Tag kInputLevelTag = 2;
const TJBox_Tag kLoopLevelTag = 3;
const TJBox_Tag kRunHeldTag = 4;
const TJBox_Tag kRecHeldTag = 5;
const TJBox_Tag kUndoHeldTag = 6;
// Loop button n is held: kLoopHeldTag + n - 1.
const TJBox_Tag kLoopHeldTag = 11;
const TJBox_Tag kRunLightFrameTag = 21;
const TJBox_Tag kRecLightFrameTag = 22;
const TJBox_Tag kUndoLightFrameTag = 23;
const TJBox_Tag kLoopLightFrameTag = 24;
// Film strip frames of the input and output meters: lit lights, 0 to 12.
const TJBox_Tag kInMeterFrameTag = 25;
const TJBox_Tag kOutMeterFrameTag = 26;
// Where the display's playhead is: 0 hidden, 1 to 4096 across the loop.
const TJBox_Tag kDisplayPositionTag = 27;
// The buttons of the selected loop's lanes, held: kLaneHeldTag + 3 * button
// + lane, where lane is 0 to 2 and button one of these.
const TJBox_Tag kLaneHeldTag = 71;
enum ELaneButton {
	kLaneSelect,
	kLaneReverse,
	kLaneMute,
	kLaneSolo,
	kLaneButtonCount
};
// Memory slot n (a native object) and its request: kBufferTag + n - 1 and
// kBufferRequestTag + n - 1.
const TJBox_Tag kBufferTag = 101;
const TJBox_Tag kBufferRequestTag = 141;
const int kBufferSlots = 32;
