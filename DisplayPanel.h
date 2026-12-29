#pragma once

#include "Jukebox.h"

// Vocabulary follows GLOSSARY.md: display, loop, step.
//
// Draws the display of the front panel from the strings the realtime code
// writes (motherboard_def.lua, docs/adr/0004): a line about the selected
// loop, and its three lanes, each with its number, bar lines, the overview of
// its waveform, what it keeps in green and the step's layer in red on top,
// and its reverse, mute and solo buttons.
void DrawDisplay(const TJBox_DisplayArgs& iArgs);

// Draws the playhead, in a display of its own on top, so that moving it
// does not draw the waveform again, and tells whether it moves.
void DrawPlayhead(const TJBox_DisplayArgs& iArgs);
bool IsPlayheadMoving(const TJBox_DisplayArgs& iArgs);

// The displays' display_id in hdgui_2D.lua.
const TJBox_DisplayID kDisplayID_Display = 1;
const TJBox_DisplayID kDisplayID_Playhead = 2;
