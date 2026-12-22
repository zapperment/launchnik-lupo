format_version = "2.0"

-- Lights first, the click areas afterwards: later widgets are on top.
local front_widgets = {
	jbox.sequence_fader{
		graphics = { node = "Bypass" },
		handle_size = 0,
		value = "/custom_properties/builtin_onoffbypass",
	},
	jbox.device_name{ graphics = { node = "DeviceName" } },
	jbox.sequence_meter{ graphics = { node = "RecLight" }, value = "/custom_properties/rec_light_frame" },
	jbox.momentary_button{ graphics = { node = "RecClick" }, value = "/custom_properties/rec_held" },
	jbox.sequence_meter{ graphics = { node = "RunLight" }, value = "/custom_properties/run_light_frame" },
	jbox.momentary_button{ graphics = { node = "RunClick" }, value = "/custom_properties/run_held" },
	jbox.sequence_meter{ graphics = { node = "UndoLight" }, value = "/custom_properties/undo_light_frame" },
	jbox.momentary_button{ graphics = { node = "UndoClick" }, value = "/custom_properties/undo_held" },
	jbox.sequence_meter{ graphics = { node = "LoopLights" }, value = "/custom_properties/loop_light_frame" },
	jbox.static_decoration{ graphics = { node = "Display" } },
	jbox.analog_knob{ graphics = { node = "InputLevel" }, value = "/custom_properties/input_level" },
	jbox.analog_knob{ graphics = { node = "LoopLevel" }, value = "/custom_properties/loop_level" },
	jbox.toggle_button{ graphics = { node = "Thru" }, value = "/custom_properties/thru" },
	jbox.analog_knob{ graphics = { node = "SliceSize" }, value = "/custom_properties/slice_size" },
	jbox.analog_knob{ graphics = { node = "SliceStart" }, value = "/custom_properties/slice_start" },
	jbox.sequence_meter{ graphics = { node = "InMeter" }, value = "/custom_properties/in_meter_frame" },
	jbox.sequence_meter{ graphics = { node = "OutMeter" }, value = "/custom_properties/out_meter_frame" },
	-- The display and its playhead, drawn by DisplayPanel.cpp, which finds
	-- the values by their place in these lists. One unit of their
	-- coordinates is five pixels of the panel.
	jbox.custom_display{
		graphics = { node = "DisplayArea" },
		background = "transparent",
		display_width_pixels = 562,
		display_height_pixels = 299,
		display_id = 1,
		values = { "/custom_properties/display_info", "/custom_properties/display_kept", "/custom_properties/display_step", "/custom_properties/display_slice" },
		show_remote_box = false,
		show_automation_rect = false,
	},
	jbox.custom_display{
		graphics = { node = "PlayheadArea" },
		background = "transparent",
		display_width_pixels = 562,
		display_height_pixels = 299,
		display_id = 2,
		values = { "/custom_properties/display_position", "/custom_properties/display_duration", "/custom_properties/playhead", "/custom_properties/display_slice" },
		show_remote_box = false,
		show_automation_rect = false,
	},
}
for loop = 1, 8 do
	table.insert(front_widgets, jbox.momentary_button{
		graphics = { node = "LoopClick" .. loop },
		value = "/custom_properties/loop_" .. loop .. "_held",
	})
end

front = jbox.panel{
	graphics = { node = "Bg" },
	widgets = front_widgets,
}

folded_front = jbox.panel{
	graphics = { node = "Bg" },
	widgets = {
		jbox.sequence_fader{
			graphics = { node = "Bypass" },
			handle_size = 0,
			value = "/custom_properties/builtin_onoffbypass",
		},
		jbox.device_name{ graphics = { node = "DeviceName" } },
	},
}

back = jbox.panel{
	graphics = { node = "Bg" },
	widgets = {
		jbox.device_name{ graphics = { node = "DeviceName" } },
		jbox.audio_input_socket{ graphics = { node = "AudioInLeft" }, socket = "/audio_inputs/left" },
		jbox.audio_input_socket{ graphics = { node = "AudioInRight" }, socket = "/audio_inputs/right" },
		jbox.audio_output_socket{ graphics = { node = "AudioOutLeft" }, socket = "/audio_outputs/left" },
		jbox.audio_output_socket{ graphics = { node = "AudioOutRight" }, socket = "/audio_outputs/right" },
		jbox.cv_input_socket{ graphics = { node = "ControlIn" }, socket = "/cv_inputs/control" },
		jbox.cv_input_socket{ graphics = { node = "LoopIn" }, socket = "/cv_inputs/loop" },
		jbox.static_decoration{ graphics = { node = "RoutingMono" } },
		jbox.static_decoration{ graphics = { node = "RoutingStereo" } },
	},
}

folded_back = jbox.panel{
	graphics = { node = "Bg" },
	cable_origin = { node = "CableOrigin" },
	widgets = {
		jbox.device_name{ graphics = { node = "DeviceName" } },
	},
}
