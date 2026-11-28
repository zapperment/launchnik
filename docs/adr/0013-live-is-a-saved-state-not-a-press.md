# Live is a saved state, not a press

Whether a **track** is **live** is kept in one saved, automatable on/off property per track, "Track N Live", written by the panel's click handler and by the codecs. Unlike mute and solo ([0005](0005-mute-and-solo-are-presses.md)), it is not a momentary press that the realtime code toggles. ADR 0005 chose presses because a mute or solo has to end by itself at the next **switch point**, which a saved value written only by the panel and the codecs could not do. Live never ends by itself, so that reason does not apply, and a saved state has the advantages 0005 had to give up: automation records states rather than toggles, so playback from part-way through a song is predictable, and the setting survives saving and reopening the song.

It is saved with the song but kept out of the **patch**, because it describes how the rack is wired and played (which tracks the keyboard is routed to), not what the clips hold. Loading a patch leaves it as it is.

## Considered options

- **A press per track, like mute and solo.** One more set of momentary properties, consistent with 0005. Rejected: the state would be lost when the song is closed, and automation would record toggles, whose result depends on every press since the start of the song.
- **Part of the patch, like track names.** Rejected: a patch is loaded to change clips, and should not reroute the keyboard.

## Consequences

- Each change is a step in the undo history, whether from the panel, a codec or automation recording.
- Eight saved properties are added; like every saved property, they can never be removed again without breaking songs.
- The realtime code must have "Track N Live" in its notify list, and each needs a widget on the front panel to be a Remote item; the **live buttons** are that widget.
