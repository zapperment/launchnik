format_version = "4.0"

-- Vocabulary follows CONTEXT.md. A selection is 0 for stop or 1..8 for the
-- launch button in that row.
--
-- Property tags, as used by Tags.h, for track t and row r, both from 1:
--   setup state:                      50
--   film strip frame of the setup button:  51
--   length of the switch interval:    52
--   film strip frame of the logo:     53
--   film strip frame of the launch labels: 54
--   film strip frame of the back button:   55
--   film strip frame of its label:         56
--   fill-in button, held down or not:      57
--   light of the fill-in button:           58
--   light of the forward button:           59
--   film strip frames of the fill-in button, its caption, the forward
--   button and its labels:                 70, 71, 72, 73
--   function:                              74
--   film strip frames of the clear button and its caption: 84, 85
--   film strip frames of the duplicate button and its caption: 86, 87
--   film strip frame of the setup button's caption: 88
--   record mode, on or off:                154
--   record state:                          155
--   duplicate:                             156
--   default quantisation and quantise setting: 157
--   film strip frame of the record button: 158
--   film strip frame of the function select button of function f (0 = stop,
--   1 = mute, 2 = solo):                   75 + f
--   film strip frame of its caption:       80 + f
--   film strip frame of the label of the scene button of row r: 60 + r
--   selection of track t:            100 + t
--   film strip frame of the labels of the row of CV output o: 140 + o
--   film strip frame of the transition diagrams: 150
--   shown clip of the big display:   151
--   show press, held down or not:    152
--   name of track t:                 400 + t
--   name of the scene of row r:      410 + r
--   record clip picked on track t:   420 + t
--   name of a launch button's clip:  4000 + 10 * t + r
--   name of CV output o of track t:  500 + 10 * t + o
--   CV mode of CV output o of track t:  200 + 10 * t + o
--   the same, for control surfaces:     300 + 10 * t + o
--   mute button of track t, held down or not: 110 + t
--   solo button of track t, held down or not: 120 + t
--   relaunch press of track t, held down or not: 130 + t
--   whether track t is live:         160 + t
--   pitch bend, mod wheel, channel aftertouch, sustain pedal, expression pedal
--     and foot switch of the keyboard: 170 to 175
--   keyboard control c, from 1:      180 + c
--   keyboard switch s, from 1:       190 + s
--   light of the function button:   1000 + 10 * t
--   light of a launch button:       1000 + 10 * t + r
--   light of the scene button of row r:      1090 + r
--   film strip frame of that light:          2090 + r
--   film strip frame of that light: 2000 + 10 * t
--   film strip frame of a light:    2000 + 10 * t + r
--   switches of a launch button's clip, whether it holds one, its colour
--   and one-bar pattern:            3000 + 10 * t + r
--   the same of the fill-in:        6000 + 10 * t + r
--   the same of the landing:        7000 + 10 * t + r
--   the same of the intro:          24000 + 10 * t + r
--   the same of the outro:          27000 + 10 * t + r
--   and for CV output o, from 1 for A to 6 for F, the settings of the clip,
--   of the fill-in, of the landing, of the intro and of the outro, each +
--   100 * t + 10 * r + o:           10000, 14000, 18000, 30000, 34000

local TRACK_COUNT = 8
local ROW_COUNT = 8
local PATTERN_COUNT = 8
local COLOUR_COUNT = 14

-- Each track has six CV outputs, A to F. A CV output emits a pattern, a
-- unipolar value or a bipolar value, chosen with a switch on the back panel;
-- unipolar and bipolar values are one of seven steps, and each has a
-- transition: off, A, B, C or D.
local OUTPUT_LETTERS = { "a", "b", "c", "d", "e", "f" }
local VALUE_COUNT = 7
local TRANSITION_COUNT = 5
-- Bipolar, unipolar, pattern, and for output A Rec'n'Run: the switch's
-- frames from the bottom up.
local CV_MODE_COUNT = 3
local CV_MODE_COUNT_A = 4
local CV_MODE_PATTERN = 2
local CV_MODE_UNIPOLAR = 1
-- A new clip's bipolar value is 0, in the middle.
local BIPOLAR_ZERO = 3
-- The four settings of a CV output, its pattern, unipolar value, bipolar
-- value and transition, are one number (see docs/adr/0008): the pattern, plus
-- 8 times the step of the unipolar value, plus 56 times the step of the bipolar
-- value, plus 392 times the transition, as CLauncher::PackOutputSettings has
-- it; the quarter steps of the two values lie above that, 16 times as many
-- numbers in all (see docs/adr/0010); whether there is no pattern lies above
-- that, twice as many numbers again (see docs/adr/0012).
-- Whether a clip, fill-in, landing, intro or outro is there, its colour, its
-- one-bar pattern and whether it has been set up before, as one number (see
-- docs/adr/0008).
local SWITCHES_COUNT = 2 * COLOUR_COUNT * 2 * 2
local QUARTER_STEP_COUNT = 4
local NO_PATTERN_COUNT = 2
local OUTPUT_SETTINGS_COUNT = PATTERN_COUNT * VALUE_COUNT * VALUE_COUNT * TRANSITION_COUNT * QUARTER_STEP_COUNT * QUARTER_STEP_COUNT * NO_PATTERN_COUNT
local function pack_output_settings(pattern, unipolar, bipolar, transition)
	return pattern + PATTERN_COUNT * (unipolar + VALUE_COUNT * (bipolar + VALUE_COUNT * transition))
end

