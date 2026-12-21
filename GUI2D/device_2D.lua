format_version = "2.0"

local TRACK_COUNT = 8

-- Layout of the button grid, in pixels. Each scene has a row of clip names
-- above its launch buttons and a row of labels below them, and the first one
-- the track names above as well; the back button and the forward button sit
-- right below the header, the function select buttons near the bottom.
-- The grid sits right of centre, leaving room on the left for the patch name
-- display and the transition diagrams: the fill-in button on the left and the
-- scene buttons on the right are 100 pixels from it (see SIDE_GAP below), the
-- scene buttons 218 pixels from the right edge of the panel.
local LAUNCH_LEFT = 1136
local LAUNCH_TOP = 460
local TRACK_PITCH = 283
local ROW_PITCH = 250
local FUNCTION_LEFT = LAUNCH_LEFT + 67
local FUNCTION_TOP = 2440
local FUNCTION_WIDTH = 70
local FUNCTION_HEIGHT = 75

-- The header is the strip above the divider on the front panel. It is as high
-- as the folded panel, so the logo sits at the same place on both. It is a
-- lamp with one frame for each colour, of which it shows the mode colour:
-- light grey in launch mode, green in clip picking, yellow in clip editing,
-- orange in fill-in editing, blue in landing editing, pink in intro editing,
-- turquoise in outro editing, red in clear mode, fuchsia in duplicate mode.
local LOGO_OFFSET = { 3385, 20 }

-- The tape, the patch name display and the patch browse group also sit at the
-- same place on both. The name itself is drawn by the host inside the area.
local TAPE_OFFSET = { 1164, 42 }
-- On the back panel: the tape, and the top of the first live output.
local BACK_TAPE_LEFT = 1681
local BACK_TAPE_TOP = 204
local LIVE_JACK_TOP = 1810
local PATCH_DISPLAY_OFFSET = { 176, 30 }
local PATCH_NAME_OFFSET = { 196, 50 }
local PATCH_BROWSE_OFFSET = { 837, 20 }

-- The big display sits on the front panel only, below the patch name display
-- and above the transition diagrams, as wide as the patch name display. Its
-- image is part of the panel; what it shows is drawn into a display of the
-- same size on top of it (see BigDisplayPanel.cpp).
local BIG_DISPLAY_OFFSET = { 176, 193 }
local BIG_DISPLAY_SIZE = { 625, 1485 }

-- The upper screws sit below the divider, which ends at 160 pixels. The left
-- screws are 40 pixels from the edge, and the right ones as far from theirs.
-- Each shows a different frame of the screw strip (see tools/make-screws.sh).
local PANEL_WIDTH = 3770
local SCREW_SIZE = 95
local SCREW_LEFT = 40
local SCREW_RIGHT = PANEL_WIDTH - SCREW_LEFT - SCREW_SIZE
local SCREW_TOP = 198
local SCREW_BOTTOM = 2617

front = {
	Bg = {
		{ path = "Panel_Front_8U_dark" },
	},
	ScrewTopLeft = { offset = { SCREW_LEFT, SCREW_TOP }, { path = "Screw_17_1" } },
	ScrewTopRight = { offset = { SCREW_RIGHT, SCREW_TOP }, { path = "Screw_17_2" } },
	ScrewBottomLeft = { offset = { SCREW_LEFT, SCREW_BOTTOM }, { path = "Screw_17_3" } },
	ScrewBottomRight = { offset = { SCREW_RIGHT, SCREW_BOTTOM }, { path = "Screw_17_4" } },
	Logo = {
		offset = LOGO_OFFSET,
		{ path = "Logo_14frames", frames = 14 },
	},
	click_logo = {
		offset = LOGO_OFFSET,
		{ size = { 285, 110 } },
	},
	DeviceName = {
		offset = TAPE_OFFSET,
		{ path = "Tape_Horizontal_1frames" },
	},
	PatchDisplay = {
		offset = PATCH_DISPLAY_OFFSET,
		{ path = "Patch_Display" },
	},
	PatchName = {
		offset = PATCH_NAME_OFFSET,
		{ path = "Patch_Name_Area" },
	},
	PatchBrowseGroup = {
		offset = PATCH_BROWSE_OFFSET,
		{ path = "PatchBrowseGroup" },
	},
	BigDisplay = {
		offset = BIG_DISPLAY_OFFSET,
		{ path = "Big_Display" },
	},
	big_display_area = {
		offset = BIG_DISPLAY_OFFSET,
		{ size = BIG_DISPLAY_SIZE },
	},
}

