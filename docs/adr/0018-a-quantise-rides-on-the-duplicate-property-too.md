# A quantise rides on the duplicate property too

To send the **quantise message**, the realtime code must know that a launch button, or a **scene**, was picked in **quantise mode**. Unlike a clear, a quantise changes none of Launchnik's clips, so nothing but a property can tell it. As with a clear (see 0017), the panel and control surfaces write the `duplicate` property: its range grows by 72 values, 64 for the launch buttons and 8 for the scenes, in each of the three counts. The property is not saved (`persistence = "none"`), so growing it breaks no song, and the count moves on as it does for a duplicate or a clear.

Quantise mode itself is one more value of the `setup` property, which is not saved either.

We chose this because Launchnik is still at 2,736 properties, and every property adds to load time (see 0008). Reusing the property also needs no new Remote item, so ReBridge writes the item it already writes.

## Considered options

- **A quantise property of its own.** Clearer to read, but one more property and one more Remote item.
- **Folding the quantise into the pairs of the duplicate property.** All 576 pairs are taken by duplicates and clears, so there is no room without growing it.

## Consequences

- The name `duplicate` now covers clears and quantises as well; the property's comment, `CLauncher` and the README say so.
- Writing the property is a step of the undo history that changes nothing in Launchnik, since a document-owned write always makes one. Undoing it takes nothing back in Rec'n'Run.
