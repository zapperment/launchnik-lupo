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
--   SIZE (of the slice that plays):        7
--   START (of the slice that plays):       8
--   loop buttons 1 to 8, held:             11 to 18
--   film strip frame of the RUN button:    21
--   film strip frame of the REC button:    22
--   film strip frame of the UNDO button:   23
--   film strip frame of the loop buttons:  24
--   film strip frames of the meters:      25 (input), 26 (output)
--   where the display's playhead is:       27
--   memory slots 1 to 12:                  31 to 42
--   requests for memory slots 1 to 12:     51 to 62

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
-- the same things through its messages. Not saved and not automatable.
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
	run_held = held(4, "text_run"),
	rec_held = held(5, "text_rec"),
	undo_held = held(6, "text_undo"),
	-- The slice of the loop that plays (docs/adr/0008): SIZE cuts the loop
	-- into 1, 2, 4, 8 or 16 slices, START says where, in sixteenths of the
	-- loop; the slice is the one that holds that sixteenth.
	slice_size = jbox.number{
		property_tag = 7,
		default = 0,
		steps = 5,
		ui_name = jbox.ui_text("text_slice_size"),
		ui_type = jbox.ui_selector{
			jbox.ui_text("text_slice_whole"),
			jbox.ui_text("text_slice_half"),
			jbox.ui_text("text_slice_quarter"),
			jbox.ui_text("text_slice_eighth"),
			jbox.ui_text("text_slice_sixteenth"),
		},
	},
	slice_start = jbox.number{
		property_tag = 8,
		default = 0,
		steps = 16,
		ui_name = jbox.ui_text("text_slice_start"),
		ui_type = jbox.ui_linear{ min = 1, max = 16, units = { { template = jbox.ui_text("text_slice_start_template"), decimals = 0 } } },
	},
}
for loop = 1, 8 do
	document_properties["loop_" .. loop .. "_held"] = held(10 + loop, "text_loop_" .. loop)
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

-- Memory for loops: twelve slots, each a native object the realtime
-- controller makes when the realtime code writes the slot's request
-- (docs/adr/0002 and realtime_controller.lua). Eight loops, the step's
-- layer, one being merged into its loop, and one asked for ahead of a
-- recording fit with room to spare.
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
	-- Where the display's playhead is: 0 while the device is not running or
	-- the selected loop is empty, otherwise 1 at the loop's start to 4096 at
	-- its end.
	display_position = frame(27, "text_display_position", 4097),
	-- What the display shows of the selected loop (docs/adr/0004): its
	-- number, bars, state and whether its step can be undone, as
	-- "loop;bars;state;undo" (state: N no loop selected, E empty, P playing,
	-- S stopped, A armed or waiting for the next bar, T recording a take,
	-- O recording an overdub; undo: U or -).
	display_info = jbox.string{ max_size = 32 },
	-- Overviews of what the loop keeps and of the step's layer, while that
	-- is on this loop: 400 characters, '0' silent to 'o' loudest, or none.
	display_kept = jbox.string{ max_size = 400 },
	display_step = jbox.string{ max_size = 400 },
	-- How long the loop lasts at the current tempo, in microseconds as
	-- digits, so that the playhead moves on between reports.
	display_duration = jbox.string{ max_size = 24 },
	-- The slice that plays, as "divisions;slice" ("1;0" for the whole
	-- loop), for both displays.
	display_slice = jbox.string{ max_size = 8 },
}
for slot = 1, 12 do
	rtc_properties["buffer_" .. slot] = jbox.native_object{ property_tag = 30 + slot }
	-- Serial times 4096 plus 4096-frame blocks: as many steps as a number
	-- may have.
	rt_properties["buffer_" .. slot .. "_request"] = frame(50 + slot, "text_buffer_request", 4194304)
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

midi_implementation_chart = {
	midi_cc_chart = {
		[12] = "/custom_properties/input_level",
		[13] = "/custom_properties/loop_level",
	},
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
	["/custom_properties/loop_level"] = {
		internal_name = "Loop Level",
		short_ui_name = jbox.ui_text("text_loop_level_short"),
		shortest_ui_name = jbox.ui_text("text_loop_level_shortest"),
	},
	["/custom_properties/slice_size"] = {
		internal_name = "Slice Size",
		short_ui_name = jbox.ui_text("text_slice_size"),
		shortest_ui_name = jbox.ui_text("text_slice_size"),
	},
	["/custom_properties/slice_start"] = {
		internal_name = "Slice Start",
		short_ui_name = jbox.ui_text("text_slice_start"),
		shortest_ui_name = jbox.ui_text("text_slice_start_shortest"),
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
