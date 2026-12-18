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
	jbox.static_decoration{ graphics = { node = "Logo" } },
	jbox.analog_knob{ graphics = { node = "InputLevel" }, value = "/custom_properties/input_level" },
	jbox.analog_knob{ graphics = { node = "LoopLevel" }, value = "/custom_properties/loop_level" },
	jbox.toggle_button{ graphics = { node = "Thru" }, value = "/custom_properties/thru" },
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
