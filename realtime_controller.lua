format_version = "1.0"

rtc_bindings = {
	{ source = "/environment/system_sample_rate", dest = "/global_rtc/init_instance" },
	{ source = "/environment/instance_id", dest = "/global_rtc/init_instance" },
}

global_rtc = {
	init_instance = function(source_property_path, instance_id)
		local sample_rate = jbox.load_property("/environment/system_sample_rate")
		local instance_id = jbox.load_property("/environment/instance_id")

		local new_no = jbox.make_native_object_rw("Instance", {sample_rate, instance_id})
		jbox.store_property("/custom_properties/instance", new_no);
	end,
}

sample_rate_setup = {
	native = {
		22050,
		44100,
		48000,
		88200,
		96000,
		192000
	},
}

-- The realtime code hears about every change of the setup state, of the length
-- of the switch interval, of the fill-in button, of the function, of a track's
-- selection, mute, solo and relaunch presses, whether it is live and CV modes,
-- and of what a launch button holds, whether it comes from a click, automation
-- or a control surface; of every track, clip, scene and CV output name, to
-- tell the panels which are empty; and of everything the keyboard plays.
local OUTPUT_LETTERS = { "a", "b", "c", "d", "e", "f" }
local notify = { "/custom_properties/setup", "/custom_properties/switch_interval", "/custom_properties/fill_in", "/custom_properties/selected_function", "/custom_properties/show", "/custom_properties/record_mode", "/custom_properties/duplicate", "/custom_properties/quantisation" }
for track = 1, 8 do
	table.insert(notify, "/custom_properties/track" .. track .. "_selection")
	table.insert(notify, "/custom_properties/track" .. track .. "_mute")
	table.insert(notify, "/custom_properties/track" .. track .. "_solo")
	table.insert(notify, "/custom_properties/track" .. track .. "_relaunch")
	table.insert(notify, "/custom_properties/track" .. track .. "_live")
	table.insert(notify, "/custom_properties/track" .. track .. "_record")
	table.insert(notify, "/custom_properties/track" .. track .. "_name")
	for _, letter in ipairs(OUTPUT_LETTERS) do
		table.insert(notify, "/custom_properties/track" .. track .. "_cv_mode_" .. letter)
		table.insert(notify, "/custom_properties/track" .. track .. "_output_" .. letter .. "_name")
	end
	for row = 1, 8 do
		local clip = "/custom_properties/track" .. track .. "_clip" .. row
		table.insert(notify, clip .. "_name")
		for _, kind in ipairs({ "", "_fill_in", "_landing", "_intro", "_outro" }) do
			table.insert(notify, clip .. kind .. "_switches")
			for _, letter in ipairs(OUTPUT_LETTERS) do
				table.insert(notify, clip .. kind .. "_" .. letter)
			end
		end
	end
end

for scene = 1, 8 do
	table.insert(notify, "/custom_properties/scene" .. scene .. "_name")
end

table.insert(notify, "/note_states/*")
for _, name in ipairs({
	"keyboard_pitch_bend", "keyboard_mod_wheel", "keyboard_aftertouch",
	"keyboard_sustain", "keyboard_expression", "keyboard_foot_switch",
}) do
	table.insert(notify, "/custom_properties/" .. name)
end
for index = 1, 8 do
	table.insert(notify, "/custom_properties/keyboard_control" .. index)
	table.insert(notify, "/custom_properties/keyboard_switch" .. index)
end

rt_input_setup = {
	notify = notify
}
