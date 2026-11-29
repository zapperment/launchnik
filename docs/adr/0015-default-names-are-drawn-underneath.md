# Default names are drawn underneath the names

Every **track name**, **clip name**, **scene name** and **CV output name** is shown by a single text widget of the host. The widget stays visible while its name is empty, showing nothing, so that double-clicking it still opens the host's text field. The default that stands in for an empty name (see [0007](0007-an-empty-name-stands-for-the-default.md)) is drawn by our own C++ code, in one display on each panel that covers all of its names and lies underneath them. The display follows the same rules as the visibility functions of the names, and draws each default in the host's font, size and colour, where the host would draw the name.

We chose this because Reason creates every widget of every panel when it builds the rack window, whether the panel is shown, folded or turned round. In Recon each widget costs about 4 ms. With two widgets per name, 496 in all, Launchnik made the rack window wait almost three seconds to appear (bug report [#23](https://github.com/zapperment/launchnik/issues/23)), and on Windows every time it was shown. Drawing the defaults ourselves halves that number of widgets, without changing what the panel shows or how names are edited.

The displays do not list the names among their values, only the setup state and a realtime string, `empty_names`, in which the realtime code tells them which names are empty. For displays as large as these, each value they list costs time as well: with the 128 names listed in each of the two displays, the rack window took 4.6 seconds to appear in Recon instead of 3.1 before, even with displays that drew nothing; with two values each, 2.2 seconds (an empty song with one Launchnik, timed by a Keyboard Maestro macro). The cost depends on the size of the display, too: the big display, a quarter of the size of the front one, lists 131 values, and listing four instead saved only 40 ms. Most likely the host redraws each display once for every value it lists while it builds the window, and redrawing a large transparent display is expensive even when our code draws nothing; this has not been tested further.

## Considered options

- **Two widgets per name, as before.** One for the name, one for the default, each with its own visibility function. Simple, but too slow.
- **No widget for names at all**, with every name drawn by one display of our own (the names packed into a realtime string, so that the display lists few values). Saves the most time, about a second, but a custom display cannot take typed text: SDK 5 gives it taps, drags, double-taps and context menus, but no keyboard input and no way to open the host's text field, which opens only from a text widget bound to the string, and widgets cannot move. Names would have to be edited somewhere else:
  - **one shared entry field**, a single text widget that is copied into the name chosen on the grid. Since neither the realtime code nor a display's notifications can write a saved string, only a click can copy it, so naming takes an extra click and makes two undo steps;
  - **names chosen from a context menu** of fixed names, with no free text at all.

  Both give up typing a name in place, which we keep.
- **One widget for the clip names of both places** on the front panel, above the launch buttons and in the editing steps. Saves another 64 widgets, but the editing steps would have to show the clip name where the grid shows it.

## Consequences

- Where each name sits is read from `GUI2D/device_2D.lua` by `tools/make-name-areas.lua`, which writes `NameAreas.h`; `tests/run.sh` fails if that is out of date.
- The rules of which names are shown live twice, in `GUI2D/gui_functions.lua` (written by `tools/make-gui-functions.py`) and in `CNameDefaults::IsShown`. `tests/run.sh` compares the two for every name in every setup state.
- The realtime code hears of every change of a name, and the defaults appear a batch or two after a name is cleared, once it has written `empty_names`.
- The big display still lists all the names. Reading the few it shows by their tags, with a realtime counter of name changes to make it draw again, saved only 40 ms, too little for another moving part.
- The default names live in the C++ code (`CBigDisplay`), not in the text resources.
- The 248 name widgets left are still the largest share of the widgets; a further cut would mean one of the other options above.
