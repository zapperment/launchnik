# Record mode is a state beside the modes, not one of them

Recording a clip used to take two presses for every take: the **record button** entered **record mode**, a setup state of its own like **clear mode**, and picking the **record clip** left it again. On stage that is one press too many, and record mode hid what the launch buttons show in **launch mode**. A recording should start with a single press of a launch button.

So record mode is now an on/off property, `record_mode`, beside the setup state, and the setup state that stood for it is gone. The record button switches it in every mode. While it is on, launch mode looks and works as before, except that launching a clip on a **live** track also arms it. A take ends at its switch point as before, but record mode stays on until the record button is pressed again. It is neither saved nor automated, so that no song opens ready to overwrite patterns.

Every live track arms, records and stops on its own, because a press on one track must not call off the take of another. The record clip is therefore picked in one property for each track, `trackN_record`, instead of a single one: a scene press picks on several tracks at once, and the realtime code only gets the last value of a property written several times in a batch. Its value is the row plus 8 times a count from 0 to 2. With a count of two values, undoing a pick in Reason would look like another pick and arm the clip again; with three it is told apart, and calls the pick off.

Only a press arms a clip. The realtime code cannot tell a selection written by automation from one written by a press, so the panel and the codecs write the pick beside the selection (see 0002), and automation, which records no pick, never starts a recording.

## Considered options

- **Keeping the setup state and staying in it after a pick.** Smaller, but clear mode, duplicate mode and setup mode would end record mode, and every rule that asks for launch mode would have to ask for record mode too.
- **Letting the realtime code arm whatever is selected on a live track while record mode is on.** No picks needed, but automation of a selection would then overwrite patterns.
- **One pick for all tracks.** One property instead of eight, but of the picks a scene press makes, only the last would arrive.

## Consequences

- The setup states after 395 are one lower than before: 396 for quantise mode, 397 for quantise setup and 398 to 471 for the modes with patterns (see 0023). The setup state is not saved, so this breaks no song.
- The Remote items `Record Mode` and `Track N Record` replace `Record`, and `Record State` and `Track N Function Light` have new values. ReBridge must follow, and its codecs only work with the version of Launchnik they were made for.
- Nine more properties than before; the number of properties is limited (see 0008).
- An empty launch button on a live track does not stop the track while record mode is on. The function stop does.
- Takes that follow one another without a gap are separate takes: Launchnik sends the record message again without a stop message, and Rec'n'Run starts a new take, with an undo step of its own.
- The undo and the bake go to every track whose take started at the most recent switch point at which one did.
