format_version = "2.0"

-- The words of the labels below the launch buttons, drawn by LabelsPanel.cpp.
custom_display_images = {
	jbox.image{ path = "Labels_Launch_Words_16frames" },
	jbox.image{ path = "Labels_Output_Words_27frames" },
}

local TRACK_COUNT = 8
local ROW_COUNT = 8
local OUTPUT_LETTERS = { "a", "b", "c", "d", "e", "f" }

-- The header is the same on the front and the folded front: the tape, the
-- name of the patch, the buttons for browsing and saving patches, and the
-- logo, which shows the mode colour. A transparent display on top of the logo
-- takes a double-click on it to Panel.cpp, which underscores the default
-- names; each panel has a display_id of its own for it.
local function header_widgets(logo_display_id)
	return {
		jbox.sequence_meter{
			graphics = { node = "Logo" },
			value = "/custom_properties/logo_frame",
		},
		jbox.custom_display{
			graphics = { node = "click_logo" },
			background = "transparent",
			display_width_pixels = 285,
			display_height_pixels = 110,
			display_id = logo_display_id,
			values = { "/custom_properties/setup" },
		},
		jbox.device_name{
			graphics = { node = "DeviceName" },
		},
		jbox.patch_name{
			graphics = { node = "PatchName" },
			fg_color = { 0, 179, 179 },
			loader_alt_color = { 0, 90, 90 },
			center = false,
			text_style = "Bold LCD font",
		},
		jbox.patch_browse_group{
			graphics = { node = "PatchBrowseGroup" },
		},
	}
end

local front_widgets = header_widgets(13)

-- Lamps first, whatever takes the clicks afterwards: later widgets are on top.
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "lamp_setup" },
	value = "/custom_properties/setup_light_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "caption_setup" },
	value = "/custom_properties/setup_caption_frame",
})
for track = 1, TRACK_COUNT do
	table.insert(front_widgets, jbox.sequence_meter{
		graphics = { node = "lamp_track" .. track .. "_function" },
		value = "/custom_properties/track" .. track .. "_function_light_frame",
	})
	for row = 1, ROW_COUNT do
		table.insert(front_widgets, jbox.sequence_meter{
			graphics = { node = "lamp_track" .. track .. "_clip" .. row },
			value = "/custom_properties/track" .. track .. "_clip" .. row .. "_light_frame",
		})
	end
end

for scene = 1, ROW_COUNT do
	table.insert(front_widgets, jbox.sequence_meter{
		graphics = { node = "lamp_scene" .. scene },
		value = "/custom_properties/scene" .. scene .. "_light_frame",
	})
end

table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "lamp_back" },
	value = "/custom_properties/back_button_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "label_back" },
	value = "/custom_properties/back_label_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "lamp_forward" },
	value = "/custom_properties/forward_light_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "label_forward" },
	value = "/custom_properties/forward_label_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "lamp_fill_in" },
	value = "/custom_properties/fill_in_light_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "caption_fill_in" },
	value = "/custom_properties/fill_in_label_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "lamp_clear" },
	value = "/custom_properties/clear_light_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "caption_clear" },
	value = "/custom_properties/clear_caption_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "lamp_duplicate" },
	value = "/custom_properties/duplicate_light_frame",
})
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "caption_duplicate" },
	value = "/custom_properties/duplicate_caption_frame",
})

-- Stop, mute and solo, in the order of their display ids from 8 (see Panel.h).
local FUNCTIONS = { "stop", "mute", "solo" }
for _, name in ipairs(FUNCTIONS) do
	table.insert(front_widgets, jbox.sequence_meter{
		graphics = { node = "lamp_function_select_" .. name },
		value = "/custom_properties/function_select_" .. name .. "_light_frame",
	})
	table.insert(front_widgets, jbox.sequence_meter{
		graphics = { node = "caption_function_select_" .. name },
		value = "/custom_properties/function_select_" .. name .. "_caption_frame",
	})
