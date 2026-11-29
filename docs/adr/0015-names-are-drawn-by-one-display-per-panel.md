# Names are drawn by one display per panel

Every **track name**, **clip name**, **scene name** and **CV output name** is drawn by our own C++ code (`NamesPanel.cpp`), in one display on each panel that covers all of its names, or its default while it is empty (see [0007](0007-an-empty-name-stands-for-the-default.md)), in the host's font, size and colour. Names are typed into a **name field**, one on each panel: clicking a name selects it, drawn in cyan in a black box, and opens the panel's name field, a text widget of the host. On the front panel it lies above the first row of launch buttons, right of the back button and the forward button; on the back panel right of the tape with the device name. Double-clicking the field opens the host's text field. Clicking the selected name again, clicking beside the names or clicking any button closes it. While the name is empty, the field says what to do, such as "Double-click to set track name", drawn underneath it by the display.

The front panel's name field is bound to all 128 names, and `name_selected` (a GUI-owned number) switches between them, so typing a name there and pressing Return stores it at once, as one step of the undo history. The back panel's name field is bound to `name_entry`, a GUI-owned scratch string: clicking a name copies the name into it, and the next click on the back panel's names or on any button writes it to the name, as one step named "Change name". Until then the back panel, the front panel's track names and the big display show what the field holds in place of the name.

We chose this because Reason creates every widget of every panel when it builds the rack window, whether the panel is shown, folded or turned round, and in Recon each widget costs about 4 ms (bug report [#23](https://github.com/zapperment/launchnik/issues/23)). Until version 1.0.0d39, each name had two text widgets, one for the name and one for its default, 496 in all, and the rack window took 3.1 seconds to appear (an empty song with one Launchnik, timed by a Keyboard Maestro macro; an empty song alone takes 0.1 seconds). Version 1.0.0d40 drew the defaults in C++ and kept one text widget per name: 2.2 seconds, 1.95 with the labels drawn word by word ([0016](0016-labels-are-drawn-word-by-word.md)). With no widget per name, it takes 0.9 seconds.

What a widget is bound to costs time as well, and not in proportion:

- The front panel's name field, bound to 128 names through `values` and `value_switch`, costs about 80 ms. A second such field on the back panel cost another 1 to 2.4 seconds, whether it was bound to the same names, to other names or switched by a value of its own. A field for each of the 16 rows of names took the window to 20 seconds.
- A text widget bound to one string costs little, which is why the back panel's field is bound to a scratch string. One text widget per back-panel name, 56 in all, cost about 1 second.
- A large display costs time for each value it lists, even when it draws nothing: with the 128 names listed in each of the two displays, 2.4 seconds more. The displays therefore list only the setup state, a realtime counter of name changes (`name_changes`), which makes them draw again when a name changes, and the selection and scratch string. They read the names themselves by their tags. The big display, a quarter of the size of the front one, lists 134 values, and listing four instead saved only 40 ms.

Timings vary by about 0.1 seconds from one Recon session to the next, so builds to be compared are timed one after the other.

## Considered options

- **One or two text widgets per name, as before.** Typing in place, but too slow.
- **A field for each row of names**, placed over the row, so that the name is typed where it stands. 20 seconds.
- **One field per panel, both bound to the names.** Names are written at once on both panels, but the second field costs a second or more.
- **One field on the front panel only**, with the back panel's names chosen there. No scratch string, but the back panel's names could only be changed from the front.
- **A dialogue drawn by a display**, opened by a double-click on a name, with a field inside it. A custom display gets no keyboard input and cannot open the host's text field, which opens only from a text widget, so the field had to be double-clicked once more, and it was a widget of its own as well.
- **Names chosen from a context menu** of fixed names. No typing at all.

## Consequences

- Where each name sits, and where the name fields sit, is read from `GUI2D/device_2D.lua` by `tools/make-name-areas.lua`, which writes `NameAreas.h`; `tests/run.sh` fails if that is out of date, and checks that the front panel's field lists the names in the order of their numbers in `CNames`.
- Which names are shown in which setup state lives in `CNames::IsShown` only; `GUI2D/gui_functions.lua` only shows and hides the name fields.
- Text typed into the back panel's name field is written only by the next click. A song saved before that keeps the old name.
- The display under the front panel's click displays gets only the clicks they do not use: they use only clicks on their buttons.
- Names cannot be typed where they stand; a name is clicked first, then typed into its panel's field.
- The default names and the hints live in the C++ code (`CNames`, `CBigDisplay`), not in the text resources.
