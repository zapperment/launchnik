#!/usr/bin/env python3
"""Writes GUI2D/gui_functions.lua: the functions that decide whether the text
widget of a name on the front panel is shown (see "Track name", "Clip name"
and "Scene name" in CONTEXT.md). A widget is shown whether its name is empty
or not; while it is, NameDefaultsPanel.cpp draws the default underneath,
following the same rules, which CNameDefaults::IsShown has to match (see
docs/adr/0007 and docs/adr/0015). Names on the back panel are always shown.

Track names and clip names are shown in launch mode, clear mode, duplicate
mode and clip picking, and in clip editing, fill-in editing, landing
editing, intro editing and outro editing only for the launch button being
edited and its track: the track name in its place, the clip name in a second
widget above the first launch button of the track (track1_clip3_name_edit),
since the CV output names of the track (track1_output_a_name_front) take
the place of the clip names of track 1 in rows 3 to 8. A visibility function
only gets the values of properties, not the widget it belongs to, so each of
these names has functions of its own, which this script writes out. Each is self-contained, without helpers
or library calls, since the host runs them on its own.

The setup state is 0 in launch mode, 1 in clip picking, 2 + i in clip
editing, 66 + i in fill-in editing, 130 + i in landing editing, 194 + i in
intro editing and 258 + i in outro editing of launch button i, counted from
0 down track 1 first (see CLauncher::PickedButton), 322 in clear mode and
323 and above in duplicate mode, so (setup - 2) % 64 is the launch button
being edited from 2 to 321.

Run: tools/make-gui-functions.py
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TRACK_COUNT = 8
ROW_COUNT = 8

HEADER = """\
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
"""


def shown(name, condition):
	return f"function is_{name}_shown(values) return {condition} end\n"


def main():
	parts = [HEADER, "\n-- Track names: also in the editing of a launch button of the track.\n"]
	for track in range(1, TRACK_COUNT + 1):
		first = ROW_COUNT * (track - 1)
		last = first + ROW_COUNT - 1
		condition = f"values[1] <= 1 or values[1] >= 322 or ((values[1] - 2) % 64 >= {first} and (values[1] - 2) % 64 <= {last})"
		parts.append(shown(f"track{track}_name", condition))
	parts.append("\n-- Clip names above their launch buttons: not in the editing steps.\n")
	for track in range(1, TRACK_COUNT + 1):
		for row in range(1, ROW_COUNT + 1):
			parts.append(shown(f"track{track}_clip{row}_name", "values[1] <= 1 or values[1] >= 322"))
	parts.append("\n-- Clip names above the first launch button of their track: in the editing\n"
		"-- of their launch button.\n")
	for track in range(1, TRACK_COUNT + 1):
		for row in range(1, ROW_COUNT + 1):
			index = ROW_COUNT * (track - 1) + row - 1
			condition = f"values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 == {index}"
			parts.append(shown(f"track{track}_clip{row}_name_edit", condition))
	parts.append("\n-- CV output names on the front panel: in the editing of a launch button of\n"
		"-- their track.\n")
	for track in range(1, TRACK_COUNT + 1):
		first = ROW_COUNT * (track - 1)
		last = first + ROW_COUNT - 1
		condition = f"values[1] >= 2 and values[1] < 322 and (values[1] - 2) % 64 >= {first} and (values[1] - 2) % 64 <= {last}"
		for letter in "abcdef":
			parts.append(shown(f"track{track}_output_{letter}_name_front", condition))
	target = ROOT / "GUI2D" / "gui_functions.lua"
	target.write_text("".join(parts))
	print(f"Wrote {target.relative_to(ROOT)}")


if __name__ == "__main__":
	main()
