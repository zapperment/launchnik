format_version = "1.0"

local COLOUR_NAMES = {
	"White", "Red", "Orange", "Yellow", "Lime", "Green", "Turquoise",
	"Cyan", "Light Blue", "Blue", "Dark Blue", "Purple", "Fuchsia", "Pink",
}

local OUTPUT_LETTERS = { "a", "b", "c", "d", "e", "f" }
local UNIPOLAR_VALUES = { "0", "16.6", "33.3", "50", "66.6", "83.3", "100" }
local BIPOLAR_VALUES = { "-100", "-66.6", "-33.3", "0", "+33.3", "+66.6", "+100" }
local TRANSITIONS = { "Off", "A", "B", "C", "D" }

-- The settings of a CV output: long name, the letters of the short name and
-- the letter of the shortest.
-- The kinds of settings a launch button holds: the clip's, the fill-in's,
-- the landing's, the intro's and the outro's, with the infix of their
-- properties, the word in their long names and the letter in their short ones.
local KINDS = {
	{ "", "", "" },
	{ "_fill_in", " Fill-In", "F" },
	{ "_landing", " Landing", "L" },
	{ "_intro", " Intro", "I" },
	{ "_outro", " Outro", "O" },
}

texts = {
	["text_stop"] = "Stop",
	["text_mute"] = "Mute",
	["text_solo"] = "Solo",
	["text_live"] = "Live",
	["text_off"] = "Off",
	["text_on"] = "On",
	["text_keyboard_pitch_bend"] = "Pitch Bend",
	["text_keyboard_mod_wheel"] = "Mod Wheel",
	["text_keyboard_aftertouch"] = "Channel Aftertouch",
	["text_keyboard_foot_switch"] = "Foot Switch",
	["text_keyboard_foot_switch_short"] = "Foot Sw",
	["text_keyboard_foot_switch_shortest"] = "FtSw",
	["text_unlit"] = "Unlit",
	["text_dim"] = "Dim",
	["text_vibrant"] = "Vibrant",
	["text_flashing"] = "Flashing",

	["text_setup"] = "Setup",
	["text_setup_short"] = "Setup",
	["text_setup_shortest"] = "Set",

	["text_logo"] = "Logo",
	["text_launch_labels"] = "Launch Button Labels",
	["text_back_button"] = "Back Button",
	["text_back_pressed_at"] = "Back Button Pressed At",

	["text_fill_in"] = "Fill-In",
	["text_fill_in_short"] = "Fill-In",
	["text_fill_in_shortest"] = "Fill",
	["text_released"] = "Released",
	["text_pressed"] = "Pressed",
	["text_fill_in_light"] = "Fill-In Light",
	["text_fill_in_light_short"] = "Fill Lgt",
	["text_fill_in_light_shortest"] = "FlLg",
	["text_side_buttons_frame"] = "Side Buttons Frame",
	["text_record_mode"] = "Record Mode",
	["text_record_mode_short"] = "Rec Mode",
	["text_record_mode_shortest"] = "RcMd",
	["text_record_light_frame"] = "Record Light Frame",
	["text_duplicate"] = "Duplicate",
	["text_duplicate_short"] = "Dupl",
	["text_duplicate_shortest"] = "Dupl",
	["text_quantisation"] = "Quantisation",
	["text_quantisation_short"] = "Quantise",
	["text_quantisation_shortest"] = "Qnt",
	["text_record_state"] = "Record State",
	["text_record_state_short"] = "RecState",
	["text_record_state_shortest"] = "RcSt",
	["text_forward_light"] = "Forward Light",
	["text_forward_light_short"] = "Fwd Lgt",
	["text_forward_light_shortest"] = "FwLg",

	["text_selected_function"] = "Function",
	["text_selected_function_short"] = "Function",
	["text_selected_function_shortest"] = "Func",
	["text_function_select_stop"] = "Stop Function Select Button",
	["text_function_select_mute"] = "Mute Function Select Button",
	["text_function_select_solo"] = "Solo Function Select Button",

	["text_switch_interval"] = "Switch Interval",
	["text_switch_interval_short"] = "Interval",
	["text_switch_interval_shortest"] = "Int",
	["text_length1"] = "Immediate",
	["text_length2"] = "1 Beat",
	["text_length3"] = "1/2 Bar",
	["text_length4"] = "1 Bar",
	["text_length5"] = "2 Bars",
	["text_length6"] = "4 Bars",
	["text_length7"] = "8 Bars",
	["text_length8"] = "16 Bars",

	-- Names of the changes made by clicking the panel, as shown in the undo
	-- history. The click handler refers to them by these keys.
	["gesture_selection"] = "Change track selection",
	["gesture_rename"] = "Change name",
	["gesture_scene"] = "Launch scene",
	["gesture_length"] = "Change switch interval",
	["gesture_setup"] = "Change setup mode",
	["gesture_underscore_names"] = "Underscore default names",
	["gesture_clip_present"] = "Switch clip on or off",
	["gesture_clip_pattern"] = "Change clip pattern",
	["gesture_clip_unipolar"] = "Change clip unipolar value",
	["gesture_clip_bipolar"] = "Change clip bipolar value",
	["gesture_clip_transition"] = "Change clip transition",
	["gesture_clip_colour"] = "Change clip colour",
	["gesture_fill_in"] = "Fill in",
	["gesture_fill_in_present"] = "Switch fill-in on or off",
	["gesture_fill_in_pattern"] = "Change fill-in pattern",
	["gesture_fill_in_unipolar"] = "Change fill-in unipolar value",
	["gesture_fill_in_bipolar"] = "Change fill-in bipolar value",
	["gesture_fill_in_transition"] = "Change fill-in transition",
	["gesture_fill_in_colour"] = "Change fill-in colour",
	["gesture_landing_present"] = "Switch landing on or off",
	["gesture_landing_pattern"] = "Change landing pattern",
	["gesture_landing_unipolar"] = "Change landing unipolar value",
	["gesture_landing_bipolar"] = "Change landing bipolar value",
	["gesture_landing_transition"] = "Change landing transition",
	["gesture_landing_colour"] = "Change landing colour",
	["gesture_intro_present"] = "Switch intro on or off",
	["gesture_intro_pattern"] = "Change intro pattern",
	["gesture_intro_unipolar"] = "Change intro unipolar value",
	["gesture_intro_bipolar"] = "Change intro bipolar value",
	["gesture_intro_transition"] = "Change intro transition",
	["gesture_intro_colour"] = "Change intro colour",
	["gesture_outro_present"] = "Switch outro on or off",
	["gesture_outro_pattern"] = "Change outro pattern",
	["gesture_outro_unipolar"] = "Change outro unipolar value",
	["gesture_outro_bipolar"] = "Change outro bipolar value",
	["gesture_outro_transition"] = "Change outro transition",
	["gesture_outro_colour"] = "Change outro colour",
	["gesture_one_bar_pattern"] = "Switch one-bar pattern on or off",
	["gesture_function"] = "Change function",
	["gesture_mute"] = "Mute or unmute track",
	["gesture_solo"] = "Solo or unsolo track",
	["gesture_live"] = "Switch track live",
	["gesture_relaunch"] = "Relaunch clip",
	["gesture_show"] = "Show clip",
	["gesture_clear_mode"] = "Change clear mode",
	["gesture_undo_recording"] = "Undo Rec'n'Run recording",
	["gesture_bake_recording"] = "Bake Rec'n'Run recording",
	["gesture_clear_clip"] = "Clear clip",
	["gesture_clear_scene"] = "Clear scene",
	["gesture_duplicate_mode"] = "Change duplicate mode",
	["gesture_quantise_mode"] = "Change quantise mode",
	["gesture_quantise_clip"] = "Quantise clip",
	["gesture_quantise_scene"] = "Quantise scene",
	["gesture_quantisation"] = "Change quantisation",
	["gesture_duplicate_clip"] = "Duplicate clip",
	["gesture_record_mode"] = "Change record mode",
	["gesture_show_alert"] = "Show alert",
	["gesture_record_clip"] = "Record into clip",
	["gesture_duplicate_scene"] = "Duplicate scene",

	["text_cv_mode_bipolar"] = "Bipolar",
	["text_cv_mode_unipolar"] = "Unipolar",
	["text_cv_mode_pattern"] = "Pattern",
	["text_cv_mode_rec_n_run"] = "Rec'n'Run",
	["text_transition_diagrams"] = "Transition Diagrams",
	["text_shown_clip"] = "Shown Clip",
	["text_name_changes"] = "Name Changes",
	["text_name_field"] = "Name Field",
	["text_name_selected"] = "Name Selected",
	["text_name_entry"] = "Name Entry",
	["text_show"] = "Show Clip",
	["text_show_short"] = "Show",
	["text_show_shortest"] = "Show",
}