-- Launch mode, clip picking, then clip editing, fill-in editing, landing
-- editing, intro editing and outro editing for each of the launch buttons,
-- then clear mode, then source picking, and destination picking for each
-- launch button and each scene, then quantise mode, then quantise setup,
-- then clear mode and duplicate mode once more, with patterns
local SETUP_COUNT = 8 + 7 * TRACK_COUNT * ROW_COUNT + 2 * ROW_COUNT

-- Unlit, then dim, vibrant and flashing for each colour
local LIGHT_COUNT = 1 + 3 * COLOUR_COUNT
-- A launch button's light as it is, then all of them once more for a clip that
-- is armed, and once more for one that is being recorded into
local LAUNCH_BUTTON_LIGHT_COUNT = 3 * LIGHT_COUNT
-- The frames of every button's film strip: unlit, then dim and vibrant for
-- each colour
local LIGHT_FRAME_COUNT = 1 + 2 * COLOUR_COUNT

-- Stop, mute and solo, numbered from 0, with the names used in properties:
-- the functions with a function select button. Live, the fourth function, is
-- chosen by clicking the button of the function already chosen, and shown by
-- none of them being lit.
local FUNCTIONS = { "stop", "mute", "solo" }
local FUNCTION_COUNT = #FUNCTIONS + 1

-- Immediate, one beat, half a bar, then 1, 2, 4, 8 and 16 bars
local LENGTH_COUNT = 8
local DEFAULT_LENGTH = 5

local selection_texts = { jbox.ui_text("text_stop") }
for row = 1, ROW_COUNT do
	table.insert(selection_texts, jbox.ui_text("text_clip" .. row))
end

local length_texts = {}
for length = 1, LENGTH_COUNT do
	table.insert(length_texts, jbox.ui_text("text_length" .. length))
end

local cv_mode_texts = {
	jbox.ui_text("text_cv_mode_bipolar"),
	jbox.ui_text("text_cv_mode_unipolar"),
	jbox.ui_text("text_cv_mode_pattern"),
}
local cv_mode_texts_a = {
	jbox.ui_text("text_cv_mode_bipolar"),
	jbox.ui_text("text_cv_mode_unipolar"),
	jbox.ui_text("text_cv_mode_pattern"),
	jbox.ui_text("text_cv_mode_rec_n_run"),
}

-- A track, clip, scene or CV output name: text the user types on the panel. Saved with
-- the song and in patches (see docs/adr/0003), not automatable and not a
-- Remote item. Empty stands for the default name, which the panel shows in
-- its place and which is never stored (see docs/adr/0007).
local function name_property(tag, text_key)
	return jbox.string{
		property_tag = tag,
		default = "",
		ui_name = jbox.ui_text(text_key),
	}
end

local function plain_number(max)
	return jbox.ui_linear({ min = 0, max = max, units = { { decimals = 0 } } })
end

-- Red, orange, yellow, green, cyan, blue, purple and pink: the colour a clip
-- has until another one is chosen, by track. Colours count from 0.
local DEFAULT_COLOURS = { 1, 2, 3, 5, 7, 9, 11, 13 }

local document_properties = {}
local rt_properties = {}
remote_implementation_chart = {}

local function add_remote_item(property, internal_name)
	remote_implementation_chart["/custom_properties/" .. property] = {
		internal_name = internal_name,
		short_ui_name = jbox.ui_text("text_" .. property .. "_short"),
		shortest_ui_name = jbox.ui_text("text_" .. property .. "_shortest"),
	}
end

-- Reason only offers automation for properties that have a number in the MIDI
-- CC chart. Numbers from 256 upwards enable automation without responding to
-- any MIDI CC, so nothing a Launchpad sends can reach a selection by accident.
-- Only the selections, the fill-in button, the mute and solo buttons, the
-- relaunch presses and whether a track is live are automatable; clips, CV
-- modes, the setup state, the function and the keyboard's controls and
-- switches are not.
local FIRST_SELECTION_MIDI_CC = 256
local FILL_IN_MIDI_CC = FIRST_SELECTION_MIDI_CC + TRACK_COUNT
local FIRST_MUTE_MIDI_CC = FILL_IN_MIDI_CC + 1
local FIRST_SOLO_MIDI_CC = FIRST_MUTE_MIDI_CC + TRACK_COUNT
local FIRST_RELAUNCH_MIDI_CC = FIRST_SOLO_MIDI_CC + TRACK_COUNT
local FIRST_LIVE_MIDI_CC = FIRST_RELAUNCH_MIDI_CC + TRACK_COUNT
local midi_cc_chart = {}

-- 0 = launch mode, 1 = clip picking, 2..65 = clip editing, 66..129 = fill-in
-- editing, 130..193 = landing editing, 194..257 = intro editing and
-- 258..321 = outro editing for one launch button, 322 = clear mode, 323 =
-- source picking, 324..387 = destination picking for one launch button and
-- 388..395 for one scene as the source, 396 = quantise mode, 397 = quantise
-- setup, then clear mode and duplicate mode with patterns: 398 = clear mode,
-- 399 = source picking, 400..463 = destination picking for one launch button
-- and 464..471 for one scene as the source
-- (docs/adr/0023). Written by
-- the panel and by control surfaces, read by the realtime code (see
-- docs/adr/0002). Not saved: a song opens in launch mode.
document_properties.setup = jbox.number{
	property_tag = 50,
	default = 0,
	steps = SETUP_COUNT,
	persistence = "none",
	ui_name = jbox.ui_text("text_setup"),
	ui_type = plain_number(SETUP_COUNT - 1),
}
add_remote_item("setup", "Setup")

