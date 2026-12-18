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
// Memory slot n (a native object) and its request: kBufferTag + n - 1 and
// kBufferRequestTag + n - 1.
const TJBox_Tag kBufferTag = 31;
const TJBox_Tag kBufferRequestTag = 51;
const int kBufferSlots = 12;
