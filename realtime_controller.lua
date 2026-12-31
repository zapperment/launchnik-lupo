format_version = "1.0"

-- Memory for loops (docs/adr/0002): the realtime code asks for it by
-- writing buffer_N_request, as its serial times 4096 plus the 4096-frame
-- blocks it needs, and 0 blocks to give the memory back.
local slot_count = 32
local block_frames = 4096

rtc_bindings = {
	{ source = "/environment/system_sample_rate", dest = "/global_rtc/init_instance" },
}
local buffer_of = {}
for slot = 1, slot_count do
	local request = "/custom_properties/buffer_" .. slot .. "_request"
	table.insert(rtc_bindings, { source = request, dest = "/global_rtc/make_buffer" })
	buffer_of[request] = "/custom_properties/buffer_" .. slot
end

global_rtc = {
	init_instance = function(source_property_path, new_value)
		local sample_rate = jbox.load_property("/environment/system_sample_rate")
		local new_no = jbox.make_native_object_rw("Instance", { sample_rate })
		jbox.store_property("/custom_properties/instance", new_no)
	end,
	make_buffer = function(source_property_path, new_value)
		local serial = math.floor(new_value / block_frames)
		local blocks = new_value - serial * block_frames
		local buffer
		if blocks > 0 then
			buffer = jbox.make_native_object_rw("Buffer", { blocks * block_frames, serial })
		else
			buffer = jbox.make_empty_native_object()
		end
		jbox.store_property(buffer_of[source_property_path], buffer)
	end,
}

local notify = {
	"/transport/playing",
	"/custom_properties/builtin_onoffbypass",
	"/custom_properties/thru",
	"/custom_properties/run_held",
	"/custom_properties/rec_held",
	"/custom_properties/record",
	"/custom_properties/undo_held",
}
for loop = 1, 8 do
	table.insert(notify, "/custom_properties/loop_" .. loop .. "_held")
end
for lane = 1, 3 do
	table.insert(notify, "/custom_properties/lane_" .. lane .. "_markers")
	table.insert(notify, "/custom_properties/lane_" .. lane .. "_stretch")
	table.insert(notify, "/custom_properties/lane_" .. lane .. "_moonwalk_held")
	table.insert(notify, "/custom_properties/lane_" .. lane .. "_clear_held")
	for _, button in ipairs({ "select", "reverse", "mute", "solo" }) do
		table.insert(notify, "/custom_properties/lane_" .. lane .. "_" .. button .. "_held")
	end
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