end

-- The labels below the launch buttons, drawn by LabelsPanel.cpp from the
-- frame number the realtime code writes for each row: one unit of their
-- coordinate system is five pixels of the panel.
local function labels_display(node, display_id, height, value)
	return jbox.custom_display{
		graphics = { node = node },
		background = "transparent",
		display_width_pixels = 2240 / 5,
		display_height_pixels = height / 5,
		display_id = display_id,
		values = { value },
		show_remote_box = false,
		show_automation_rect = false,
	}
end
table.insert(front_widgets, labels_display("labels_launch", 20, 280, "/custom_properties/launch_labels_frame"))
for _, letter in ipairs(OUTPUT_LETTERS) do
	table.insert(front_widgets, labels_display("labels_output_" .. letter, 19, 80,
		"/custom_properties/output_" .. letter .. "_labels_frame"))
end
table.insert(front_widgets, jbox.sequence_meter{
	graphics = { node = "transition_diagrams" },
	value = "/custom_properties/transition_diagrams_frame",
})
for scene = 1, ROW_COUNT do
	table.insert(front_widgets, jbox.sequence_meter{
		graphics = { node = "label_scene" .. scene },
		value = "/custom_properties/scene" .. scene .. "_label_frame",
	})
end

-- Clicks on the launch buttons, the scene buttons, the setup button, the
-- clear button, the duplicate button, the back button and the forward button
-- mean different things in launch mode, in setup mode, in clear mode and in
-- duplicate mode, and clicks on the function buttons different things in each
-- function, so they go to the click handler in Panel.cpp, which tells the
-- displays apart by display_id. So do the function select buttons, and the
-- fill-in button, which is held down while the mouse button is, as are the
-- function buttons in mute and solo function. The handler reads and
-- writes properties that are not listed here; the setup state is listed only
-- because a display needs at least one value.
-- The defaults of empty names are drawn by NameDefaultsPanel.cpp, underneath
-- the names and the click displays (see docs/adr/0015). Each panel has a
-- display of its own that covers all of its names. Both list only the setup
-- state and which names are empty, as the realtime code tells them, not the
-- names: for a display this large, every value it lists makes the rack window
-- take noticeably longer to open (see the ADR). As in the big display, one
-- unit of their coordinate system is five pixels of the panel;
-- tools/make-name-areas.lua checks the sizes.
local name_defaults_values = { "/custom_properties/setup", "/custom_properties/empty_names" }
local function name_defaults_display(display_id, width, height)
	return jbox.custom_display{
		graphics = { node = "name_defaults" },
		background = "transparent",
		display_width_pixels = width,
		display_height_pixels = height,
		display_id = display_id,
		values = name_defaults_values,
		show_remote_box = false,
		show_automation_rect = false,
	}
end
table.insert(front_widgets, name_defaults_display(17, 504, 372))

-- The big display is drawn by BigDisplayPanel.cpp, which finds its values by
-- their place in this list: the setup state, the shown clip, the eight track
-- names, the clip names of each track in turn, what the realtime code has to
-- say, then the CV output names of each track in turn. One unit of its
-- coordinate system is five pixels of the panel, the size at which the host
-- draws its fonts.
local big_display_values = { "/custom_properties/setup", "/custom_properties/shown_clip" }
for track = 1, 8 do
	table.insert(big_display_values, "/custom_properties/track" .. track .. "_name")
end
for track = 1, 8 do
	for row = 1, 8 do
		table.insert(big_display_values, "/custom_properties/track" .. track .. "_clip" .. row .. "_name")
	end
end
table.insert(big_display_values, "/custom_properties/big_display")
for track = 1, 8 do
	for _, letter in ipairs({ "a", "b", "c", "d", "e", "f" }) do
		table.insert(big_display_values, "/custom_properties/track" .. track .. "_output_" .. letter .. "_name")
	end
