format_version = "2.0"

-- Positions are in the panel's own pixels (3770 wide, 345 per rack unit),
-- the same as the stand-in panel images that tools/make-panels.ps1 draws.
-- The buttons are copies of Rec'n'Run's, at the same places.

-- REC, RUN and UNDO are film strips with an inactive frame, 218 pixels
-- apart, each with a transparent click area on top.
local BUTTON_TOP = 25
local BUTTON_PITCH = 218
local REC_LEFT = 1297
local RUN_LEFT = REC_LEFT + BUTTON_PITCH
local UNDO_LEFT = RUN_LEFT + BUTTON_PITCH

-- The loop buttons are one film strip, frame 0 with none lit and frames 1
-- to 8 with that one lit, 100 pixels apart.
local LOOP_LEFT = 2243
local LOOP_TOP = 29
local LOOP_PITCH = 100

-- The display sits below the top row, as on Rec'n'Run. For now it only shows
-- its empty screen.
local DISPLAY_OFFSET = { 480, 424 }

local function click(left, top)
	return { offset = { left + 10, top + 10 }, { path = "Click_Button_2frames", frames = 2 } }
end

front = {
	Bg = { { path = "Panel_Front_6U" } },
	Bypass = { offset = { 60, 60 }, { path = "Fader_Bypass_3frames", frames = 3 } },
	DeviceName = { offset = { 160, 75 }, { path = "Tape_Horizontal_1frames" } },
	RecLight = { offset = { REC_LEFT, BUTTON_TOP }, { path = "Button_Rec_3frames", frames = 3 } },
	RecClick = click(REC_LEFT, BUTTON_TOP),
	RunLight = { offset = { RUN_LEFT, BUTTON_TOP }, { path = "Button_Run_3frames", frames = 3 } },
	RunClick = click(RUN_LEFT, BUTTON_TOP),
	UndoLight = { offset = { UNDO_LEFT, BUTTON_TOP }, { path = "Button_Undo_3frames", frames = 3 } },
	UndoClick = click(UNDO_LEFT, BUTTON_TOP),
	LoopLights = { offset = { LOOP_LEFT, LOOP_TOP }, { path = "Button_Loop_9frames", frames = 9 } },
	Display = { offset = DISPLAY_OFFSET, { path = "Big_Display_1frame" } },
	InputLevel = { offset = { 80, 560 }, { path = "Knob_63frames", frames = 63 } },
	LoopLevel = { offset = { 80, 1220 }, { path = "Knob_63frames", frames = 63 } },
	-- Right of the display, level with the knobs on the left; stand-ins until
	-- the real panel is drawn.
	Grid = { offset = { 3370, 1220 }, { path = "Knob_63frames", frames = 63 } },
	Thru = { offset = { 3470, 570 }, { path = "Button_Thru_2frames", frames = 2 } },
	DisplayArea = { offset = DISPLAY_OFFSET, { size = { 2810, 1495 } } },
	-- The playhead is drawn into a display of its own on top, so that
	-- moving it does not draw the waveform again.
	PlayheadArea = { offset = DISPLAY_OFFSET, { size = { 2810, 1495 } } },
	InMeter = { offset = { 422, 568 }, { path = "Meter_13frames", frames = 13 } },
	OutMeter = { offset = { 422, 1228 }, { path = "Meter_13frames", frames = 13 } },
}
for loop = 1, 8 do
	front["LoopClick" .. loop] = {
		offset = { LOOP_LEFT + 10 + (loop - 1) * LOOP_PITCH, LOOP_TOP + 10 },
		{ path = "Click_Loop_2frames", frames = 2 },
	}
end
-- Click areas over the lanes' buttons, which DisplayPanel.cpp draws: the
-- lane's number on its left, reverse, moonwalk, mute, solo and clear on its right.
for lane = 1, 3 do
	local top = DISPLAY_OFFSET[2] + 166 + (lane - 1) * 434
	front["Lane" .. lane .. "Select"] = { offset = { DISPLAY_OFFSET[1] + 61, top }, { path = "Click_Lane_2frames", frames = 2 } }
	-- Reverse and moonwalk share the first row, mute and solo the second.
	local left = DISPLAY_OFFSET[1] + 2250
	front["Lane" .. lane .. "Reverse"] = { offset = { left, top }, { path = "Click_Lane_Reverse_2frames", frames = 2 } }
	front["Lane" .. lane .. "Moonwalk"] = { offset = { left + 160, top }, { path = "Click_Lane_Moonwalk_2frames", frames = 2 } }
	front["Lane" .. lane .. "Mute"] = { offset = { left, top + 145 }, { path = "Click_Lane_Half_2frames", frames = 2 } }
	front["Lane" .. lane .. "Solo"] = { offset = { left + 255, top + 145 }, { path = "Click_Lane_Half_2frames", frames = 2 } }
	front["Lane" .. lane .. "Clear"] = { offset = { left, top + 290 }, { path = "Click_Lane_Button_2frames", frames = 2 } }
end

folded_front = {
	Bg = { { path = "Panel_Front_Folded" } },
	Bypass = { offset = { 35, 15 }, { path = "Fader_Bypass_Folded_3frames", frames = 3 } },
	DeviceName = { offset = { 1685, 42 }, { path = "Tape_Horizontal_1frames" } },
}

-- Audio in and out on the left, Launchnik's two cables on the right, as in
-- the mock-up; the routing icons between the audio sections.
back = {
	Bg = { { path = "Panel_Back_6U" } },
	DeviceName = { offset = { 1685, 1975 }, { path = "Tape_Horizontal_1frames" } },
	AudioInLeft = { offset = { 700, 880 }, { path = "SharedAudioJack", frames = 3 } },
	AudioInRight = { offset = { 950, 880 }, { path = "SharedAudioJack", frames = 3 } },
	AudioOutLeft = { offset = { 1450, 880 }, { path = "SharedAudioJack", frames = 3 } },
	AudioOutRight = { offset = { 1700, 880 }, { path = "SharedAudioJack", frames = 3 } },
	ControlIn = { offset = { 2562, 890 }, { path = "SharedCVJack", frames = 3 } },
	LoopIn = { offset = { 3212, 890 }, { path = "SharedCVJack", frames = 3 } },
	RoutingMono = { offset = { 1150, 1220 }, { path = "Routing_Icon_White_01" } },
	RoutingStereo = { offset = { 1235, 1220 }, { path = "Routing_Icon_White_03" } },
}

folded_back = {
	Bg = { { path = "Panel_Back_Folded" } },
	DeviceName = { offset = { 2200, 42 }, { path = "Tape_Horizontal_1frames" } },
	CableOrigin = { offset = { 1100, 75 } },
}
