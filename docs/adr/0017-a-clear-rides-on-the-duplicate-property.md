# A clear rides on the duplicate property

To send the **clear message**, the realtime code must know that a launch button was cleared in **clear mode**, and not emptied with set/clear, by a **duplicate**, an undo or a **patch**. The clip switches cannot tell it, so the panel and control surfaces say so, as they do for a duplicate. They write the `duplicate` property with the launch button's track, or a **scene**, and the cleared row as both the source's row and the destination's. A duplicate never has those equal, since the **source** cannot be its own **destination**, so these 72 of the 576 pairs were unused. A clear moves the count on like a duplicate, so undo and redo behave the same: undo erases nothing, redo erases again.

We chose this because Launchnik is at 2,736 properties. A build with more once failed to load in Recon, for a reason we never found, and every property adds to load time (see 0008). Reusing the property also needs no new Remote item, so ReBridge writes the item it already writes.

## Considered options

- **A clear property of its own.** Clearer to read, but one more property and one more Remote item, for values the duplicate property can already hold.
- **Erasing whenever a launch button is emptied.** No property at all, but set/clear, scene duplicates, undo and patch loads would erase recordings too.

## Consequences

- The name `duplicate` covers clears as well; the property's comment, `CLauncher` and the README say so.
- The clip changes of a clear may arrive before or after the property. The realtime code counts a launch button as cleared if it holds a clip when the property arrives or was emptied earlier in the same batch. This relies on all changes of one press arriving in one batch, as they do from a panel gesture; for a control surface, which writes them in one call, testing on the Launchpad tells.
