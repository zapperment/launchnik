# An alert rides on the duplicate property too

A press of the **record button** while no **live** track's output A is in **Rec'n'Run mode**, or of the **quantise button** in launch mode while no track's output A is, does nothing but show an **alert box** on the **big display** that says what is missing. The big display is drawn from what the realtime code writes, and a press that changes nothing reaches the realtime code only through a property, since the panel and control surfaces decide what a press does. As for a clear (see 0017), a quantise (see 0018) and an undo (see 0020), they write the `duplicate` property: its pairs grow by two values, 649 for a refused record and 650 for a refused quantise, so the count goes in steps of 651. The property is not saved, so growing it breaks no song.

The realtime code chooses the message from what it knows when the value arrives (no live track, or no live track in Rec'n'Run mode), shows it for three seconds, and passes it on to the big display in the realtime string it already writes for it (see 0009). Another refused press replaces the message and starts the three seconds again. The count moves on as for a duplicate, so undoing the press in Reason shows nothing, and redoing it shows the alert again.

We chose this because it is one way for the panel and control surfaces alike, needs no new property or Remote item (see 0008), and needs no clock in the display.

## Considered options

- **A GUI-owned property for panel clicks**, which leaves no step in the undo history. But control surfaces cannot write one, so a Launchpad would still need this way; the display would need a ticking clock from the realtime code to hide the box after three seconds; and whether a GUI-owned property can drive the big display was never tried.
- **An alert property of its own.** Clearer to read, but one more property and one more Remote item.

## Consequences

- Each refused press is a step in the undo history, as a double-click on the clear button is, although it changes nothing in Launchnik.
- The name `duplicate` now covers refused presses as well; the property's comment, `CLauncher` and the README say so, and ReBridge must use the new step of 651.
- The big display's realtime string grows by one byte, for the alert.
