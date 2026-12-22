# The modes with patterns are setup states of their own

Clicking the **clear button** or the **duplicate button** with the shift key held, or pressing Clear or Duplicate with Shift held on a Launchpad Pro or Launchpad Pro [MK3], enters **clear mode** or **duplicate mode** **with patterns**. These modes also act on the Launchnik Rec'n'Run patterns of tracks whose output A is in pattern mode, as the plain ones always do on tracks in **Rec'n'Run mode**. Launchnik has to remember, from the press of the button to the pick, that the shift key was held, and a control surface has to know it as well, to light the pads and to decide what a pick means (see 0002).

So the modes with patterns are setup states of their own, after the last one: 399 for clear mode, 400 for source picking, 401–464 for destination picking with a launch button as the source and 465–472 with a scene. The `setup` property is not saved, so growing it breaks no song. Every rule that asks whether Launchnik is in clear mode or duplicate mode asks `CLauncher::IsClearMode()`, `IsDuplicateMode()` or `IsSourcePicking()`, which take both in; `WithPatterns()` tells them apart.

A pick tells the realtime code what to send through the `duplicate` property, as before (see 0017). The duplicates and clears with patterns lie above the bake, laid out as the ones without, from 652; above them lie three refused picks, 1228 in quantise mode, 1229 in clear mode and 1230 in duplicate mode with patterns, for a clip without a **Rec'n'Run pattern**, which show an **alert box** as a refused press does (see 0021). The count goes in steps of 1231.

At the same time, recording and quantising stopped depending on output A being in Rec'n'Run mode: a **live** track can record, and quantise mode, the quantise message, the bake message and AUTO quantisation act on the clip's Rec'n'Run pattern, its row in Rec'n'Run mode or the pattern it selects on output A in pattern mode. The two alerts that asked for Rec'n'Run mode are gone, and the quantise button now asks for a live track. The alert values change with them: 2 = quantise with no live track, 3 = quantise, 4 = clear and 5 = duplicate without a Rec'n'Run pattern.

## Considered options

- **A flag property of its own.** The setup state would stay as it was, but it would take one more property and one more Remote item (see 0008), and a control surface would have to read two items to know what the pads mean.
- **Shift at the pick instead of at the button.** No state to remember, but the panel's lights could not show beforehand which clips a pick with patterns may take, and the Launchpads use Shift with a pad for the show press already.
- **Always acting on pattern-mode tracks.** No Shift needed, but it would erase or overwrite Rec'n'Run patterns that a track only happens to select, which the user may not mean.

## Consequences

- ReBridge must use the new setup states, the step of 1231 and the new refused picks; only the Launchpads with a Shift button of their own enter the modes with patterns.
- A song saved in one of the new states opens in launch mode, as with any setup state.
- A pick with patterns refused for want of a pattern is a step in the undo history, as other refused presses are.
- Since record mode stopped being a setup state (see 0024), the states given above are one lower each, from 398 for clear mode to 471.
