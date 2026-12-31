#pragma once

#include "Jukebox.h"

// Property tags of the custom properties, as set in motherboard_def.lua.
const TJBox_Tag kThruTag = 1;
const TJBox_Tag kInputLevelTag = 2;
const TJBox_Tag kLoopLevelTag = 3;
const TJBox_Tag kRunHeldTag = 4;
const TJBox_Tag kRecHeldTag = 5;
const TJBox_Tag kUndoHeldTag = 6;
// What the markers snap to (Lanes::GridUnits).
const TJBox_Tag kGridTag = 10;
// Loop button n is held: kLoopHeldTag + n - 1.
const TJBox_Tag kLoopHeldTag = 11;
const TJBox_Tag kRunLightFrameTag = 21;
const TJBox_Tag kRecLightFrameTag = 22;
const TJBox_Tag kUndoLightFrameTag = 23;
const TJBox_Tag kLoopLightFrameTag = 24;
// Film strip frames of the input and output meters: lit lights, 0 to 12.
const TJBox_Tag kInMeterFrameTag = 25;
const TJBox_Tag kOutMeterFrameTag = 26;
// Where the playheads of lanes 1 to 3 are, tags 27 to 29: 0 hidden, 1 to 4096
// across the part that plays.
const TJBox_Tag kDisplayPositionTag = 27;
// Where the selected loop itself is, in the same way.
const TJBox_Tag kDisplayLoopPositionTag = 30;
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
// Requests for markers of lane 1 to 3 (Lanes::Request).
const TJBox_Tag kLaneMarkersTag = 83;
// MOONWALK of lane 1 to 3, held.
const TJBox_Tag kLaneMoonwalkTag = 86;
// CLEAR of lane 1 to 3, held.
const TJBox_Tag kLaneClearTag = 89;
// Whether to record, set by automation and the Combinator.
const TJBox_Tag kRecordTag = 92;
// Clicks on the moonwalks of lane 1 to 3 (Lanes::Request, for the unit
// clicked).
const TJBox_Tag kLaneStretchTag = 93;
// Memory slot n (a native object) and its request: kBufferTag + n - 1 and
// kBufferRequestTag + n - 1.
const TJBox_Tag kBufferTag = 101;
const TJBox_Tag kBufferRequestTag = 141;
const int kBufferSlots = 32;