local ROW_COUNT = 8
local BUTTON_WIDTH = 205
local BUTTON_HEIGHT = 135

-- The launch buttons are lamps showing one frame of a film strip: unlit, then
-- dim and vibrant for each of the fourteen colours. One transparent display
-- lies on top of all of them and takes the clicks; its size is rounded up to
-- a multiple of 5 pixels.
for track = 1, TRACK_COUNT do
	for row = 1, ROW_COUNT do
		front["lamp_track" .. track .. "_clip" .. row] = {
			offset = { LAUNCH_LEFT + TRACK_PITCH * (track - 1), LAUNCH_TOP + ROW_PITCH * (row - 1) },
			{ path = "Launch_Button_29frames", frames = 29 },
		}
	end
end
local GRID_WIDTH = TRACK_PITCH * (TRACK_COUNT - 1) + BUTTON_WIDTH + 4
local GRID_HEIGHT = ROW_PITCH * (ROW_COUNT - 1) + BUTTON_HEIGHT
front.click_grid = {
	offset = { LAUNCH_LEFT, LAUNCH_TOP },
	{ size = { GRID_WIDTH, GRID_HEIGHT } },
}

-- The scene buttons stand 100 pixels to the right of the grid, each level with
-- its scene. They are lamps as well, showing one frame of the forward
-- buttons' film strip, laid out like the launch buttons', with one
-- transparent display on top of all eight.
local SCENE_WIDTH = 130
local SIDE_GAP = 100
local SCENE_LEFT = LAUNCH_LEFT + TRACK_PITCH * (TRACK_COUNT - 1) + BUTTON_WIDTH + SIDE_GAP
for scene = 1, ROW_COUNT do
	front["lamp_scene" .. scene] = {
		offset = { SCENE_LEFT, LAUNCH_TOP + ROW_PITCH * (scene - 1) },
		{ path = "Forward_Button_29frames", frames = 29 },
	}
end
front.click_scenes = {
	offset = { SCENE_LEFT, LAUNCH_TOP },
	{ size = { SCENE_WIDTH, GRID_HEIGHT } },
}

-- The labels sit centred below their buttons, their tops 8 pixels above the
-- bottom of the buttons' images, right below the buttons themselves. Those of
-- the launch buttons are drawn word by word by displays that start 25 pixels
-- left of the grid (see LabelsPanel.cpp and docs/adr/0016): one for scenes 1
-- and 2, and one for each of scenes 3 to 8, which stand for the CV outputs A
-- to F, with two lines below every launch button. Each scene button's label
-- is 250 pixels wide and unlit, white or green.
local LABEL_GAP = -8
local SCENE_LABEL_WIDTH = 250

-- The labels of the scene buttons, the lines beside the back button and the
-- forward button and the captions of the side buttons, the function select
-- buttons and the setup button are drawn word by word as well, by one display
-- that covers them all (see LabelsPanel.cpp and docs/adr/0016). Each word
-- stands in a frame of 300 by 30 pixels of GUI2D/Labels_Setup_Words_27frames.png,
-- placed in it as tools/make-label-strips.sh places it: centred, or aligned
-- on the right or the left. These are the frames' top-left corners, by name;
-- setup_label_words below puts them in the order of the strip.
local SETUP_WORD_WIDTH = 300
local SETUP_WORD_HEIGHT = 30
local setup_word_places = {}
local function place_setup_word(name, left, top)
	setup_word_places[name] = { left, top }