for index, letter in ipairs(OUTPUT_LETTERS) do
	texts["text_output_" .. letter .. "_labels"] = "Output " .. string.upper(letter) .. " Labels"
end
for value = 1, 7 do
	texts["text_unipolar" .. value] = UNIPOLAR_VALUES[value]
	texts["text_bipolar" .. value] = BIPOLAR_VALUES[value]
end
for transition, name in ipairs(TRANSITIONS) do
	texts["text_transition" .. transition] = name
end

for track = 1, 8 do
	local selection = "text_track" .. track .. "_selection"
	texts[selection] = "Track " .. track .. " Selection"
	texts[selection .. "_short"] = "T" .. track .. " Sel"
	texts[selection .. "_shortest"] = "T" .. track .. "Sl"

	local mute = "text_track" .. track .. "_mute"
	texts[mute] = "Track " .. track .. " Mute"
	texts[mute .. "_short"] = "T" .. track .. " Mute"
	texts[mute .. "_shortest"] = "T" .. track .. "Mu"

	local solo = "text_track" .. track .. "_solo"
	texts[solo] = "Track " .. track .. " Solo"
	texts[solo .. "_short"] = "T" .. track .. " Solo"
	texts[solo .. "_shortest"] = "T" .. track .. "So"

	local relaunch = "text_track" .. track .. "_relaunch"
	texts[relaunch] = "Track " .. track .. " Relaunch"
	texts[relaunch .. "_short"] = "T" .. track .. " Rel"
	texts[relaunch .. "_shortest"] = "T" .. track .. "Rl"

	texts["text_track" .. track .. "_name"] = "Track " .. track .. " Name"

	local live = "text_track" .. track .. "_live"
	texts[live] = "Track " .. track .. " Live"
	texts[live .. "_short"] = "T" .. track .. " Live"
	texts[live .. "_shortest"] = "T" .. track .. "Lv"
	local record = "text_track" .. track .. "_record"
	texts[record] = "Track " .. track .. " Record"
	texts[record .. "_short"] = "T" .. track .. " Rec"
	texts[record .. "_shortest"] = "T" .. track .. "Rc"
	texts["text_live_gate_out_track" .. track] = "Track " .. track .. " Live Gate Out"
	texts["text_live_note_out_track" .. track] = "Track " .. track .. " Live Note Out"
	texts["text_live_control_out_track" .. track] = "Track " .. track .. " Live Control Out"

	local function_button = "text_track" .. track .. "_function"
	texts[function_button] = "Track " .. track .. " Function Light"
	texts[function_button .. "_light_short"] = "T" .. track .. " Func"
	texts[function_button .. "_light_shortest"] = "T" .. track .. "Fn"

	for _, letter in ipairs(OUTPUT_LETTERS) do
		local upper = string.upper(letter)
		texts["text_cv_out_track" .. track .. "_" .. letter] = "Track " .. track .. " CV Out " .. upper
		texts["text_track" .. track .. "_cv_mode_" .. letter] = "Track " .. track .. " Output " .. upper .. " CV Mode"
		local copy = "text_track" .. track .. "_output_" .. letter .. "_cv_mode"
		texts[copy] = "Track " .. track .. " Output " .. upper .. " CV Mode"
		texts[copy .. "_short"] = "T" .. track .. " " .. upper .. "Mode"
		texts[copy .. "_shortest"] = "M" .. track .. upper
		texts["text_track" .. track .. "_output_" .. letter .. "_name"] = "Track " .. track .. " Output " .. upper .. " Name"
	end

	for row = 1, 8 do
		local clip = "text_track" .. track .. "_clip" .. row
		local long = "Track " .. track .. " Clip " .. row
		local short = "T" .. track .. "C" .. row
		local digits = track .. row

		-- Whether there is a clip, fill-in, landing, intro or outro, its
		-- colour and one-bar pattern, all in one item, for example "T1C1 Sw"
		-- and "S11" for the clip, "T1C1 FSw" and "FS11" for the fill-in.
		for _, kind in ipairs(KINDS) do
			local property = clip .. kind[1] .. "_switches"
			texts[property] = long .. kind[2] .. " Switches"
			texts[property .. "_short"] = short .. " " .. kind[3] .. "Sw"
			texts[property .. "_shortest"] = kind[3] .. "S" .. digits
		end

		texts[clip .. "_name"] = long .. " Name"

		-- The settings of the CV outputs, all four of an output in one item,
		-- for example "T1C1 A" and "11A" for the clip, "T1C1 FA" and "11AF"
		-- for the fill-in, and likewise L, I and O for the landing, the intro
		-- and the outro.
		for _, letter in ipairs(OUTPUT_LETTERS) do
			local upper = string.upper(letter)
			for _, kind in ipairs(KINDS) do
				local property = clip .. kind[1] .. "_" .. letter
				texts[property] = long .. kind[2] .. " Output " .. upper
				texts[property .. "_short"] = short .. " " .. kind[3] .. upper
				texts[property .. "_shortest"] = digits .. upper .. kind[3]
			end
		end

		texts[clip .. "_light"] = long .. " Light"
		texts[clip .. "_light_short"] = short .. " Lgt"
		texts[clip .. "_light_shortest"] = "L" .. digits
	end
end

for scene = 1, 8 do
	local light = "text_scene" .. scene .. "_light"
	texts[light] = "Scene " .. scene .. " Light"
	texts[light .. "_short"] = "Sc" .. scene .. " Lgt"
	texts[light .. "_shortest"] = "SL" .. scene
	texts["text_scene" .. scene .. "_name"] = "Scene " .. scene .. " Name"
end

for number = 1, 8 do
	texts["text_clip" .. number] = "Clip " .. number
	texts["text_pattern" .. number] = "Pattern " .. number
end

for colour, name in ipairs(COLOUR_NAMES) do
	texts["text_colour" .. colour] = name
end

for index = 1, 8 do
	local control = "text_keyboard_control" .. index
	texts[control] = "Control " .. index
	texts[control .. "_short"] = "Ctrl " .. index
	texts[control .. "_shortest"] = "C" .. index
	local switch = "text_keyboard_switch" .. index
	texts[switch] = "Switch " .. index
	texts[switch .. "_short"] = "Swtch " .. index
	texts[switch .. "_shortest"] = "S" .. index
end
