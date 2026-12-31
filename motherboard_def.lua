format_version = "4.0"

-- Vocabulary follows GLOSSARY.md.
--
-- Property tags, as used by Tags.h:
--   THRU:                                  1
--   input level:                           2
--   loop level:                            3
--   RUN, held:                             4
--   REC, held:                             5
--   UNDO, held:                            6
--   GRID:                                  10
--   loop buttons 1 to 8, held:             11 to 18
--   film strip frame of the RUN button:    21
--   film strip frame of the REC button:    22
--   film strip frame of the UNDO button:   23
--   film strip frame of the loop buttons:  24
--   film strip frames of the meters:      25 (input), 26 (output)
--   where the lanes' playheads are:        27 to 29
--   where the loop itself is:              30
--   lane buttons, held:                    71 to 82 (three lanes each: select,
--                                          reverse, mute, solo)
--   requests for markers of lanes 1 to 3:   83 to 85
--   MOONWALK of lanes 1 to 3, held:            86 to 88
--   CLEAR of lanes 1 to 3, held:           89 to 91
--   REC for automation, on or off:         92
--   clicks on moonwalks of lanes 1 to 3:    93 to 95
--   memory slots 1 to 32:                  101 to 132
--   requests for memory slots 1 to 32:     141 to 172

-- A level knob: 0 to 1, where 0.7 is 0 dB, on an x^3 curve, as on Reason's
-- own devices.
local function level(tag, name)
	return jbox.number{
		property_tag = tag,
		default = 0.7,
		ui_name = jbox.ui_text(name),
		ui_type = jbox.ui_nonlinear{
			data_to_gui = function(data_value)
				if data_value <= 0 then
					return -1000
				end
				return 20 * math.log10(math.pow(data_value / 0.7, 3))
			end,
			gui_to_data = function(gui_value)
				return math.pow(math.pow(10, gui_value / 20), 1 / 3) * 0.7
			end,
			units = { { min_value = 0, unit = { template = jbox.ui_text("text_db_template"), base = 1 }, decimals = 1 } },
		},
	}
end

-- A button held down: true while held. The realtime code takes each press
-- for one click and decides itself what it does, since Launchnik switches
-- the same things through its messages. Not saved, so that a song never opens
-- with a button held; automation and the Combinator record and play presses
-- (see midi_cc_chart).
local function held(tag, name)
	return jbox.boolean{
		property_tag = tag,
		default = false,
		persistence = "none",
		ui_name = jbox.ui_text(name),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off_value"), jbox.ui_text("text_on_value") },
	}
end

local document_properties = {
	thru = jbox.boolean{
		property_tag = 1,
		default = true,
		ui_name = jbox.ui_text("text_thru"),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off_value"), jbox.ui_text("text_on_value") },
	},
	input_level = level(2, "text_input_level"),
	loop_level = level(3, "text_loop_level"),
	-- What the lanes' markers snap to, in notes (docs/adr/0010).
	grid = jbox.number{
		property_tag = 10,
		default = 2,
		steps = 6,
		ui_name = jbox.ui_text("text_grid"),
		ui_type = jbox.ui_selector{
			jbox.ui_text("text_grid_bar"),
			jbox.ui_text("text_grid_half"),
			jbox.ui_text("text_grid_quarter"),
			jbox.ui_text("text_grid_eighth"),
			jbox.ui_text("text_grid_sixteenth"),
			jbox.ui_text("text_grid_32nd"),
		},
	},
	run_held = held(4, "text_run"),
	rec_held = held(5, "text_rec"),
	undo_held = held(6, "text_undo"),
	-- REC for automation and the Combinator: on or off rather than a press,
	-- since a Combinator switch stays where it is, and a press while recording
	-- waits before it ends. The realtime code acts when it changes; REC on the
	-- panel and Launchnik do not move it. Not saved, so that a song does not
	-- open with REC on.
	record = jbox.boolean{
		property_tag = 92,
		default = false,
		persistence = "none",
		ui_name = jbox.ui_text("text_record"),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off_value"), jbox.ui_text("text_on_value") },
	},
}
for loop = 1, 8 do
	document_properties["loop_" .. loop .. "_held"] = held(10 + loop, "text_loop_" .. loop)
end
-- The buttons of the selected loop's three lanes (docs/adr/0009).
for index, button in ipairs({ "select", "reverse", "mute", "solo" }) do
	for lane = 1, 3 do
		local name = "lane_" .. lane .. "_" .. button
		document_properties[name .. "_held"] = held(70 + (index - 1) * 3 + lane, "text_" .. name)
	end
end

-- MOONWALK: a lane is reversed while it is held, in a moonwalk that repeats (docs/adr/0011).
for lane = 1, 3 do
	document_properties["lane_" .. lane .. "_moonwalk_held"] = held(85 + lane, "text_lane_" .. lane .. "_moonwalk")
end
-- CLEAR empties a lane.
for lane = 1, 3 do
	document_properties["lane_" .. lane .. "_clear_held"] = held(88 + lane, "text_lane_" .. lane .. "_clear")
