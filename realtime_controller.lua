format_version = "1.0"

rtc_bindings = {
	{ source = "/environment/system_sample_rate", dest = "/global_rtc/init_instance" },
}

global_rtc = {
	init_instance = function(source_property_path, new_value)
		local sample_rate = jbox.load_property("/environment/system_sample_rate")
		local new_no = jbox.make_native_object_rw("Instance", { sample_rate })
		jbox.store_property("/custom_properties/instance", new_no)
	end,
}

local notify = {
	"/transport/playing",
	"/custom_properties/builtin_onoffbypass",
	"/custom_properties/thru",
	"/custom_properties/run_held",
	"/custom_properties/rec_held",
	"/custom_properties/undo_held",
}
for loop = 1, 8 do
	table.insert(notify, "/custom_properties/loop_" .. loop .. "_held")
end

rt_input_setup = {
	notify = notify,
}

sample_rate_setup = {
	native = {
		22050,
		44100,
		48000,
		88200,
		96000,
		192000,
	},
}
