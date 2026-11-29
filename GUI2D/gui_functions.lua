-- Written by tools/make-gui-functions.py; change that instead.
--
-- Whether the text widget of a name on the front panel is shown, empty or
-- not (see docs/adr/0015). values[1] is the setup state (0 = launch mode,
-- 1 = clip picking, 2 + i clip editing, 66 + i fill-in editing, 130 + i
-- landing editing, 194 + i intro editing and 258 + i outro editing of launch
-- button i, counted from 0 down track 1 first, 322 = clear mode, 323 and
-- above duplicate mode). CNameDefaults::IsShown follows the same rules.

-- Scene names are shown in launch mode, clear mode and duplicate mode only,
-- since in clip picking the scene buttons stand for lengths.
function is_name_shown_in_launch_mode(values)
	return values[1] == 0 or values[1] >= 322
end

-- Track names: also in the editing of a launch button of the track.
function is_track1_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 0 and (values[1] - 2) % 64 <= 7) end
function is_track2_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 8 and (values[1] - 2) % 64 <= 15) end
function is_track3_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 16 and (values[1] - 2) % 64 <= 23) end
function is_track4_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 24 and (values[1] - 2) % 64 <= 31) end
function is_track5_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 32 and (values[1] - 2) % 64 <= 39) end
function is_track6_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 40 and (values[1] - 2) % 64 <= 47) end
function is_track7_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 48 and (values[1] - 2) % 64 <= 55) end
function is_track8_name_shown(values) return values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= 56 and (values[1] - 2) % 64 <= 63) end

-- Clip names above their launch buttons: not in the editing steps.
function is_track1_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track1_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track1_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track1_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track1_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track1_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track1_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track1_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track2_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track3_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track4_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track5_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track6_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track7_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip1_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip2_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip3_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip4_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip5_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip6_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip7_name_shown(values) return values[1] <= 1 or values[1] >= 322 end
function is_track8_clip8_name_shown(values) return values[1] <= 1 or values[1] >= 322 end

-- Clip names above the first launch button of their track: in the editing
-- of their launch button.
function is_track1_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 0 end
function is_track1_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 1 end
function is_track1_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 2 end
function is_track1_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 3 end
function is_track1_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 4 end
function is_track1_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 5 end
function is_track1_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 6 end
function is_track1_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 7 end
function is_track2_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 8 end
function is_track2_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 9 end
function is_track2_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 10 end
function is_track2_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 11 end
function is_track2_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 12 end
function is_track2_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 13 end
function is_track2_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 14 end
function is_track2_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 15 end
function is_track3_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 16 end
function is_track3_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 17 end
function is_track3_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 18 end
function is_track3_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 19 end
function is_track3_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 20 end
function is_track3_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 21 end
function is_track3_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 22 end
function is_track3_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 23 end
function is_track4_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 24 end
function is_track4_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 25 end
function is_track4_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 26 end
function is_track4_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 27 end
function is_track4_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 28 end
function is_track4_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 29 end
function is_track4_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 30 end
function is_track4_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 31 end
function is_track5_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 32 end
function is_track5_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 33 end
function is_track5_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 34 end
function is_track5_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 35 end
function is_track5_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 36 end
function is_track5_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 37 end
function is_track5_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 38 end
function is_track5_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 39 end
function is_track6_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 40 end
function is_track6_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 41 end
function is_track6_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 42 end
function is_track6_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 43 end
function is_track6_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 44 end
function is_track6_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 45 end
function is_track6_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 46 end
function is_track6_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 47 end
function is_track7_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 48 end
function is_track7_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 49 end
function is_track7_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 50 end
function is_track7_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 51 end
function is_track7_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 52 end
function is_track7_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 53 end
function is_track7_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 54 end
function is_track7_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 55 end
function is_track8_clip1_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 56 end
function is_track8_clip2_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 57 end
function is_track8_clip3_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 58 end
function is_track8_clip4_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 59 end
function is_track8_clip5_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 60 end
function is_track8_clip6_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 61 end
function is_track8_clip7_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 62 end
function is_track8_clip8_name_edit_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == 63 end

