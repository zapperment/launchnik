# An undo rides on the duplicate property as well

To send the **undo message**, the realtime code must know that the **clear button** was double-clicked, which changes nothing it can see: the double-click enters **clear mode** and leaves it again. As with a clear (see 0017) and a quantise (see 0018), the panel and control surfaces write the `duplicate` property. Its pairs grow by one value, 648, in each of the three counts, so the count goes in steps of 649. The property is not saved, so growing it breaks no song. The count moves on as for a duplicate, so undoing the double-click in Reason sends nothing, and redoing it sends the undo message again.

The undo message goes to the track of the most recent **record clip** once it started recording, which the realtime code remembers until the song is closed; only it knows which that is. Before any record clip has recorded, the double-click sends nothing.

On the panel, the host tells a double-click (`fTapDouble`), so what counts as one is the computer's setting; the second click leaves clear mode and writes the property, in one step of the undo history. A control surface cannot be told double-taps by the host, so ReBridge times them itself: the second tap within 400 milliseconds of the first.

We chose this because, as for clears and quantises, every property adds to load time (see 0008), and reusing the property needs no new Remote item.

## Considered options

- **An undo property of its own.** Clearer to read, but one more property and one more Remote item.
- **Telling a double-click in the realtime code**, from clear mode being entered and left within 400 milliseconds. No change to the panel or ReBridge at all, but leaving with the back button would undo as well, and leaving by clearing a launch button is hard to tell apart in time.
- **Sending the undo message to every track in Rec'n'Run mode.** No need to remember a track, but it would take back unrelated changes on the other tracks' Rec'n'Runs.

## Consequences

- The name `duplicate` now covers undos as well; the property's comment, `CLauncher` and the README say so, and ReBridge must use the new step of 649.
- A double-click on the panel lasts as long as the computer's setting says, which may be longer or shorter than a control surface's 400 milliseconds.
- Recording with Rec'n'Run's own REC button is not a record clip, so a double-click never undoes it.