-- The length of the switch interval: 0 = immediate, 1 = one beat, 2 = half a
-- bar, 3..7 = 1, 2, 4, 8 and 16 bars. Saved with the song and in patches (see
-- docs/adr/0003), but not automatable.
document_properties.switch_interval = jbox.number{
	property_tag = 52,
	default = DEFAULT_LENGTH,
	steps = LENGTH_COUNT,
	ui_name = jbox.ui_text("text_switch_interval"),
	ui_type = jbox.ui_selector(length_texts),
}
add_remote_item("switch_interval", "Switch Interval")

-- 1 while the fill-in button is held down. The realtime code triggers a fill-in
-- when it goes down; that is also what automation records and plays back. Not
-- saved, so that a song never opens with the button held.
document_properties.fill_in = jbox.boolean{
	property_tag = 57,
	default = false,
	persistence = "none",
	ui_name = jbox.ui_text("text_fill_in"),
	ui_type = jbox.ui_selector{ jbox.ui_text("text_released"), jbox.ui_text("text_pressed") },
}
midi_cc_chart[FILL_IN_MIDI_CC] = "/custom_properties/fill_in"
add_remote_item("fill_in", "Fill-In")

-- What the function buttons do: 0 = stop, 1 = mute, 2 = solo, 3 = live. Written by the
-- panel and by control surfaces, which look it up to tell what a press of a
-- function button means. Not saved, so that a song opens with live, and not
-- automatable: automation records the mute and solo presses themselves (see
-- docs/adr/0005).
document_properties.selected_function = jbox.number{
	property_tag = 74,
	default = FUNCTION_COUNT - 1,
	steps = FUNCTION_COUNT,
	persistence = "none",
	ui_name = jbox.ui_text("text_selected_function"),
	ui_type = jbox.ui_selector{ jbox.ui_text("text_stop"), jbox.ui_text("text_mute"), jbox.ui_text("text_solo"), jbox.ui_text("text_live") },
}
add_remote_item("selected_function", "Function")

-- The frames the front panel shows of the function select buttons, computed
-- by the realtime code. Their captions are in setup_labels.
for index, name in ipairs(FUNCTIONS) do
	rt_properties["function_select_" .. name .. "_light_frame"] = jbox.number{
		property_tag = 75 + index - 1,
		default = 0,
		steps = LIGHT_FRAME_COUNT,
		ui_name = jbox.ui_text("text_function_select_" .. name),
		ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
	}
end

-- What the keyboard assigned to Launchnik plays, passed on through the live
-- outputs of every live track (see "Keyboard" in CONTEXT.md). Notes arrive in
-- /note_states. Pitch bend, mod wheel, channel aftertouch, the sustain pedal and
-- the expression pedal are the host's performance properties; the foot switch
-- and the keyboard controls and switches are Remote items, which the user maps
-- to the keyboard's control changes 68, 71 to 78 and 89 to 96 in its Remote
-- map. The host adds Remote items for its performance properties by itself, and
-- they need no mapping for Launchnik. None of them is saved or automatable.
document_properties.keyboard_pitch_bend = jbox.performance_pitchbend{ property_tag = 170 }
document_properties.keyboard_mod_wheel = jbox.performance_modwheel{ property_tag = 171 }
document_properties.keyboard_aftertouch = jbox.performance_aftertouch{ property_tag = 172 }
document_properties.keyboard_sustain = jbox.performance_sustainpedal{ property_tag = 173 }
document_properties.keyboard_expression = jbox.performance_expression{ property_tag = 174 }
document_properties.keyboard_foot_switch = jbox.boolean{
	property_tag = 175,
	default = false,
	persistence = "none",
	ui_name = jbox.ui_text("text_keyboard_foot_switch"),
	ui_type = jbox.ui_selector{ jbox.ui_text("text_off"), jbox.ui_text("text_on") },
}
add_remote_item("keyboard_foot_switch", "Foot Switch")
for index = 1, 8 do
	local control = "keyboard_control" .. index
	document_properties[control] = jbox.number{
		property_tag = 180 + index,
		default = 0,
		steps = 128,
		persistence = "none",
		ui_name = jbox.ui_text("text_" .. control),
		ui_type = plain_number(127),
	}
	add_remote_item(control, "Control " .. index)
	local switch = "keyboard_switch" .. index
	document_properties[switch] = jbox.boolean{
		property_tag = 190 + index,
		default = false,
		persistence = "none",
		ui_name = jbox.ui_text("text_" .. switch),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off"), jbox.ui_text("text_on") },
	}
	add_remote_item(switch, "Switch " .. index)
end

-- What the fill-in button and the forward button show, for control surfaces,
-- encoded like the light of a launch button: dim white (1) or vibrant orange
-- (8) for the fill-in button, unlit (0), vibrant orange (8), vibrant blue
-- (29), vibrant pink (41) or vibrant turquoise (20) for the forward button.
-- Computed by the realtime code.
rt_properties.fill_in_light = jbox.number{
	property_tag = 58,
	default = 0,
	steps = LIGHT_COUNT,
	ui_name = jbox.ui_text("text_fill_in_light"),
	ui_type = plain_number(LIGHT_COUNT - 1),
}
add_remote_item("fill_in_light", "Fill-In Light")

rt_properties.forward_light = jbox.number{
	property_tag = 59,
	default = 0,
	steps = LIGHT_COUNT,
	ui_name = jbox.ui_text("text_forward_light"),
	ui_type = plain_number(LIGHT_COUNT - 1),
}
add_remote_item("forward_light", "Forward Light")

-- The frames the front panel shows of the two buttons. Their labels are in
-- setup_labels.
rt_properties.fill_in_light_frame = jbox.number{
	property_tag = 70,
	default = 0,
	steps = LIGHT_FRAME_COUNT,
	ui_name = jbox.ui_text("text_fill_in_light"),
	ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
}

