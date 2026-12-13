# A bake rides on the duplicate property too

To send the **bake message**, the realtime code must know that the **quantise button** was double-clicked, which, like the double-click on the clear button (see 0020), changes nothing it can see: the double-click enters **quantise mode** and leaves it again. So the panel and control surfaces write the `duplicate` property once more. Its pairs grow by one value, 651, in each of the three counts, so the count goes in steps of 652; the values below stay as they were. The property is not saved, so growing it breaks no song.

The bake message goes to the track of the most recent **record clip** once it started recording, as the undo message does, and carries the pattern of its row, 1..8, on control number 109; Launchnik Rec'n'Run bakes that pattern ([launchnik#72](https://github.com/zapperment/launchnik/issues/72)). Unlike the undo, which takes back Rec'n'Run's newest change whatever its pattern, a bake needs a pattern, and the record clip's is the one the user means by "what I just recorded". Before any record clip has recorded, the double-click sends nothing.

On the panel, the host tells a double-click (`fTapDouble`); ReBridge times a double-tap on a control surface itself, the second tap within 400 milliseconds of the first, as for the clear button.

## Considered options

- **A bake property of its own.** Clearer to read, but one more property and one more Remote item (see 0008).
- **Letting Rec'n'Run bake the pattern of its newest take.** No pattern in the message, but a take recorded with Rec'n'Run's own REC button would count, and a clear or duplicate since would leave it unclear which pattern is meant.

## Consequences

- ReBridge must use the new step of 652.
- A double-click in clip picking opens quantise setup and closes it again, baking nothing.
- Rec'n'Run versions that do not know the bake message ignore it.