end

-- Markers dragged on the display, as a number the realtime code reads (see
-- Lanes::Request). Not saved, like the lanes themselves.
for lane = 1, 3 do
	document_properties["lane_" .. lane .. "_markers"] = jbox.number{
		property_tag = 82 + lane,
		default = 0,
		steps = 131073,
		persistence = "none",
		ui_name = jbox.ui_text("text_lane_" .. lane .. "_markers"),
		ui_type = jbox.ui_linear{ min = 0, max = 131072, units = { { decimals = 0 } } },
	}
end

-- Clicks on the moonwalks on the display, which add stretches or switch them off
-- or on, as a number like those of the markers (docs/adr/0011).
for lane = 1, 3 do
	document_properties["lane_" .. lane .. "_stretch"] = jbox.number{
		property_tag = 92 + lane,
		default = 0,
		steps = 131073,
		persistence = "none",
		ui_name = jbox.ui_text("text_lane_" .. lane .. "_stretch"),
		ui_type = jbox.ui_linear{ min = 0, max = 131072, units = { { decimals = 0 } } },
	}
end

-- Film strip frames, which the realtime code writes.
local function frame(tag, name, frames)
	return jbox.number{
		property_tag = tag,
		default = 0,
		steps = frames,
		ui_name = jbox.ui_text(name),
		ui_type = jbox.ui_linear{ min = 0, max = frames - 1, units = { { decimals = 0 } } },
	}
end

-- Memory for loops: 32 slots, each a native object the realtime
-- controller makes when the realtime code writes the slot's request
-- (docs/adr/0002 and realtime_controller.lua). Eight loops of
-- three lanes, the three a duplicate replaced, the step's layer, one being
-- merged into its lane, and one asked for ahead of a recording fit.
local rtc_properties = {
	instance = jbox.native_object{},
	-- Where the display draws the playhead; only the display touches it,
	-- which a native object bound to a custom display must say (see
	-- Playhead.h).
	playhead = jbox.native_object{
		default = { "Playhead", {} },
		access = "panel-only",
	},
}
local rt_properties = {
	-- 0 not running, 1 running, 2 inactive (while the device is off or
	-- bypassed).
	run_light_frame = frame(21, "text_run_light_frame", 3),
	-- 0 not recording, 1 recording, 2 inactive.
	rec_light_frame = frame(22, "text_rec_light_frame", 3),
	-- 0 a step to undo, 2 inactive (no step to undo).
	undo_light_frame = frame(23, "text_undo_light_frame", 3),
	-- 0 when no loop is selected, else 1 to 8 for the selected one.
	loop_light_frame = frame(24, "text_loop_light_frame", 9),
	-- Lights lit on the input meter (what is recorded) and the output meter.
	in_meter_frame = frame(25, "text_in_meter_frame", 13),
	out_meter_frame = frame(26, "text_out_meter_frame", 13),
	-- Where the playheads of the selected loop's lanes are: 0 while the
	-- device is not running or the lane is empty, otherwise 1 at the start of
	-- the part that plays to 4096 at its end, forwards or not.
	display_position_1 = frame(27, "text_display_position", 4097),
	display_position_2 = frame(28, "text_display_position", 4097),
	display_position_3 = frame(29, "text_display_position", 4097),
	-- Where the loop itself is, in the same way: the moonwalks follow it.
	display_loop_position = frame(30, "text_display_position", 4097),
	-- What the display shows of the selected loop (docs/adr/0004): its
	-- number, bars, state and whether its step can be undone, as
	-- "loop;bars;state;undo;wait" (state: N no loop selected, E empty, P playing,
	-- S stopped, A armed or waiting to record, T recording a take,
	-- O recording an overdub; undo: U or -; wait: how many bars until REC starts
	-- or ends recording, 0 when it does not wait).
	display_info = jbox.string{ max_size = 32 },
	-- Overviews of what the loop's lanes keep, one after the other, and of
	-- the step's layer, while that is on this loop: 400 characters each, '0'
	-- silent to 'o' loudest, or none.
	display_kept = jbox.string{ max_size = 1200 },
	display_step = jbox.string{ max_size = 400 },
	-- How long the loop lasts at the current tempo, in microseconds as
	-- digits, so that the playhead moves on between reports.
	display_duration = jbox.string{ max_size = 24 },
	-- The selected loop's lanes, for both displays: ten characters each. The
	-- first two are '0' plus the sum of what is true. The first: 1 reverse is on, 2 muted, 4
	-- soloed, 8 heard, 16 has a moonwalk (1 then follows it), 32 is
	-- listening for it. The second: 1 empty, 2 being recorded into, 4 holds
	-- the step, 8 the next recording goes into it, 16 plays backwards.
	-- Then, in 32nd notes as two characters each (64s and ones, each '0' plus
	-- the number), where its start and end
	-- markers are, and the start and end of the part that plays, which
	-- follows the markers once a recording into the lane has ended.
	-- After the lanes come the length of the loop and what the markers snap
	-- to, in the same way, and GRID as one character.
	display_lanes = jbox.string{ max_size = 35 },
	-- Where the lanes' moonwalks turn them round: for each lane the number of
	-- turns, '0' plus up to 64, and their places in 32nd notes, two characters
	-- each as above; or nothing for an empty loop.
	-- The first character of the turn a stretch starts with has 32 added while
	-- the stretch is off.
	display_moonwalk = jbox.string{ max_size = 387 },
}
for slot = 1, 32 do
	rtc_properties["buffer_" .. slot] = jbox.native_object{ property_tag = 100 + slot }
	-- Serial times 4096 plus 4096-frame blocks: as many steps as a number
	-- may have.
	rt_properties["buffer_" .. slot .. "_request"] = frame(140 + slot, "text_buffer_request", 4194304)