rt_properties.forward_light_frame = jbox.number{
	property_tag = 72,
	default = 0,
	steps = LIGHT_FRAME_COUNT,
	ui_name = jbox.ui_text("text_forward_light"),
	ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
}


-- The frame the front panel shows of the clear button, the duplicate button,
-- the quantise button and their captions, computed by the realtime code: 0 =
-- launch mode, 1 = setup mode, where all three are dark, 2 =
-- clear mode, 3 = duplicate mode, 4 = quantise mode, 5 = quantise setup, 6 =
-- clip picking with the quantise button lit, 7 = launch mode with it dark (see
-- CLauncher::GetSideButtonsFrame). Not a Remote item: a codec can tell it
-- from the setup state.
--
-- One property for the six widgets, not one for each: Recon refuses to
-- create a device with more properties than Launchnik had in 1.0.0d42, with
-- an error about the default of a stepped number at an unrelated line (seen
-- on 2026-12-04, far below the documented limit of 10,000). Mind the count
-- before adding a property.
rt_properties.side_buttons_frame = jbox.number{
	property_tag = 84,
	default = 0,
	steps = 8,
	ui_name = jbox.ui_text("text_side_buttons_frame"),
	ui_type = plain_number(7),
}

-- Whether record mode is on (docs/adr/0024): launching a clip on a live track
-- then records into it. Written by the panel and by control surfaces; not
-- saved, so that a song opens with it off, and not automatable.
document_properties.record_mode = jbox.boolean{
	property_tag = 154,
	default = false,
	persistence = "none",
	ui_name = jbox.ui_text("text_record_mode"),
	ui_type = jbox.ui_selector{ jbox.ui_text("text_off"), jbox.ui_text("text_on") },
}
add_remote_item("record_mode", "Record Mode")

-- The last duplicate, which tells the realtime code to send the duplicate
-- message to Launchnik Rec'n'Run (see CLauncher::SetDuplicate): 0 = none,
-- otherwise 1 + 652 times a count, 0..2, that each duplicate moves on by
-- one, plus 64 times the track of a launch button that was copied (0..7),
-- or 8 for a scene, plus 8 times the source's row (0..7), plus the
-- destination's (0..7). Undo takes the count back, which the realtime code
-- ignores, so that it never copies again what was copied before. The same
-- row as source and destination stands for a clear in clear mode, which
-- tells the realtime code to send the clear message instead (docs/adr/0017).
-- Above those 576 lie the quantises of quantise mode: 576 plus 8 times the
-- track of a launch button (0..7), or 8 for a scene, plus the row (0..7),
-- which tell the realtime code to send the quantise message (docs/adr/0018);
-- above those 648 lies 648 itself, a double-click on the clear button, which
-- tells it to send the undo message (docs/adr/0020); above that, 649 and
-- 650, a press of the record button or the quantise button that could not
-- do what it does, which tells it to show an alert box (docs/adr/0021);
-- and 651, a double-click on the quantise button, which tells it to send
-- the bake message (docs/adr/0022); above that, 652..1227, the duplicates
-- and clears with patterns, laid out as 0..575, and 1228..1230, a pick
-- refused for want of a Rec'n'Run pattern in quantise mode, and in clear
-- mode and duplicate mode with patterns, which tells it to show an alert box
-- (docs/adr/0023); so the count goes in steps of 1231.
-- Written by the panel and by control surfaces with every duplicate, clear,
-- quantise, double-click on the clear or quantise button and refused press;
-- not saved and not automatable.
local DUPLICATE_VALUES = 18 * ROW_COUNT * ROW_COUNT + 9 * ROW_COUNT + 7
document_properties.duplicate = jbox.number{
	property_tag = 156,
	default = 0,
	steps = 1 + 3 * DUPLICATE_VALUES,
	persistence = "none",
	ui_name = jbox.ui_text("text_duplicate"),
	ui_type = plain_number(3 * DUPLICATE_VALUES),
}
add_remote_item("duplicate", "Duplicate")

-- The default quantisation and the quantise setting, set in quantise setup,
-- as one number (docs/adr/0019): the setting (0 = OFF, 1 = ON, 2 = AUTO),
-- plus 3 times the grid (0..5 = 1/32, 1/16, 1/8, 1/4, 1/2, 1 bar), plus 18
-- if triplets are on, plus 36 if shuffle is on, plus 72 times the shuffle
-- amount (0..5 = 53%, 56%, 60%, 65%, 70%, 75%). A new device has ON, 1/16,
-- no triplets, shuffle off and 56%. Written by the panel and by control
-- surfaces, read by the realtime code, which sends it to Launchnik
-- Rec'n'Run with the quantisation message. Saved with the song and in
-- patches, but not automatable. The quantise button is the widget of its
-- Remote item.
local QUANTISATION_COUNT = 3 * 6 * 2 * 2 * 6
document_properties.quantisation = jbox.number{
	property_tag = 157,
	default = 1 + 3 * 1 + 72 * 1,
	steps = QUANTISATION_COUNT,
	ui_name = jbox.ui_text("text_quantisation"),
	ui_type = plain_number(QUANTISATION_COUNT - 1),
}
add_remote_item("quantisation", "Quantisation")

-- What the record button shows, computed by the realtime code, for the panel
-- and control surfaces: 0 = inactive, the length is shorter than a bar, so
-- that a press does nothing, 1 = record mode is off, 2 = it is on, 3 = a
-- track is recording, whether or not it is on (see CLauncher::ERecordState).
rt_properties.record_state = jbox.number{
	property_tag = 155,
	default = 0,
	steps = 4,
	ui_name = jbox.ui_text("text_record_state"),
	ui_type = plain_number(3),
}
add_remote_item("record_state", "Record State")