end
-- A word centred in an area width pixels wide, from left.
local function place_centred_word(name, left, top, width)
	place_setup_word(name, left - (SETUP_WORD_WIDTH - width) / 2, top)
end
-- Scenes 1 and 2, each with a second line for quantise setup.
front.labels_launch = {
	offset = { LAUNCH_LEFT - 25, LAUNCH_TOP + BUTTON_HEIGHT + LABEL_GAP },
	{ size = { 2240, 315 } },
}
local OUTPUT_LETTERS = { "a", "b", "c", "d", "e", "f" }
for output, letter in ipairs(OUTPUT_LETTERS) do
	front["labels_output_" .. letter] = {
		offset = { LAUNCH_LEFT - 25, LAUNCH_TOP + ROW_PITCH * (output + 1) + BUTTON_HEIGHT + LABEL_GAP },
		{ size = { 2240, 80 } },
	}
end

-- The five sets of transition diagrams stand in two columns: TRANSITION alone
-- in the first row, FILL-IN and LANDING in the second, INTRO and OUTRO in the
-- third. One lamp shows them all grey or one set lit (see
-- tools/make-cv-labels.py).
front.transition_diagrams = {
	offset = { 211, 1711 },
	{ path = "Transition_Diagrams_6frames", frames = 6 },
}
for scene = 1, ROW_COUNT do
	place_centred_word("scene" .. scene,
		SCENE_LEFT + (SCENE_WIDTH - SCENE_LABEL_WIDTH) / 2,
		LAUNCH_TOP + ROW_PITCH * (scene - 1) + BUTTON_HEIGHT + LABEL_GAP,
		SCENE_LABEL_WIDTH)
end

-- The names the user types (see "Track name", "Clip name" and "Scene name" in
-- CONTEXT.md) sit in areas as wide as a track, centred over their buttons. On
-- each panel a display that covers every name draws them, and they are typed
-- into the name field of the panel (see NamesPanel.cpp and docs/adr/0015).
-- The areas are no nodes of their own, only entries of name_areas, which
-- tools/make-name-areas.lua writes to NameAreas.h.
-- A clip name sits right above its launch button, in the space between the
-- labels of the scene above and the button; a scene name likewise above its
-- scene button, in a narrower area that keeps clear of the clip names of
-- track 8. The track names sit above the clip names of scene 1, in a taller
-- area for their larger font, moved down by TRACK_NAME_SHIFT to sit closer
-- to the clip names below them. The clip names and scene names are moved down
-- by NAME_SHIFT to sit in the bevelled fields of the panel.
local NAME_WIDTH = 280
local SCENE_NAME_WIDTH = 250
local NAME_HEIGHT = 50
local TRACK_NAME_HEIGHT = 60
local NAME_INSET = math.floor((BUTTON_WIDTH - NAME_WIDTH) / 2)
local TRACK_NAME_SHIFT = 5
local NAME_SHIFT = 5
-- The sizes of the name areas: a clip name or a CV output name, a track name
-- on the front panel, a scene name, a track name on the back panel.
local NAME_AREA_SIZES = {
	Name_Area = { 280, 50 },
	Name_Area_Track = { 280, 60 },
	Name_Area_Scene = { 250, 50 },
	Name_Area_Back = { 300, 60 },
}
-- Each panel's name areas by name, { left, top, width, height } in pixels of
-- the panel, and the bounds of all of them and of the name field together.
name_areas = {}
local name_bounds = {}
local function extend_name_bounds(panel, left, top, width, height)
	local bounds = name_bounds[panel] or { left, top, left, top }
	bounds[1] = math.min(bounds[1], left)
	bounds[2] = math.min(bounds[2], top)
	bounds[3] = math.max(bounds[3], left + width)
	bounds[4] = math.max(bounds[4], top + height)
	name_bounds[panel] = bounds