end

custom_properties = jbox.property_set{
	document_owner = {
		properties = document_properties,
	},
	rtc_owner = {
		properties = rtc_properties,
	},
	rt_owner = {
		properties = rt_properties,
	},
}

-- A property in this chart can be automated and is a target in the Combinator.
-- As in Launchnik, the numbers from 256 up are ones no keyboard sends, so that
-- none presses a button by accident. RUN is left out, as the SDK requires, and
-- REC is on or off instead of a press.
-- Songs and Combinator patches may depend on these numbers: add new ones at the
-- end.
local midi_cc_chart = {
	[12] = "/custom_properties/input_level",
	[13] = "/custom_properties/loop_level",
	[256] = "/custom_properties/thru",
	[257] = "/custom_properties/grid",
	[258] = "/custom_properties/record",
	[259] = "/custom_properties/undo_held",
}
for loop = 1, 8 do
	midi_cc_chart[259 + loop] = "/custom_properties/loop_" .. loop .. "_held"
end
for index, button in ipairs({ "select", "reverse", "mute", "solo", "moonwalk", "clear" }) do
	for lane = 1, 3 do
		midi_cc_chart[267 + (index - 1) * 3 + lane] = "/custom_properties/lane_" .. lane .. "_" .. button .. "_held"
	end
end

midi_implementation_chart = {
	midi_cc_chart = midi_cc_chart,
}

remote_implementation_chart = {
	["/custom_properties/thru"] = {
		internal_name = "Thru",
		short_ui_name = jbox.ui_text("text_thru"),
		shortest_ui_name = jbox.ui_text("text_thru"),
	},
	["/custom_properties/input_level"] = {
		internal_name = "Input Level",
		short_ui_name = jbox.ui_text("text_input_level_short"),
		shortest_ui_name = jbox.ui_text("text_input_level_shortest"),
	},
	["/custom_properties/grid"] = {
		internal_name = "Grid",
		short_ui_name = jbox.ui_text("text_grid"),
		shortest_ui_name = jbox.ui_text("text_grid"),
	},
	["/custom_properties/loop_level"] = {
		internal_name = "Loop Level",
		short_ui_name = jbox.ui_text("text_loop_level_short"),
		shortest_ui_name = jbox.ui_text("text_loop_level_shortest"),
	},
}

audio_inputs = {
	left = jbox.audio_input{ ui_name = jbox.ui_text("text_audio_in_left") },
	right = jbox.audio_input{ ui_name = jbox.ui_text("text_audio_in_right") },
}

audio_outputs = {
	left = jbox.audio_output{ ui_name = jbox.ui_text("text_audio_out_left") },
	right = jbox.audio_output{ ui_name = jbox.ui_text("text_audio_out_right") },
}

-- Launchnik's control output (the control input) and its output A in
-- Rec'n'Run mode (the loop input, captioned PATTERN SELECT); see
-- docs/adr/0007.
cv_inputs = {
	control = jbox.cv_input{ ui_name = jbox.ui_text("text_control_in") },
	loop = jbox.cv_input{ ui_name = jbox.ui_text("text_loop_in") },
}

-- Mono in gives mono out, stereo in stereo out (docs/adr/0001).
jbox.add_stereo_audio_routing_pair{ left = "/audio_inputs/left", right = "/audio_inputs/right" }
jbox.add_stereo_audio_routing_pair{ left = "/audio_outputs/left", right = "/audio_outputs/right" }
jbox.add_stereo_effect_routing_hint{
	type = "true_stereo",
	left_input = "/audio_inputs/left",
	right_input = "/audio_inputs/right",
	left_output = "/audio_outputs/left",
	right_output = "/audio_outputs/right",
}
jbox.add_stereo_audio_routing_target{
	signal_type = "normal",
	left = "/audio_inputs/left",
	right = "/audio_inputs/right",
	auto_route_enable = true,
}
jbox.add_stereo_audio_routing_target{
	signal_type = "normal",
	left = "/audio_outputs/left",
	right = "/audio_outputs/right",
	auto_route_enable = true,
}
jbox.set_effect_auto_bypass_routing{
	{ "/audio_inputs/left", "/audio_outputs/left" },
	{ "/audio_inputs/right", "/audio_outputs/right" },
}