-- The frame the front panel shows of the record button, which flashes while
-- a track is recording. Not a Remote item: a codec has record_state.
rt_properties.record_light_frame = jbox.number{
	property_tag = 158,
	default = 0,
	steps = LIGHT_FRAME_COUNT,
	ui_name = jbox.ui_text("text_record_light_frame"),
	ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
}

-- The frame the front panel shows of the setup button, computed by the
-- realtime code. The button is dim white in launch mode, dark in clear mode
-- and duplicate mode, and in setup mode vibrant in the mode colour of the
-- step; its caption is in setup_labels. Not a Remote item: a codec can tell
-- it from the setup state.
rt_properties.setup_light_frame = jbox.number{
	property_tag = 51,
	default = 0,
	steps = LIGHT_FRAME_COUNT,
	ui_name = jbox.ui_text("text_setup"),
	ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
}

-- The labels and the logo, computed by the realtime code. The logo shows the
-- mode colour; its film strip holds one frame for each colour, in their
-- order. The labels of the launch buttons are lit only in
-- clip editing, in yellow, in fill-in editing, in orange, in landing
-- editing, in blue, in intro editing, in pink, and in outro editing, in
-- turquoise: 0 = unlit, then SET/CLEAR and all in yellow (1, 2), orange (3,
-- 4), blue (5, 6), pink (7, 8) and turquoise (9, 10); the colours and
-- patterns only while the picked launch button holds a clip, or in fill-in
-- editing a fill-in, and so on. A scene button's label is 0 = unlit, 1 =
-- white, 2 = green.
rt_properties.logo_frame = jbox.number{
	property_tag = 53,
	default = 0,
	steps = COLOUR_COUNT,
	ui_name = jbox.ui_text("text_logo"),
	ui_type = plain_number(COLOUR_COUNT - 1),
}

rt_properties.launch_labels_frame = jbox.number{
	property_tag = 54,
	default = 0,
	steps = 98,
	ui_name = jbox.ui_text("text_launch_labels"),
	ui_type = plain_number(97),
}

-- The back button's frame, computed by the realtime code: dark in launch
-- mode, vibrant white in clip picking, clear mode and duplicate mode, vibrant
-- green in clip editing, vibrant yellow in fill-in editing, vibrant orange in
-- landing editing, vibrant blue in intro editing, vibrant pink in outro
-- editing. Not a Remote item: a codec can tell it from the setup state.
rt_properties.back_button_frame = jbox.number{
	property_tag = 55,
	default = 0,
	steps = LIGHT_FRAME_COUNT,
	ui_name = jbox.ui_text("text_back_button"),
	ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
}