end
local function add_name_areas(panel, name, left, top, kind)
	local size = NAME_AREA_SIZES[kind]
	name_areas[panel] = name_areas[panel] or {}
	name_areas[panel][name] = { left, top, size[1], size[2] }
	extend_name_bounds(panel, left, top, size[1], size[2])
end
-- The name field of a panel: the host's text field in which the name clicked
-- last is typed, shown only while one is selected. Its image is transparent;
-- the display of the names draws its background.
local function add_name_field(panel, left, top, width, height, path)
	panel.name_field = { offset = { left, top }, { path = path } }
	extend_name_bounds(panel, left, top, width, height)
end
-- The display of the names covers every name area of the panel and its name
-- field, in multiples of five pixels, since one unit of its coordinate system
-- is five pixels (see display_width_pixels in hdgui_2D.lua).
local function add_names_display(panel)
	local bounds = name_bounds[panel]
	local left = math.floor(bounds[1] / 5) * 5
	local top = math.floor(bounds[2] / 5) * 5
	local right = math.ceil(bounds[3] / 5) * 5
	local bottom = math.ceil(bounds[4] / 5) * 5
	panel.names = { offset = { left, top }, { size = { right - left, bottom - top } } }
end
for track = 1, TRACK_COUNT do
	local left = LAUNCH_LEFT + TRACK_PITCH * (track - 1) + NAME_INSET
	add_name_areas(front, "track" .. track .. "_name", left, LAUNCH_TOP - NAME_HEIGHT - TRACK_NAME_HEIGHT + TRACK_NAME_SHIFT, "Name_Area_Track")
	for row = 1, ROW_COUNT do
		local top = LAUNCH_TOP + ROW_PITCH * (row - 1) - NAME_HEIGHT + NAME_SHIFT
		add_name_areas(front, "track" .. track .. "_clip" .. row .. "_name", left, top, "Name_Area")
		-- In the editing steps, the clip name of the launch button being edited
		-- sits above the first launch button of its track, below the track name,
		-- whatever its row, to leave room for the CV output names.
		add_name_areas(front, "track" .. track .. "_clip" .. row .. "_name_edit", left,
			LAUNCH_TOP - NAME_HEIGHT + NAME_SHIFT, "Name_Area")
	end
end
-- In the editing steps, the CV output names of the track being edited sit
-- above the first launch button of the rows that set them, rows 3 to 8 (see
-- "CV output name" in CONTEXT.md), where the clip names of track 1 sit
-- otherwise.
for track = 1, TRACK_COUNT do
	for output, letter in ipairs(OUTPUT_LETTERS) do
		add_name_areas(front, "track" .. track .. "_output_" .. letter .. "_name_front",
			LAUNCH_LEFT + NAME_INSET, LAUNCH_TOP + ROW_PITCH * (output + 1) - NAME_HEIGHT + NAME_SHIFT, "Name_Area")
	end
end
for scene = 1, ROW_COUNT do
	local top = LAUNCH_TOP + ROW_PITCH * (scene - 1) - NAME_HEIGHT + NAME_SHIFT
	add_name_areas(front, "scene" .. scene .. "_name", SCENE_LEFT + (SCENE_WIDTH - SCENE_NAME_WIDTH) / 2, top, "Name_Area_Scene")
end
-- The front panel's name field stands to the right of the setup button, 20
-- pixels from it, as far as the right edge of the grid, level with the middle
-- of the back button, the forward button and the setup button.
add_name_field(front, 2455, 218, 870, 60, "Name_Field_Front")
add_names_display(front)

-- A function button is a lamp showing one frame of a film strip laid out like
-- the launch buttons'. One transparent display lies on top of all eight; its
-- width is rounded up to a multiple of 5 pixels.
for track = 1, TRACK_COUNT do
	front["lamp_track" .. track .. "_function"] = {
		offset = { FUNCTION_LEFT + TRACK_PITCH * (track - 1), FUNCTION_TOP },
		{ path = "Function_Button_29frames", frames = 29 },
	}