-- CV output names on the front panel: in the editing of a launch button of
-- their track.
function is_track1_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 0 and (values[1] - 2) % 64 <= 7 end
function is_track1_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 0 and (values[1] - 2) % 64 <= 7 end
function is_track1_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 0 and (values[1] - 2) % 64 <= 7 end
function is_track1_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 0 and (values[1] - 2) % 64 <= 7 end
function is_track1_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 0 and (values[1] - 2) % 64 <= 7 end
function is_track1_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 0 and (values[1] - 2) % 64 <= 7 end
function is_track2_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 8 and (values[1] - 2) % 64 <= 15 end
function is_track2_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 8 and (values[1] - 2) % 64 <= 15 end
function is_track2_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 8 and (values[1] - 2) % 64 <= 15 end
function is_track2_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 8 and (values[1] - 2) % 64 <= 15 end
function is_track2_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 8 and (values[1] - 2) % 64 <= 15 end
function is_track2_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 8 and (values[1] - 2) % 64 <= 15 end
function is_track3_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 16 and (values[1] - 2) % 64 <= 23 end
function is_track3_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 16 and (values[1] - 2) % 64 <= 23 end
function is_track3_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 16 and (values[1] - 2) % 64 <= 23 end
function is_track3_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 16 and (values[1] - 2) % 64 <= 23 end
function is_track3_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 16 and (values[1] - 2) % 64 <= 23 end
function is_track3_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 16 and (values[1] - 2) % 64 <= 23 end
function is_track4_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 24 and (values[1] - 2) % 64 <= 31 end
function is_track4_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 24 and (values[1] - 2) % 64 <= 31 end
function is_track4_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 24 and (values[1] - 2) % 64 <= 31 end
function is_track4_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 24 and (values[1] - 2) % 64 <= 31 end
function is_track4_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 24 and (values[1] - 2) % 64 <= 31 end
function is_track4_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 24 and (values[1] - 2) % 64 <= 31 end
function is_track5_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 32 and (values[1] - 2) % 64 <= 39 end
function is_track5_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 32 and (values[1] - 2) % 64 <= 39 end
function is_track5_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 32 and (values[1] - 2) % 64 <= 39 end
function is_track5_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 32 and (values[1] - 2) % 64 <= 39 end
function is_track5_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 32 and (values[1] - 2) % 64 <= 39 end
function is_track5_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 32 and (values[1] - 2) % 64 <= 39 end
function is_track6_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 40 and (values[1] - 2) % 64 <= 47 end
function is_track6_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 40 and (values[1] - 2) % 64 <= 47 end
function is_track6_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 40 and (values[1] - 2) % 64 <= 47 end
function is_track6_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 40 and (values[1] - 2) % 64 <= 47 end
function is_track6_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 40 and (values[1] - 2) % 64 <= 47 end
function is_track6_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 40 and (values[1] - 2) % 64 <= 47 end
function is_track7_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 48 and (values[1] - 2) % 64 <= 55 end
function is_track7_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 48 and (values[1] - 2) % 64 <= 55 end
function is_track7_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 48 and (values[1] - 2) % 64 <= 55 end
function is_track7_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 48 and (values[1] - 2) % 64 <= 55 end
function is_track7_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 48 and (values[1] - 2) % 64 <= 55 end
function is_track7_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 48 and (values[1] - 2) % 64 <= 55 end
function is_track8_output_a_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 56 and (values[1] - 2) % 64 <= 63 end
function is_track8_output_b_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 56 and (values[1] - 2) % 64 <= 63 end
function is_track8_output_c_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 56 and (values[1] - 2) % 64 <= 63 end
function is_track8_output_d_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 56 and (values[1] - 2) % 64 <= 63 end
function is_track8_output_e_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 56 and (values[1] - 2) % 64 <= 63 end
function is_track8_output_f_name_front_shown(values) return values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= 56 and (values[1] - 2) % 64 <= 63 end
