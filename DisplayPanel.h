#pragma once

#include "Jukebox.h"

#include "Lanes.h"
#include "LoopClock.h"
#include "Playhead.h"

// Vocabulary follows GLOSSARY.md: display, loop, step.
//
// Draws the display of the front panel from the strings the realtime code
// writes (motherboard_def.lua, docs/adr/0004): a line about the selected
// loop, and its three lanes, each with its number, bar lines, the overview of
// its waveform, what it keeps in green and the step's layer in red on top,
// and its reverse, mute and solo buttons.
void DrawDisplay(const TJBox_DisplayArgs& iArgs);

// A marker being dragged: which, the markers when it was clicked, where it
// was then and where it would be dropped now.
struct SMarkerDrag {
	bool fActive = false;
	int fLoop = 0;
	int fLane = 0;
	bool fEnd = false;
	Lanes::SMarkers fMarkers;
	int fFrom = 0;
	int fTo = 0;
};

// The lanes' playheads, and the marker being dragged: a native object of the
// display.
struct SPlayheads {
	CPlayhead fLanes[Lanes::kCount];
	// That of the loop itself, in the rows of the moonwalks.
	CPlayhead fLoop;
	// The parts they went round when they were drawn last.
	LoopClock::SPart fParts[Lanes::kCount];
	SMarkerDrag fDrag;
};

// Draws the playheads, in a display of their own on top, so that moving them
// does not draw the waveform again, and tells whether any moves.
void DrawPlayhead(const TJBox_DisplayArgs& iArgs);
bool IsPlayheadMoving(const TJBox_DisplayArgs& iArgs);

// Drags the lanes' start and end markers (docs/adr/0010).
void DragMarkers(TJBox_GestureArgs& ioArgs);

// The displays' display_id in hdgui_2D.lua.
const TJBox_DisplayID kDisplayID_Display = 1;
const TJBox_DisplayID kDisplayID_Playhead = 2;