end
front.click_functions = {
	offset = { FUNCTION_LEFT, FUNCTION_TOP },
	{ size = { TRACK_PITCH * (TRACK_COUNT - 1) + FUNCTION_WIDTH + 4, FUNCTION_HEIGHT } },
}

-- The back button stands above the first track, centred in the width of a
-- launch button, 20 pixels below the header, which leaves room for the track
-- names and the clip names of scene 1 between it and the grid. It is a lamp
-- showing one frame of a film strip laid out like the launch buttons', with a
-- transparent display of the same size on top.
local BACK_LEFT = LAUNCH_LEFT + 38
local BACK_TOP = 180
front.lamp_back = {
	offset = { BACK_LEFT, BACK_TOP },
	{ path = "Back_Button_29frames", frames = 29 },
}
front.click_back = {
	offset = { BACK_LEFT, BACK_TOP },
	{ size = { 130, 135 } },
}

-- Its labels, one line for each step it goes back to, stand to its left,
-- aligned on the right 10 pixels from the button and centred on it, a line
-- every 29 pixels, their capitals 20 pixels high; one line is lit at a time.
local STEP_LABEL_WIDTH = 300
local STEP_LABEL_GAP = 10
local STEP_PITCH = 29
local STEP_CAP_HEIGHT = 20
local function place_step_words(names, left)
	local top = BACK_TOP + math.floor((BUTTON_HEIGHT - (#names - 1) * STEP_PITCH - STEP_CAP_HEIGHT) / 2)
	for line, name in ipairs(names) do
		place_setup_word(name, left, top + (line - 1) * STEP_PITCH)
	end
end
place_step_words({ "back_launch", "back_pick_clip", "back_edit_clip", "back_fill_in", "back_landing", "back_intro" },
	BACK_LEFT - STEP_LABEL_GAP - STEP_LABEL_WIDTH)

-- The forward button stands beside it, above the second track, and looks
-- like a scene button, which is the other way round; its labels stand to its
-- right, aligned on the left.
local FORWARD_LEFT = BACK_LEFT + TRACK_PITCH
front.lamp_forward = {
	offset = { FORWARD_LEFT, BACK_TOP },
	{ path = "Forward_Button_29frames", frames = 29 },
}
front.click_forward = {
	offset = { FORWARD_LEFT, BACK_TOP },
	{ size = { 130, 135 } },
}
place_step_words({ "forward_fill_in", "forward_landing", "forward_intro", "forward_outro" },
	FORWARD_LEFT + 130 + STEP_LABEL_GAP)

-- The fill-in button stands to the left of scene 2, as far from the grid as
-- the scene buttons are on the right. It is a side button: like a scene button
-- but without an arrow, with a film strip laid out like the launch buttons'.
-- Its caption is white or orange, centred below it like a label.
local FILL_IN_LEFT = LAUNCH_LEFT - (SCENE_LEFT - (LAUNCH_LEFT + TRACK_PITCH * (TRACK_COUNT - 1) + BUTTON_WIDTH)) - SCENE_WIDTH
local FILL_IN_TOP = LAUNCH_TOP + ROW_PITCH * 1
local CAPTION_WIDTH = 250
front.lamp_fill_in = {
	offset = { FILL_IN_LEFT, FILL_IN_TOP },
	{ path = "Side_Button_29frames", frames = 29 },
}
front.click_fill_in = {
	offset = { FILL_IN_LEFT, FILL_IN_TOP },
	{ size = { 130, 135 } },
}
place_centred_word("fill_in", FILL_IN_LEFT + (SCENE_WIDTH - CAPTION_WIDTH) / 2, FILL_IN_TOP + BUTTON_HEIGHT + LABEL_GAP, CAPTION_WIDTH)

-- The clear button is a side button like the fill-in button, below it, to
-- the left of scene 3. Its caption is white, dark grey in setup mode,
-- duplicate mode and quantise mode, or red in clear mode.
local CLEAR_TOP = LAUNCH_TOP + ROW_PITCH * 2
front.lamp_clear = {
	offset = { FILL_IN_LEFT, CLEAR_TOP },
	{ path = "Side_Button_Clear_8frames", frames = 8 },
}
front.click_clear = {
	offset = { FILL_IN_LEFT, CLEAR_TOP },
	{ size = { 130, 135 } },
}
place_centred_word("clear", FILL_IN_LEFT + (SCENE_WIDTH - CAPTION_WIDTH) / 2, CLEAR_TOP + BUTTON_HEIGHT + LABEL_GAP, CAPTION_WIDTH)

-- The duplicate button is a side button like the clear button, below it, to
-- the left of scene 4. Its caption is white, dark grey in setup mode, clear
-- mode and quantise mode, or fuchsia in duplicate mode.
local DUPLICATE_TOP = LAUNCH_TOP + ROW_PITCH * 3
front.lamp_duplicate = {
	offset = { FILL_IN_LEFT, DUPLICATE_TOP },
	{ path = "Side_Button_Duplicate_8frames", frames = 8 },
}
front.click_duplicate = {
	offset = { FILL_IN_LEFT, DUPLICATE_TOP },
	{ size = { 130, 135 } },
}
place_centred_word("duplicate", FILL_IN_LEFT + (SCENE_WIDTH - CAPTION_WIDTH) / 2, DUPLICATE_TOP + BUTTON_HEIGHT + LABEL_GAP, CAPTION_WIDTH)

-- The quantise button is a side button like the duplicate button, below it,
-- to the left of scene 5. Its caption is white, dark grey in setup mode, clear
-- mode, duplicate mode and record mode, or turquoise in quantise mode.
local QUANTISE_TOP = LAUNCH_TOP + ROW_PITCH * 4
front.lamp_quantise = {
	offset = { FILL_IN_LEFT, QUANTISE_TOP },
	{ path = "Side_Button_Quantise_8frames", frames = 8 },
}
front.click_quantise = {
	offset = { FILL_IN_LEFT, QUANTISE_TOP },
	{ size = { 130, 135 } },
}
place_centred_word("quantise", FILL_IN_LEFT + (SCENE_WIDTH - CAPTION_WIDTH) / 2, QUANTISE_TOP + BUTTON_HEIGHT + LABEL_GAP, CAPTION_WIDTH)

-- The record button is a side button like the clear button, to the left of
-- scene 8. Its caption is white, dark grey where a press does nothing, or red
-- in record mode and while a record clip is armed or recording.
local RECORD_TOP = LAUNCH_TOP + ROW_PITCH * 7
front.lamp_record = {
	offset = { FILL_IN_LEFT, RECORD_TOP },
	{ path = "Side_Button_Record_6frames", frames = 6 },
}
front.click_record = {
	offset = { FILL_IN_LEFT, RECORD_TOP },
	{ size = { 130, 135 } },
}
place_centred_word("record", FILL_IN_LEFT + (SCENE_WIDTH - CAPTION_WIDTH) / 2, RECORD_TOP + BUTTON_HEIGHT + LABEL_GAP, CAPTION_WIDTH)

-- The function select buttons are side buttons in a row below the function
-- buttons: MUTE below track 2, SOLO below track 3, STOP below track 8, each
-- centred in the width of a launch button like the back button. Each has a
-- transparent display on top and its caption centred below it like a label,
-- white or in the colour of its function.
local FUNCTION_SELECT_TOP = FUNCTION_TOP + FUNCTION_HEIGHT + 35
local FUNCTION_SELECT_TRACKS = { stop = 8, mute = 2, solo = 3 }
for name, track in pairs(FUNCTION_SELECT_TRACKS) do
	local left = LAUNCH_LEFT + TRACK_PITCH * (track - 1) + 38
	front["lamp_function_select_" .. name] = {
		offset = { left, FUNCTION_SELECT_TOP },
		{ path = "Side_Button_29frames", frames = 29 },
	}
	front["click_function_select_" .. name] = {
		offset = { left, FUNCTION_SELECT_TOP },
		{ size = { SCENE_WIDTH, BUTTON_HEIGHT } },
	}
	place_centred_word(name, left + (SCENE_WIDTH - CAPTION_WIDTH) / 2, FUNCTION_SELECT_TOP + BUTTON_HEIGHT + LABEL_GAP, CAPTION_WIDTH)
end
-- An invisible strip along the foot of the front panel, standing for every
-- track's live state and the keyboard's controls, switches and foot
-- switch, since the host wants a widget on the front panel for every Remote item (see
-- kDisplayID_Keyboard in Panel.h).
front.keyboard = {
	offset = { LAUNCH_LEFT, 2745 },
	{ size = { 250, 10 } },
}

-- The setup button is a side button like the clear button, in the row of the
-- back button and the forward button, above the fifth track, centred in the
-- width of a launch button like them, where the Session button sits on the
-- Launchpad MK2 and the Launchpad Pro. Its caption SETUP is centred below it
-- like a label, in white, dark grey, green, yellow, orange, blue, pink or
-- turquoise.
local SETUP_LEFT = BACK_LEFT + TRACK_PITCH * 4
front.lamp_setup = {
	offset = { SETUP_LEFT, BACK_TOP },
	{ path = "Side_Button_29frames", frames = 29 },
}
front.click_setup = {
	offset = { SETUP_LEFT, BACK_TOP },
	{ size = { 130, 135 } },
}
place_centred_word("setup", SETUP_LEFT + (SCENE_WIDTH - CAPTION_WIDTH) / 2, BACK_TOP + BUTTON_HEIGHT + LABEL_GAP, CAPTION_WIDTH)

-- The words of the setup labels and captions in the order of the strip and of
-- CLabels::kSetupWord*, { left, top } in pixels of the panel, and the display
-- that draws them, covering all of them in multiples of five pixels, since
-- one unit of its coordinate system is five pixels (see
-- display_width_pixels in hdgui_2D.lua). tools/make-name-areas.lua writes
-- them to SetupWordPlaces.h.
setup_label_words = {}
local SETUP_WORD_ORDER = {
	"back_launch", "back_pick_clip", "back_edit_clip", "back_fill_in", "back_landing", "back_intro",
	"forward_fill_in", "forward_landing", "forward_intro", "forward_outro",
	"scene1", "scene2", "scene3", "scene4", "scene5", "scene6", "scene7", "scene8",
	"fill_in", "clear", "duplicate", "quantise", "record", "stop", "mute", "solo", "setup",
}
local setup_bounds = nil
for _, name in ipairs(SETUP_WORD_ORDER) do
	local place = assert(setup_word_places[name], name)
	table.insert(setup_label_words, { name = name, place[1], place[2] })
	local right, bottom = place[1] + SETUP_WORD_WIDTH, place[2] + SETUP_WORD_HEIGHT
	setup_bounds = setup_bounds or { place[1], place[2], right, bottom }
	setup_bounds[1] = math.min(setup_bounds[1], place[1])
	setup_bounds[2] = math.min(setup_bounds[2], place[2])
	setup_bounds[3] = math.max(setup_bounds[3], right)
	setup_bounds[4] = math.max(setup_bounds[4], bottom)
end
do
	local left = math.floor(setup_bounds[1] / 5) * 5
	local top = math.floor(setup_bounds[2] / 5) * 5
	local right = math.ceil(setup_bounds[3] / 5) * 5
	local bottom = math.ceil(setup_bounds[4] / 5) * 5
	front.setup_labels = { offset = { left, top }, { size = { right - left, bottom - top } } }
end

-- The back panel is one picture, GUI2D/Launchnik_Back_Panel_1frame.png, with
-- every caption, line and decoration drawn in; the widgets sit on it where its
-- design has them (issue #33). The tape is the stock one.
back = {
	Bg = {
		{ path = "Launchnik_Back_Panel_1frame" },
	},
	DeviceName = {
		offset = { BACK_TAPE_LEFT, BACK_TAPE_TOP },
		{ path = "Tape_Horizontal_1frames" },
	},
}

-- Six CV outputs, A to F from the top, for each track, 300 pixels apart
-- across and 200 down, each with the switch for its CV mode to its left: the
-- stock bypass switch, whose frames from the bottom position up stand for
-- bipolar, unipolar and pattern. Above each its name, and above the outputs
-- of a track the track name.
local JACK_LEFT = 840
local JACK_TOP = 610
local JACK_PITCH = 300
local OUTPUT_PITCH = 200
local SWITCH_LEFT = 750
local SWITCH_TOP = 595
local OUTPUT_NAME_LEFT = 695
local OUTPUT_NAME_TOP = 540
local TRACK_NAME_LEFT = 685
local TRACK_NAME_TOP = 410
for track = 1, TRACK_COUNT do
	local across = JACK_PITCH * (track - 1)
	for output, letter in ipairs(OUTPUT_LETTERS) do
		local down = OUTPUT_PITCH * (output - 1)
		back["cv_out_track" .. track .. "_" .. letter] = {
			offset = { JACK_LEFT + across, JACK_TOP + down },
			{ path = "SharedCVJack", frames = 3 },
		}
		-- Output A has a fourth position on top, Rec'n'Run.
		back["cv_mode_track" .. track .. "_" .. letter] = {
			offset = { SWITCH_LEFT + across, SWITCH_TOP + down },
			output == 1 and { path = "CV_Mode_Switch_4frames", frames = 4 } or { path = "CV_Mode_Switch_3frames", frames = 3 },
		}
		add_name_areas(back, "track" .. track .. "_output_" .. letter .. "_name",
			OUTPUT_NAME_LEFT + across, OUTPUT_NAME_TOP + down, "Name_Area")
	end
	add_name_areas(back, "track" .. track .. "_name", TRACK_NAME_LEFT + across, TRACK_NAME_TOP, "Name_Area_Back")

	-- The live outputs below the CV outputs, in line with them: gate, note
	-- and control from the top.
	for index, kind in ipairs({ "gate", "note", "control" }) do
		back["live_" .. kind .. "_track" .. track] = {
			offset = { JACK_LEFT + across, LIVE_JACK_TOP + OUTPUT_PITCH * (index - 1) },
			{ path = "SharedCVJack", frames = 3 },
		}
	end
end

-- The back panel's name field stands to the right of the device name's tape,
-- level with its middle.
add_name_field(back, 2135, 207, 950, 60, "Name_Field_Back")
add_names_display(back)

folded_front = {
	Bg = {
		{ path = "Panel_Folded_Front_dark" },
	},
	Logo = {
		offset = LOGO_OFFSET,
		{ path = "Logo_14frames", frames = 14 },
	},
	click_logo = {
		offset = LOGO_OFFSET,
		{ size = { 285, 110 } },
	},
	DeviceName = {
		offset = TAPE_OFFSET,
		{ path = "Tape_Horizontal_1frames" },
	},
	PatchDisplay = {
		offset = PATCH_DISPLAY_OFFSET,
		{ path = "Patch_Display" },
	},
	PatchName = {
		offset = PATCH_NAME_OFFSET,
		{ path = "Patch_Name_Area" },
	},
	PatchBrowseGroup = {
		offset = PATCH_BROWSE_OFFSET,
		{ path = "PatchBrowseGroup" },
	},
}

-- The folded back panel has the small logo on the right, inside the frame
-- that keeps clear of the rack rail.
folded_back = {
	Bg = {
		{ path = "Panel_Folded_Back_dark" },
	},
	DeviceName = {
		offset = { 240, 42 },
		{ path = "Tape_Horizontal_1frames" },
	},
	Logo = {
		offset = { 3285, 30 },
		{ path = "Launchnik_Logo_small" },
	},
	CableOrigin = {
		offset = { 1885, 75 },
	},
}