-- When the back button went down on the front panel, so that letting it go
-- can tell a hold from a click (see CPress::IsHold): milliseconds of the
-- system clock, wrapped round at its number of steps. Owned by the panel, so
-- it is neither saved nor part of the undo history, and not a Remote item.
local gui_properties = {}
-- Which name field is open (0 none, 1 the front panel's, 2 the back
-- panel's), which name is selected, numbered as in Names.h, and what the back
-- panel's name field holds, which is written to the selected name on the next
-- click on the back panel's names (see docs/adr/0015). Owned by the panel, so
-- selecting a name and typing in the back panel's field make no step of the
-- undo history.
gui_properties.name_field = jbox.number{
	property_tag = 90,
	default = 0,
	steps = 3,
	ui_name = jbox.ui_text("text_name_field"),
	ui_type = plain_number(2),
}
gui_properties.name_entry = jbox.string{
	property_tag = 92,
	default = "",
	ui_name = jbox.ui_text("text_name_entry"),
}
gui_properties.name_selected = jbox.number{
	property_tag = 91,
	default = 0,
	steps = 8 + 64 + 8 + 48,
	ui_name = jbox.ui_text("text_name_selected"),
	ui_type = plain_number(8 + 64 + 8 + 48 - 1),
}
gui_properties.back_pressed_at = jbox.number{
	property_tag = 89,
	default = 0,
	steps = 4194304,
	ui_name = jbox.ui_text("text_back_pressed_at"),
	ui_type = plain_number(4194303),
}

-- The labels of the rows of the CV outputs, lit only in clip editing,
-- fill-in editing, landing editing, intro editing and outro editing of what
-- there is to edit: 0 = unlit, then in yellow, orange, blue, pink and
-- turquoise each 1 = the patterns, 2..6 = the unipolar values with
-- transition off, A, B, C or D, 7..11 = the bipolar values with transition
-- off, A, B, C or D. Computed by the realtime code from the CV mode of the
-- picked track's output.
local EDITING_COLOUR_COUNT = 5
local OUTPUT_LABELS_FRAME_COUNT = 1 + EDITING_COLOUR_COUNT * (1 + 2 * TRANSITION_COUNT)
for output, letter in ipairs(OUTPUT_LETTERS) do
	rt_properties["output_" .. letter .. "_labels_frame"] = jbox.number{
		property_tag = 140 + output,
		default = 0,
		steps = OUTPUT_LABELS_FRAME_COUNT,
		ui_name = jbox.ui_text("text_output_" .. letter .. "_labels"),
		ui_type = plain_number(OUTPUT_LABELS_FRAME_COUNT - 1),
	}
end

-- The five sets of transition diagrams, lit like the labels of the CV
-- outputs: 0 = all grey, 1 = TRANSITION in yellow, 2 = FILL-IN in orange, 3
-- = LANDING in blue, 4 = INTRO in pink, 5 = OUTRO in turquoise.
rt_properties.transition_diagrams_frame = jbox.number{
	property_tag = 150,
	default = 0,
	steps = 1 + EDITING_COLOUR_COUNT,
	ui_name = jbox.ui_text("text_transition_diagrams"),
	ui_type = plain_number(EDITING_COLOUR_COUNT),
}

-- The shown clip of the big display: 0 for none, otherwise 1 to 64 for a
-- launch button, counted down each track in turn (the button index of
-- Launcher.h plus one).
rt_properties.shown_clip = jbox.number{
	property_tag = 151,
	default = 0,
	steps = 1 + TRACK_COUNT * ROW_COUNT,
	ui_name = jbox.ui_text("text_shown_clip"),
	ui_type = plain_number(TRACK_COUNT * ROW_COUNT),
}

-- A show press: the number of the launch button, 1 to 64 as for the shown
-- clip, while a click on it with the shift key, or a press of its pad with a
-- control surface's Shift button, is held down, and 0 once it is let go. In
-- launch mode the realtime code makes the clip of that launch button the
-- shown clip when it goes down, as it does for a launch. Not saved and not
-- automatable.
document_properties.show = jbox.number{
	property_tag = 152,
	default = 0,
	steps = 1 + TRACK_COUNT * ROW_COUNT,
	persistence = "none",
	ui_name = jbox.ui_text("text_show"),
	ui_type = plain_number(TRACK_COUNT * ROW_COUNT),
}
add_remote_item("show", "Show Clip")

-- What the big display shows besides names, as the bytes that
-- CBigDisplay::Encode makes (see docs/adr/0009): for each of the six CV
-- outputs of the shown clip's track, 21 for its value table and 117 for its
-- output graph, then one for the alert box's message. A realtime string has
-- no tag.
rt_properties.big_display = jbox.string{
	max_size = 6 * (21 + 117) + 1,
}

-- Goes up by one, round from 255 to 0, whenever any track, clip, scene or CV
-- output name changes, so that the displays of the names, which read the
-- names themselves instead of listing them, draw again (see docs/adr/0015).
rt_properties.name_changes = jbox.number{
	property_tag = 153,
	default = 0,
	steps = 256,
	ui_name = jbox.ui_text("text_name_changes"),
	ui_type = plain_number(255),
}

-- The colour of each word of the setup labels and captions: the labels of
-- the scene buttons, the lines beside the back button and the forward button,
-- and the captions of the side buttons, the function select buttons and the
-- setup button, as the letters CLabels::EncodeSetup makes, one for each word
-- (see docs/adr/0016). One string instead of a number for each label, so
-- that the display drawing them, which covers most of the panel, lists only
-- one value. A realtime string has no tag.
rt_properties.setup_labels = jbox.string{
	max_size = 27,
}

for track = 1, TRACK_COUNT do
	-- What the user last chose on the track. Saved with the song, automatable,
	-- but not part of a patch (see docs/adr/0003).
	local selection = "track" .. track .. "_selection"
	document_properties[selection] = jbox.number{
		property_tag = 100 + track,
		default = 0,
		steps = ROW_COUNT + 1,
		persistence = "song",
		ui_name = jbox.ui_text("text_" .. selection),
		ui_type = jbox.ui_selector(selection_texts),
	}
	midi_cc_chart[FIRST_SELECTION_MIDI_CC + track - 1] = "/custom_properties/" .. selection
	add_remote_item(selection, "Track " .. track .. " Selection")

	-- The CV mode of each CV output, set with the switch beside it on the back
	-- panel. Saved with the song and in patches, but not automatable, and not
	-- changed from control surfaces: the host requires a Remote item to have a
	-- widget on the front panel, and the switch is on the back. A copy written
	-- by the realtime code is an output-only Remote item instead, so that a
	-- codec can tell what a press in clip editing means.
	for output, letter in ipairs(OUTPUT_LETTERS) do
		local cv_mode = "track" .. track .. "_cv_mode_" .. letter
		local default = output == 1 and CV_MODE_PATTERN or CV_MODE_UNIPOLAR
		local mode_count = output == 1 and CV_MODE_COUNT_A or CV_MODE_COUNT
		local mode_texts = output == 1 and cv_mode_texts_a or cv_mode_texts
		document_properties[cv_mode] = jbox.number{
			property_tag = 200 + 10 * track + output,
			default = default,
			steps = mode_count,
			ui_name = jbox.ui_text("text_" .. cv_mode),
			ui_type = jbox.ui_selector(mode_texts),
		}
		local copy = "track" .. track .. "_output_" .. letter .. "_cv_mode"
		rt_properties[copy] = jbox.number{
			property_tag = 300 + 10 * track + output,
			default = default,
			steps = mode_count,
			ui_name = jbox.ui_text("text_" .. copy),
			ui_type = jbox.ui_selector(mode_texts),
		}
		add_remote_item(copy, "Track " .. track .. " Output " .. string.upper(letter) .. " CV Mode")

		local output_name = "track" .. track .. "_output_" .. letter .. "_name"
		document_properties[output_name] = name_property(500 + 10 * track + output, "text_" .. output_name)
	end

	local track_name = "track" .. track .. "_name"
	document_properties[track_name] = name_property(400 + track, "text_" .. track_name)

	-- 1 while the track's mute or solo button is held down. The realtime code
	-- switches the track's mute or solo when it goes down; that is also what
	-- automation records and plays back. Not saved, so that a song never opens
	-- with a button held (see docs/adr/0005).
	for index, name in ipairs({ "mute", "solo" }) do
		local press = "track" .. track .. "_" .. name
		document_properties[press] = jbox.boolean{
			property_tag = 100 + 10 * index + track,
			default = false,
			persistence = "none",
			ui_name = jbox.ui_text("text_" .. press),
			ui_type = jbox.ui_selector{ jbox.ui_text("text_released"), jbox.ui_text("text_pressed") },
		}
		local first_midi_cc = name == "mute" and FIRST_MUTE_MIDI_CC or FIRST_SOLO_MIDI_CC
		midi_cc_chart[first_midi_cc + track - 1] = "/custom_properties/" .. press
		add_remote_item(press, "Track " .. track .. " " .. (name == "mute" and "Mute" or "Solo"))
	end

	-- Whether the track is live: it passes on what the keyboard plays through
	-- its live outputs. A state, not a press (see docs/adr/0013): saved with
	-- the song but not in patches, automatable, and written by the panel and
	-- by control surfaces.
	local live = "track" .. track .. "_live"
	document_properties[live] = jbox.boolean{
		property_tag = 160 + track,
		default = false,
		persistence = "song",
		ui_name = jbox.ui_text("text_" .. live),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_off"), jbox.ui_text("text_on") },
	}
	midi_cc_chart[FIRST_LIVE_MIDI_CC + track - 1] = "/custom_properties/" .. live
	add_remote_item(live, "Track " .. track .. " Live")

	-- 1 while a launch on the track is held down: every launch in launch mode
	-- holds it, and the realtime code relaunches the active clip when it is
	-- the one launched, so that it lands at the next switch point. Recorded
	-- and played back by automation like the mute and solo presses; not saved.
	local relaunch = "track" .. track .. "_relaunch"
	document_properties[relaunch] = jbox.boolean{
		property_tag = 130 + track,
		default = false,
		persistence = "none",
		ui_name = jbox.ui_text("text_" .. relaunch),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_released"), jbox.ui_text("text_pressed") },
	}
	midi_cc_chart[FIRST_RELAUNCH_MIDI_CC + track - 1] = "/custom_properties/" .. relaunch
	add_remote_item(relaunch, "Track " .. track .. " Relaunch")

	-- The record clip picked on the track in record mode: 0 = none, otherwise
	-- the row (1..8), plus 8 times a count, 0..2, that each pick moves on by
	-- one, so that picking the same launch button again is a change (see
	-- CLauncher::SetRecordPick). One property for each track, so that picks on
	-- several tracks at once all arrive. Written by the panel and by control
	-- surfaces; not saved and not automatable.
	local record = "track" .. track .. "_record"
	document_properties[record] = jbox.number{
		property_tag = 420 + track,
		default = 0,
		steps = 1 + 3 * ROW_COUNT,
		persistence = "none",
		ui_name = jbox.ui_text("text_" .. record),
		ui_type = plain_number(3 * ROW_COUNT),
	}
	add_remote_item(record, "Track " .. track .. " Record")

	-- What the function button shows, for control surfaces, in the colour of
	-- the function: 0 = unlit, 1 = dim, 2 = vibrant, 3 = flashing. In stop
	-- function: unlit (the track has no clips), dim (stopped), vibrant (a clip
	-- is active), flashing (about to stop). In mute function vibrant, dim while
	-- muted; in solo function dim, vibrant while soloed; unlit without clips.
	-- In live function dim, vibrant while live, also without clips; while
	-- recording flashing, in red, and 4 = live in record mode, vibrant red.
	-- Computed by the realtime code.
	local function_button = "track" .. track .. "_function"
	rt_properties[function_button .. "_light"] = jbox.number{
		property_tag = 1000 + 10 * track,
		default = 0,
		steps = 5,
		ui_name = jbox.ui_text("text_" .. function_button),
		ui_type = jbox.ui_selector{ jbox.ui_text("text_unlit"), jbox.ui_text("text_dim"), jbox.ui_text("text_vibrant"), jbox.ui_text("text_flashing"), jbox.ui_text("text_record_mode") },
	}
	add_remote_item(function_button .. "_light", "Track " .. track .. " Function Light")

	-- The frame of the function buttons' film strip the front panel shows
	-- right now.
	rt_properties[function_button .. "_light_frame"] = jbox.number{
		property_tag = 2000 + 10 * track,
		default = 0,
		steps = LIGHT_FRAME_COUNT,
		ui_name = jbox.ui_text("text_" .. function_button),
		ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
	}

	for row = 1, ROW_COUNT do
		local clip = "track" .. track .. "_clip" .. row
		local remote_name = "Track " .. track .. " Clip " .. row

		-- What the launch button holds. Its settings, fill-in, landing, intro
		-- and outro are kept while it is empty, so that a clip comes back as
		-- it was. All of them make up a patch.
		--
		-- Of each, whether it is there, its colour, its one-bar pattern and
		-- whether it has been set up before are one number (see
		-- docs/adr/0008): 1 if it is there, plus 2 times the colour, plus 28
		-- if one-bar pattern is on, plus 56 if it has been set up; a clip's
		-- one-bar pattern is always off, and whether it has been set up means
		-- nothing. While on, a fill-in's and an intro's patterns play in the
		-- last bar before the switch point only, a landing's and an outro's
		-- for their first bar only. A fill-in, landing, intro or outro that
		-- is switched on for the first time is a copy of its clip's values,
		-- with every transition off, in white: whoever sets one up writes all
		-- of them (see Press.h), so their defaults only matter for one set up
		-- some other way. Switched off and on again, it keeps its settings.
		local switch_kinds = {
			{ "", "", 3000, DEFAULT_COLOURS[track] },
			{ "_fill_in", " Fill-In", 6000, 0 },
			{ "_landing", " Landing", 7000, 0 },
			{ "_intro", " Intro", 24000, 0 },
			{ "_outro", " Outro", 27000, 0 },
		}
		for _, kind in ipairs(switch_kinds) do
			local property = clip .. kind[1] .. "_switches"
			document_properties[property] = jbox.number{
				property_tag = kind[3] + 10 * track + row,
				default = 2 * kind[4],
				steps = SWITCHES_COUNT,
				ui_name = jbox.ui_text("text_" .. property),
				ui_type = plain_number(SWITCHES_COUNT - 1),
			}
			add_remote_item(property, remote_name .. kind[2] .. " Switches")
		end

		-- The clip name belongs to the launch button and is kept while it is
		-- empty, like the clip's settings.
		document_properties[clip .. "_name"] = name_property(4000 + 10 * track + row, "text_" .. clip .. "_name")

		-- For each CV output, the settings of the clip, of its fill-in, of its
		-- landing, of its intro and of its outro, a pattern, a unipolar value,
		-- a bipolar value and a transition (see docs/adr/0006), all four in
		-- one property (see docs/adr/0008). A new clip plays the pattern of
		-- its row, at unipolar and bipolar 0, with every transition off. The
		-- tags of the intro's and the outro's start at 30000, after the
		-- one-bar pattern switches.
		local remote_kinds = { [""] = "", ["_fill_in"] = " Fill-In", ["_landing"] = " Landing", ["_intro"] = " Intro", ["_outro"] = " Outro" }
		local kind_bases = { 10000, 14000, 18000, 30000, 34000 }
		for kind_index, kind in ipairs({ "", "_fill_in", "_landing", "_intro", "_outro" }) do
			for output, letter in ipairs(OUTPUT_LETTERS) do
				local property = clip .. kind .. "_" .. letter
				document_properties[property] = jbox.number{
					property_tag = kind_bases[kind_index] + 100 * track + 10 * row + output,
					default = pack_output_settings(row - 1, 0, BIPOLAR_ZERO, 0),
					steps = OUTPUT_SETTINGS_COUNT,
					ui_name = jbox.ui_text("text_" .. property),
					ui_type = plain_number(OUTPUT_SETTINGS_COUNT - 1),
				}
				add_remote_item(property, remote_name .. remote_kinds[kind] .. " Output " .. string.upper(letter))
			end
		end

		-- What the launch button shows, for control surfaces: 0 = unlit, then
		-- dim, vibrant and flashing for each colour. Flashing is one steady value.
		-- Plus LIGHT_COUNT while its clip is armed, and twice that while it is
		-- being recorded into.
		rt_properties[clip .. "_light"] = jbox.number{
			property_tag = 1000 + 10 * track + row,
			default = 0,
			steps = LAUNCH_BUTTON_LIGHT_COUNT,
			ui_name = jbox.ui_text("text_" .. clip .. "_light"),
			ui_type = plain_number(LAUNCH_BUTTON_LIGHT_COUNT - 1),
		}
		add_remote_item(clip .. "_light", remote_name .. " Light")

		-- The frame of the film strip the front panel shows right now.
		rt_properties[clip .. "_light_frame"] = jbox.number{
			property_tag = 2000 + 10 * track + row,
			default = 0,
			steps = LIGHT_FRAME_COUNT,
			ui_name = jbox.ui_text("text_" .. clip .. "_light"),
			ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
		}
	end
end

for scene = 1, ROW_COUNT do
	local scene_name = "scene" .. scene .. "_name"
	document_properties[scene_name] = name_property(410 + scene, "text_" .. scene_name)

	-- What the scene button shows as its part of the interval meter, for
	-- control surfaces; encoded like the light of a launch button. A scene
	-- button has no property for presses: a press writes the selection of
	-- every track (see docs/adr/0004).
	local light = "scene" .. scene .. "_light"
	rt_properties[light] = jbox.number{
		property_tag = 1090 + scene,
		default = 0,
		steps = LIGHT_COUNT,
		ui_name = jbox.ui_text("text_" .. light),
		ui_type = plain_number(LIGHT_COUNT - 1),
	}
	add_remote_item(light, "Scene " .. scene .. " Light")

	-- The frame of the scene buttons' film strip the front panel shows right
	-- now.
	rt_properties[light .. "_frame"] = jbox.number{
		property_tag = 2090 + scene,
		default = 0,
		steps = LIGHT_FRAME_COUNT,
		ui_name = jbox.ui_text("text_" .. light),
		ui_type = plain_number(LIGHT_FRAME_COUNT - 1),
	}
end

custom_properties = jbox.property_set{
	document_owner = {
		properties = document_properties
	},
	rt_owner = {
		properties = rt_properties
	},
	gui_owner = {
		properties = gui_properties
	},
	rtc_owner = {
		properties = {
			instance = jbox.native_object{},
		}
	},
}

midi_implementation_chart = {
	midi_cc_chart = midi_cc_chart
}

cv_outputs = {}
for track = 1, TRACK_COUNT do
	for _, letter in ipairs(OUTPUT_LETTERS) do
		cv_outputs["track" .. track .. "_" .. letter] = jbox.cv_output{
			ui_name = jbox.ui_text("text_cv_out_track" .. track .. "_" .. letter)
		}
	end
	-- The live outputs: gate and note in Poly CV, control in Launchnik's own
	-- extension of it (see docs/adr/0014).
	for _, kind in ipairs({ "gate", "note", "control" }) do
		cv_outputs["track" .. track .. "_live_" .. kind] = jbox.cv_output{
			ui_name = jbox.ui_text("text_live_" .. kind .. "_out_track" .. track)
		}
	end
end