end
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "big_display_area" },
	background = "transparent",
	display_width_pixels = 125,
	display_height_pixels = 297,
	display_id = 15,
	values = big_display_values,
	show_remote_box = false,
	show_automation_rect = false,
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_grid" },
	background = "transparent",
	display_width_pixels = 2190,
	display_height_pixels = 1885,
	display_id = 1,
	values = { "/custom_properties/setup", "/custom_properties/show" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_scenes" },
	background = "transparent",
	display_width_pixels = 130,
	display_height_pixels = 1885,
	display_id = 3,
	values = { "/custom_properties/setup" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_setup" },
	background = "transparent",
	display_width_pixels = 70,
	display_height_pixels = 75,
	display_id = 2,
	values = { "/custom_properties/setup" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_back" },
	background = "transparent",
	display_width_pixels = 130,
	display_height_pixels = 135,
	display_id = 4,
	values = { "/custom_properties/setup" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_fill_in" },
	background = "transparent",
	display_width_pixels = 130,
	display_height_pixels = 135,
	display_id = 5,
	values = { "/custom_properties/fill_in" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_clear" },
	background = "transparent",
	display_width_pixels = 130,
	display_height_pixels = 135,
	display_id = 11,
	values = { "/custom_properties/setup" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_duplicate" },
	background = "transparent",
	display_width_pixels = 130,
	display_height_pixels = 135,
	display_id = 12,
	values = { "/custom_properties/setup" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_forward" },
	background = "transparent",
	display_width_pixels = 130,
	display_height_pixels = 135,
	display_id = 6,
	values = { "/custom_properties/setup" },
})
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "click_functions" },
	background = "transparent",
	display_width_pixels = 2055,
	display_height_pixels = 75,
	display_id = 7,
	values = { "/custom_properties/selected_function" },
})
-- Whether each track is live, then the keyboard's controls and switches, in
-- the order of kKeyboardKeys in Panel.cpp; an invisible widget for their
-- Remote items, which takes no clicks.
local keyboard_values = {}
for track = 1, TRACK_COUNT do
	table.insert(keyboard_values, "/custom_properties/track" .. track .. "_live")
end
for _, kind in ipairs({ "control", "switch" }) do
	for index = 1, 8 do
		table.insert(keyboard_values, "/custom_properties/keyboard_" .. kind .. index)
	end
end
table.insert(front_widgets, jbox.custom_display{
	graphics = { node = "keyboard" },
	background = "transparent",
	display_width_pixels = 240,
	display_height_pixels = 10,
	display_id = 16,
	values = keyboard_values,
})
for index, name in ipairs(FUNCTIONS) do
	table.insert(front_widgets, jbox.custom_display{
		graphics = { node = "click_function_select_" .. name },
		background = "transparent",
		display_width_pixels = 130,
		display_height_pixels = 135,
		display_id = 7 + index,
		values = { "/custom_properties/selected_function" },
	})
end

-- The names (see docs/adr/0007): each is two text widgets on top of each
-- other, bound to the same property, that open the host's text field on a
-- double click. One shows the name while it is not empty, the other the
-- default name while it is. They come after the click displays, so that
-- clicks on a name reach the name. Track names are larger than clip and scene
-- names, all in the light grey of the labels; the functions that show or hide
-- them are in gui_functions.lua.
local NAME_COLOUR = { 208, 208, 208 }
local TRACK_NAME_STYLE = "Arial medium small font"
local NAME_STYLE = "Arial small font"

-- node is the name of the area in device_2D.lua without "_value", name the
-- property; shown names the function that shows or hides it, which reads the
-- setup state. The widget shows nothing while the name is empty, but still
-- opens the host's text field on a double click; the default underneath is
-- drawn by the display of the default names.
local function add_name_widget(widgets, node, name, text_style, shown)
	table.insert(widgets, jbox.value_display{
		graphics = { node = node .. "_value" },
		value = "/custom_properties/" .. name,
		text_style = text_style,
		text_color = NAME_COLOUR,
		show_remote_box = false,
		show_automation_rect = false,
		visibility = shown and { values = { "/custom_properties/setup" }, func = shown } or nil,
	})
end

-- On the front panel, every name depends on the setup state: track names,
-- clip names and CV output names have functions of their own, since in the
-- editing steps only those of the launch button being edited and its track
-- are shown.
local function add_front_name_widget(node, name, text_style)
	add_name_widget(front_widgets, node, name, text_style, "is_" .. node .. "_shown")
end

for track = 1, TRACK_COUNT do
	local track_name = "track" .. track .. "_name"
	add_front_name_widget(track_name, track_name, TRACK_NAME_STYLE)
	for row = 1, ROW_COUNT do
		-- Above its launch button, and in the editing steps above the first
		-- launch button of its track
		local clip_name = "track" .. track .. "_clip" .. row .. "_name"
		add_front_name_widget(clip_name, clip_name, NAME_STYLE)
		add_front_name_widget(clip_name .. "_edit", clip_name, NAME_STYLE)
	end
	-- The same properties as on the back panel, so that a change on either
	-- panel shows on both
	for _, letter in ipairs(OUTPUT_LETTERS) do
		local output_name = "track" .. track .. "_output_" .. letter .. "_name"
		add_front_name_widget(output_name .. "_front", output_name, NAME_STYLE)
	end
end
for scene = 1, ROW_COUNT do
	local scene_name = "scene" .. scene .. "_name"
	add_name_widget(front_widgets, scene_name, scene_name, NAME_STYLE, "is_name_shown_in_launch_mode")
end

front = jbox.panel{
	graphics = { node = "Bg" },
	widgets = front_widgets,
}

local back_widgets = {
	jbox.device_name{
		graphics = { node = "DeviceName" },
	},
	name_defaults_display(18, 480, 236),
}

-- Each CV output with the switch for its CV mode, a vertical fader with
-- three positions that is dragged or clicked.
for track = 1, TRACK_COUNT do
	for _, letter in ipairs(OUTPUT_LETTERS) do
		table.insert(back_widgets, jbox.cv_output_socket{
			graphics = { node = "cv_out_track" .. track .. "_" .. letter },
			socket = "/cv_outputs/track" .. track .. "_" .. letter,
		})
		table.insert(back_widgets, jbox.sequence_fader{
			graphics = { node = "cv_mode_track" .. track .. "_" .. letter },
			handle_size = 0,
			value = "/custom_properties/track" .. track .. "_cv_mode_" .. letter,
		})
	end
	-- The live outputs, which carry Poly CV.
	for _, kind in ipairs({ "gate", "note", "control" }) do
		table.insert(back_widgets, jbox.cv_output_socket{
			graphics = { node = "live_" .. kind .. "_track" .. track },
			socket = "/cv_outputs/track" .. track .. "_live_" .. kind,
		})
	end
end

-- The track names and the CV output names on the back panel are always shown.
for track = 1, TRACK_COUNT do
	add_name_widget(back_widgets, "track" .. track .. "_name", "track" .. track .. "_name", TRACK_NAME_STYLE)
	for _, letter in ipairs(OUTPUT_LETTERS) do
		local output_name = "track" .. track .. "_output_" .. letter .. "_name"
		add_name_widget(back_widgets, output_name, output_name, NAME_STYLE)
	end
end

back = jbox.panel{
	graphics = { node = "Bg" },
	widgets = back_widgets,
}

folded_front = jbox.panel{
	graphics = { node = "Bg" },
	widgets = header_widgets(14),
}

folded_back = jbox.panel{
	graphics = { node = "Bg" },
	cable_origin = { node = "CableOrigin" },
	widgets = {
		jbox.device_name{
			graphics = { node = "DeviceName" },
		},
	},
}
