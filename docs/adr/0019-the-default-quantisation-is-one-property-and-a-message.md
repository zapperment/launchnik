# The default quantisation is one property, sent with its own message

**Quantise setup** sets the **quantise setting** and the **default quantisation** ([#56](https://github.com/zapperment/launchnik/issues/56)). Launchnik keeps them as one saved number property, `quantisation`, which is a Remote item, so that a control surface can set them up too: the setting, plus 3 times the grid, plus 18 for triplets, plus 36 for shuffle, plus 72 times the shuffle amount, 432 values in all. The grid, triplets and the shuffle amount are kept while the setting is OFF or shuffle is off, so switching back on brings them back.

The quantisation itself belongs to each pattern and is kept in Launchnik Rec'n'Run, which applies it as it plays the pattern back (its ADR 0005). Launchnik tells it with a new message on the control output, the **quantisation message** (controller 107): 0 for off, otherwise 1 + the grid + 6 for triplets + 12 times (the shuffle amount + 1) with shuffle, 1 to 84. It goes before each **quantise message**, carrying the default quantisation, or 0 if the setting is OFF; and before each record message that starts recording, with the length message, carrying the default quantisation if the setting is AUTO, otherwise 0, which a pattern that is empty when recording starts takes. Unlike the other messages it is not followed by 0, since Rec'n'Run reads it as a state, the quantisation that the next quantise or record brings.

We chose this because a property per setting would add five properties and Remote items to a device whose load time follows their number (see [0008](0008-settings-and-switches-are-packed.md)), and Recon has refused devices with more properties than Launchnik had at 1.0.0d42. With the 14 frame properties removed in 1.0.0d49, one more fits.

## Considered options

- **A property each for the setting, the grid, triplets, shuffle and the amount.** Easier to read in a Remote map, but five properties and five Remote items instead of one.
- **Folding the quantisation into the quantise message.** One message instead of two, but a controller value has 128 steps, and 8 patterns times 85 quantisations do not fit.
- **Following Reason's global shuffle (GLOBAL in the first draft).** Not possible: the SDK gives rack extensions no access to it.

## Consequences

- Quantise setup is one more setup state, 398; the setup property grows by one, which breaks nothing, as it is not saved.
- The quantise button lights and works only while a track's output A is in Rec'n'Run mode; the side buttons' frame property gains frames for quantise setup, clip picking and launch mode without such a track.
- The launch labels of scenes 1 and 2 gain a second line of words, drawn as in [0016](0016-labels-are-drawn-word-by-word.md); their frame property gains the frames of quantise setup and of every quantisation.
- A song saved before has no value for the property, so it opens with the default: ON, 1/16, triplets and shuffle off.
- With AUTO, a change to the default quantisation also sends a quantise message for the pattern that every live track in Rec'n'Run mode is playing, so that what is played along to follows the setting at once. Switching to or from AUTO sends none.
