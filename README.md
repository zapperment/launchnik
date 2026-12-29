# Launchnik

Launchnik is a utility Rack Extension for Reason that launches Player patterns the way clips are launched in the session view of Ableton Live. It sends pattern-selecting CV to Combinators that wrap Player devices, and changes patterns only at regular points in the song, every four bars unless set otherwise, so that everything stays in time. Each track has six CV outputs: one or more of them select patterns, the others send unipolar or bipolar values that can glide from clip to clip, for filter sweeps or risers. What each launch button sends, and in which colour it shows, is set up on the panel itself.

Version 1.0.0d56, a development build. Requires Reason 14 or later.

## The panel

The front panel has eight **tracks**, one per column. Each track has eight **launch buttons** and a **function button** underneath, which stops, mutes, solos or makes the track **live** depending on the **function** chosen with the **function select buttons** below: MUTE under track 2, SOLO under track 3 and STOP under track 8. A row of launch buttons is a **scene**, with its **scene button** to the right. To the left of scene 2 is the **fill-in button**, to the left of scene 3 the **clear button**, to the left of scene 4 the **duplicate button**, to the left of scene 5 the **quantise button**, and above the first two tracks the **back button** and the **forward button**, with the steps of setup mode they lead to beside them; above track 5 is the **setup button**, where the Session button sits on a Launchpad MK2 or Launchpad Pro. On the left of the panel, below the patch name, is the **big display**, which tells what a clip holds and what its track emits. Below it are the **transition diagrams**, one set each for clips, fill-ins, landings, intros and outros, in two columns: clips on their own at the top, then fill-ins and landings, then intros and outros. Above every track, launch button and scene button is its name, which you can change. The back panel has six **CV outputs**, A to F from the top, for each track, each with a switch for its **CV mode** and a name, which you can change, and the track names above them; below them, three **live outputs** for each track, gate, note and control.

A launch button either holds a **clip** or is **empty**. A clip has one of fourteen colours and, for each of its track's six CV outputs, a pattern 1–8 or no pattern, a unipolar value, a bipolar value and a transition. A new device has only empty launch buttons.

In **launch mode**, the normal way of working, a button is in one of three states:

| State | Launch button with a clip | Meaning |
|---|---|---|
| Off | Dim, in the clip's colour | Nothing pending. |
| Queued | Flashing on the beat | Clicked, waiting for the next switch point. |
| Active | Vibrant | The track is emitting this button's CV value. |

An empty launch button is unlit, and clicking it has the same effect as clicking the track's stop button. A track always has exactly one active button and at most one queued button. A new device starts with every track stopped.

A song always opens with the function **live** (see below), in which no function select button is lit. Click STOP for the function stop, in which the function buttons are **stop buttons**. A stop button shows whether there is anything to stop, as in Ableton Live:

| Stop button | Meaning |
|---|---|
| Unlit | The track has no clips. |
| Dim red | The track is stopped. |
| Vibrant red | A clip is active; clicking stops it. |
| Flashing | Clicked, the track stops at the next switch point. |

## Mute and solo

The function select buttons work like radio buttons: the one for the current function is lit in its colour, red for STOP, yellow for MUTE, blue for SOLO, with its caption; the others are dim white with a white caption. Choosing a function changes only what the function buttons do, never what any track plays.

In MUTE the function buttons are yellow. Click one to **mute** its track: from the click until the next switch point its CV outputs in pattern mode emit 0 (those in unipolar or bipolar mode carry on), and its function button is dim yellow; the launch buttons go on as before. Click it again to unmute the track sooner. Several tracks can be muted at once.

In SOLO the function buttons are blue. Click one to **solo** its track: from the click until the next switch point every track that is not soloed emits 0, and the soloed track's function button is vibrant blue. Several tracks can be soloed at once. A soloed track plays even if it is muted; switching the solo off again leaves every track muted or not, as it was.

| Function button | STOP | MUTE | SOLO |
|---|---|---|---|
| Unlit | The track has no clips | The track has no clips | The track has no clips |
| Dim | The track is stopped | The track is muted | The track is not soloed |
| Vibrant | A clip is active | The track is not muted | The track is soloed |
| Flashing | The track stops at the next switch point | – | – |

Mutes and solos end by themselves at the next switch point, so a break needs no second click on the downbeat. With the switch interval "immediate" there is no switch point, so they last until they are clicked off. They also end when the song position jumps, by a locate or a loop, and when their track has no clips left. A click on the function button of a track without clips does nothing, in every function. With the transport stopped, mutes and solos last until the song plays through the next switch point.

The function buttons and the function select buttons work in launch mode and setup mode alike. A song always opens with nothing muted or soloed.

## Live: playing a keyboard through Launchnik

Besides the control surface, you can assign a MIDI keyboard to Launchnik in Reason. What you play on it, notes with velocity, pitch bend, mod wheel, channel aftertouch, three pedals and eight controls and eight switches (see below), goes out through the **live outputs** of every **live** track: gate, note and control, below the CV outputs on the back panel. They carry Blamsoft's Poly CV, so one gate cable and one note cable carry every note you hold. Connect them to an instrument that understands Poly CV, or to Launchnik Rec'n'Run to record what you play. An instrument that understands only ordinary gate and note CV ignores them.

A song opens with the function **live**, in which the function buttons are **live buttons**, dim cyan, or vibrant cyan while their track is live, and no function select button is lit, as with a Launchpad in Ableton Live. To come back to it from stop, mute or solo, click the function select button that is lit. Click a live button to make its track live, again to make it not live; this works on tracks without clips too. Any number of tracks can be live at once. Click one of the function select buttons to leave the live function: the tracks stay live.

| Live button | Meaning |
|---|---|
| Dim cyan | The track is not live. |
| Vibrant cyan | The track is live: what the keyboard plays goes out through its live outputs. |
| Vibrant red | The track is live and record mode is on (see [Recording clips](#recording-clips)). |
| Flashing red | The track is recording. |

A track becomes live, or stops being live, at once, not at a switch point. A note you are holding when its track becomes live does not sound; the next one does, and the control output sends every controller as it is at that moment. When a track stops being live, every note it is sounding ends, and its sustain pedal and foot switch go off. Stop, mute, solo and launching clips have no effect on the live outputs. Whether a track is live is saved with the song, but not in patches; each change is a step in the undo history, and it can be automated and set from a control surface. A new device has no track live.

The **control output** speaks Launchnik's own extension of Poly CV, which only Launchnik Rec'n'Run understands; do not connect it to another vendor's Poly CV input (see [0014](docs/adr/0014-the-control-output-extends-poly-cv.md)). It carries pitch bend in fine steps, mod wheel, channel aftertouch, the sustain pedal (control change 64), the expression pedal (11), and the Remote items `Foot Switch`, `Control 1` to `Control 8` and `Switch 1` to `Switch 8`. Pitch bend, mod wheel, aftertouch, sustain and expression need no mapping for Launchnik: it is enough that your keyboard's Remote map has them for the Master Keyboard. To use the foot switch, controls and switches, map your keyboard's foot switch, knobs and buttons to them in its Remote map; they are meant for control changes 68 (foot switch), 71–74 and 89–92 (controls) and 75–78 and 93–96 (switches).

## Scenes and the interval meter

Clicking a scene button has the same effect as clicking all eight launch buttons of its scene: every track with a clip in that row is queued to play it, and every track whose launch button in that row is empty is queued to stop. Scene buttons launch in launch mode only; in setup mode they are used to choose the length of the switch interval, see below.

A scene button does not show which scene was launched; the launch buttons do that. Together, the eight scene buttons are the **interval meter**, which shows how far the song position is into the current switch interval. Each stands for one eighth of the interval, a **segment**: two beats in 4/4 with a switch interval of four bars. They light up from the bottom, the lower five in green, the next two in yellow and the top one in red, so a red button means that the switch point is less than a segment away. At the switch point the meter starts again with the bottom button.

The meter follows the song position whether the song plays or not, and goes on running in clip editing. Before the start of the song, and while the length of the switch interval is "immediate", all scene buttons are unlit.

## The big display

The big display on the left of the panel is for reading only. It is about one clip, the **shown clip**:

- In launch mode it is the clip you launched last, from the moment you launch it, while it is still queued. A scene button shows the clip of the leftmost track that has one in that scene. Stopping a track, or clicking an empty launch button, changes nothing, so you can watch an outro play.
- To look at a clip without launching it, hold the shift key and click its launch button in launch mode. Nothing is launched, queued or stopped; the display shows that clip until you launch or shift-click another. If the clip is neither playing nor queued, none of its values is inverted and every value is the one you set. A shift-click on an empty launch button or on a scene button does nothing. A shift-click cannot be automated, but each one is a step in the undo history, "Show clip", whose undo changes nothing (see [0011](docs/adr/0011-a-show-press-is-a-step-in-the-undo-history.md)).
- In setup mode, from step 2 on, it is the clip of the launch button you picked.
- Step 1 of setup mode, clear mode, duplicate mode and quantise mode show what launch mode shows.
- After a song is loaded it is the active clip of the leftmost track that is playing one. If no track is playing, the display shows no names and no values.

From the top, the display shows:

- the names of the shown clip's track and of the clip itself;
- what Launchnik is doing: `LAUNCH MODE`, `Setup step 1: PICK CLIP` to `Setup step 6: SET OUTRO`, `Clear: PICK CLIP`, `Duplicate: PICK CLIP` or `Duplicate: PICK DEST.`;
- one block for each CV output of the track, A to F: its name with its CV mode in parentheses, a table of values and a graph.

The table has a column each for the clip and its fill-in, landing, intro and outro, headed `Clip`, `Fill`, `Lnd`, `Int` and `Out`. A column is blank if the clip has none. For a unipolar or bipolar output the heading is followed by the letter of the transition, unless it is off; for a pattern output by a `1` while 1 BAR PATT is on. Below each heading is its value: the number of the pattern, or the value as on the labels, such as 16.6 or +66.6.

One column may be inverted, dark on bright:

- In steps 2 to 6 of setup mode it is the column you are setting up, and every value is the one you set.
- Otherwise it is the column of what the CV output emits at the moment, and its value is the value emitted, which during a transition lies between those you can set, such as 18.9. With transition C or D, or with 1 BAR PATT, a fill-in, landing, intro or outro has the output for one bar only and the clip has it for the rest, so the blocks of one track may differ. A pattern output that emits no pattern shows 0.
- While the shown clip is queued, or its track is stopped, no column is inverted. The `Clip` column then shows the unipolar or bipolar value the output emits, so that you always see it.

The graph shows what the CV output has emitted over the last two switch intervals, or over the last two bars if the length is one bar or less, with the present at the right edge. The line for 0 is at the bottom for pattern and unipolar outputs and in the middle for bipolar ones. The graph moves only while the song plays. It starts empty when a song is loaded and when you change the length; changing a CV mode empties the graph of that output.

Names you change on the panel change on the display at once. A name too long for its row is cut off at the right.

## Naming tracks, clips and scenes

Every track, launch button, scene and CV output has a name, so that you can tell at a glance what each is for: the instrument a track plays, the pattern a clip sends, the part of the song a scene belongs to, what a CV output controls. A **track name** stands above the track on the front panel and above the track's CV outputs on the back panel; a **clip name** stands above its launch button, a **scene name** above its scene button, and a **CV output name** above its CV output and switch on the back panel. A new device names them Track 1 to Track 8, Clip 1 to Clip 8 (by scene, on every track), Scene 1 to Scene 8, and CV Out 1A to CV Out 8F.

To change a name, click it: it turns cyan, in a black box, and the panel's **name field** opens with the name in it. On the front panel the field is above the first row of launch buttons, to the right of the setup button; on the back panel to the right of the tape with the device name. Double-click the field, type the new name and press Return, or press Escape to leave it as it was. Clear the field and press Return to give the name back its default, such as "Track 3"; while a name has its default, the field says "Double-click to set track name" (or clip, scene or output name). Click the name again, beside the names or on any button to close the field. Changing a track name on one panel changes it on the other.

On the front panel the new name is stored as soon as you press Return. On the back panel it shows at once, but is only stored with your next click, on the back panel's names or on any button: save the song after that click, or the old name is saved.

If you would rather see nothing much than "Track 3" or "Clip 5", double-click the Launchnik logo: every name that still shows its default, on tracks, launch buttons, scenes and CV outputs, becomes a single underscore. Names you have typed stay as they are. It is one step in the undo history, and an underscore is a name like any other, so clearing it gives the default back.

About twelve characters fit; a longer name is kept in full, but shown cut off at both ends. Names are not in capitals, unlike the labels.

Track names and clip names are shown in launch mode, clear mode, duplicate mode, quantise mode and clip picking. In clip editing, fill-in editing, landing editing, intro editing and outro editing, where the launch buttons stand for a clip's settings, only the name of the clip being set up and of its track stay visible, so you can see which one it is. Scene names are shown in launch mode, clear mode, duplicate mode and quantise mode only, since in clip picking the scene buttons stand for the lengths of the switch interval. Quantise setup hides every name on the front panel. On the back panel the track names and CV output names are always shown.

A launch button keeps its clip name while it is empty, like the rest of its clip, so the name comes back with the clip. Fill-ins, landings, intros and outros have no names of their own.

Names are saved with the song and in patches, and each change is a step in the undo history. They cannot be automated, and control surfaces can neither show nor change them.

## CV outputs

Each track has six CV outputs on the back panel, A to F from the top, each with its name above it and a switch to its left that chooses its **CV mode**, with four positions for output A and three for the others:

| CV mode | What the output emits |
|---|---|
| Pattern | The pattern of the playing clip, in the steps a Combinator reads as pattern selection; 0 (Off) while the track is stopped, muted or solo-muted. |
| Unipolar | One of seven values from 0 to 1 (labelled 0 to 100), which can be raised by quarter steps. |
| Bipolar | One of seven values from −1 to +1 (labelled −100 to +100, 0 in the middle), which can be raised by quarter steps. |
| Rec'n'Run (output A only, top position) | The pattern of the playing clip's row, pattern 1 in row 1 and so on, as pattern mode would, for Launchnik Rec'n'Run (see [Recording clips](#recording-clips), [Clearing clips](#clearing-clips), [Duplicating clips and scenes](#duplicating-clips-and-scenes) and [Quantising clips](#quantising-clips)). It cannot be changed or turned off; in setup mode the row's pattern is vibrant yellow and the others dim yellow. The pattern the clip holds for pattern mode is kept, and comes back when you switch to pattern mode. |

A new device has output A in pattern mode and B to F in unipolar mode. The CV modes are saved with the song and in patches, but cannot be automated or changed from a control surface. Flipping a switch takes effect at once.

Unipolar and bipolar outputs ignore mute and solo, and when a track stops they go on emitting the value they last had; before any clip has played, that is 0.

### Connecting a track to a Player

1. Put a Player device (for example PolyStep Sequencer) and its instrument in a Combinator.
2. Connect a CV output in pattern mode, such as output A, to a CV input on the back of the Combinator.
3. In the Combinator's editor, add a mapping with that CV input as the source and the Player's pattern selection as the target.
4. Set the mapping to Min = Off, Max = 8, and leave the source range at 0 %–100 %.

A clip with pattern N on that output now selects pattern N, and the stop button selects Off. A unipolar or bipolar output can be connected to any CV input, for example a filter's cutoff.

### Transitions

A unipolar or bipolar output of a clip can have a **transition**: off, A, B, C or D. While the clip is playing and another clip on its track is queued, the transition moves the output from the playing clip's value to the queued clip's, landing on it at the switch point. It is the playing clip's transition that counts. If the queued clip holds a landing, the output moves to the landing's value instead (see [Landings](#landings)). With transition off the value jumps at the switch point.

| Transition | Moves | When |
|---|---|---|
| A | In a straight line | From the moment the other clip is queued |
| B | Along an exponential curve, slowly at first | From the moment the other clip is queued |
| C | In a straight line | Within the last bar before the switch point |
| D | Along an exponential curve | Within the last bar before the switch point |

With a switch interval of one bar or less, C and D behave like A and B. A queued stop, a stopped track and the length "immediate" never move: the value jumps. Queueing a different clip, editing the queued clip's value or changing the transition starts the movement over from where the output is; choosing the playing clip again, or queueing stop, makes the value jump back. Stopping the transport makes whatever is queued take effect at once, without a transition.

## Setting up clips

Click the setup button to enter **setup mode**; the logo in the header shows the colour of the step you are in: green, then yellow, then orange, then blue. Tracks go on playing and the function buttons and function select buttons go on working; only launching, from the grid or the scene buttons, is unavailable.

1. **Clip picking.** Every launch button flashes: in its clip's colour, or in white if it is empty. Click the one you want to set up.
2. **Clip editing.** The grid now shows the settings of that one launch button:

| Where | What it does |
|---|---|
| Row 1, column 8 | Switches the clip on and off: vibrant green with a clip, dim red without. |
| Rows 1 and 2, columns 1–7 | The colour: white, red, orange, yellow, lime, green, turquoise in row 1; cyan, light blue, blue, dark blue, purple, fuchsia, pink in row 2. The chosen one is vibrant. |
| Rows 3 to 8 | One row for each CV output, A to F, laid out by the output's CV mode (see below). |

Each CV output's row shows what its CV mode needs:

| CV mode | Columns 1–7 | Column 8 |
|---|---|---|
| Pattern | Patterns 1–7, dim orange, the chosen one vibrant orange | Pattern 8 |
| Unipolar | Values 0 to 100: the chosen one vibrant cyan, those to its left dim cyan | The transition |
| Bipolar | Values −100 to +100: the chosen one vibrant fuchsia, those between it and 0 dim fuchsia, 0 included | The transition |

Clicking the pattern that is already chosen leaves the output with **no pattern**: all eight buttons turn dim, and the output emits 0, as if the track were stopped, while the clip, fill-in, landing, intro or outro plays. Clicking any of them chooses that pattern again. This silences a Player without giving up one of its eight patterns, for example a fill-in Player during the clip and the main Player during the fill-in. Like any change of the playing clip's pattern, it waits for the switch point. The big display shows no pattern as 0.

Clicking the button of a unipolar or bipolar value that is already chosen raises the value by a quarter step, a quarter of the way to the next button: 33.3 becomes 37.5, 41.6 and 45.8 on a unipolar output, +33.3 becomes +41.6, +50 and +58.3 on a bipolar one, and a fourth click goes back to 33.3. The button stays lit as it was; the big display shows the value. Any other button sets its own value again, and 100 cannot be raised.

Clicking the transition button goes round from off through A, B, C and D. It is dim red while off and otherwise vibrant in the colour of its transition in the diagram: lime for A, light blue for B, purple for C, pink for D. The labels below each launch button have two lines: the unipolar value on the left and the bipolar value on the right (in column 8 the transitions OFF A B C D), and the pattern below. Only the labels that go with the output's CV mode are lit, in the mode colour, and of the transitions only the chosen one. Whenever the CV labels are lit, so is the set of transition diagrams for the step: TRANSITION in clip editing, FILL-IN in fill-in editing, LANDING in landing editing, INTRO in intro editing, OUTRO in outro editing.

The colour and CV rows only show while the launch button holds a clip. A new clip has the colour of its track (red, orange, yellow, green, cyan, blue, purple, pink for tracks 1 to 8) and, on every CV output, the pattern of its row, unipolar and bipolar value 0 and transition off. A clip that is switched off and on again comes back with all its settings. Changing a unipolar or bipolar value of the playing clip takes effect at once.

3. **Fill-in editing.** While the launch button holds a clip, the **forward button** beside the back button lights up in orange, with SET FILL-IN to its right. Click it to set up the clip's **fill-in**; the logo turns orange. The grid is laid out and lit as in clip editing: SET/CLEAR switches the fill-in on and off, and the colour and CV rows only show while there is one. A new fill-in is a copy of its clip's patterns and values, with every transition off and 1 BAR PATT on, in white, the first time it is switched on; switched off and on again with SET/CLEAR, it keeps its settings, as a clip does. The labels are orange instead of yellow. Row 2, column 8, labelled 1 BAR PATT, switches the fill-in's **one-bar pattern** on and off, as in landing editing (below).
4. **Landing editing.** In fill-in editing the forward button lights up in blue, with SET LANDING, whether or not the clip holds a fill-in. Click it to set up the clip's **landing**; the logo turns blue. The grid is laid out and lit as before, with SET/CLEAR for the landing, and a new landing is likewise a copy of its clip's patterns and values, with every transition off and 1 BAR PATT on, in white, the first time it is switched on; switched off and on again with SET/CLEAR, it keeps its settings, as a clip does. The labels are blue. Row 2, column 8, labelled 1 BAR PATT, switches **one-bar pattern** on and off: vibrant green when on, dim red when off, like SET/CLEAR.
5. **Intro editing.** In landing editing the forward button lights up in pink, with SET INTRO, whether or not the clip holds a landing. Click it to set up the clip's **intro**; the logo turns pink. The grid is laid out and lit as before, with SET/CLEAR and 1 BAR PATT for the intro, and a new intro is a copy of its clip's patterns and values, with every transition off and 1 BAR PATT on, in white, the first time it is switched on; switched off and on again with SET/CLEAR, it keeps its settings, as a clip does. The labels are pink.
6. **Outro editing.** In intro editing the forward button lights up in turquoise, with SET OUTRO. Click it to set up the clip's **outro**; the logo turns turquoise, and the labels are turquoise. This is the last step: the forward button is dark.

Click the setup button again to return to launch mode, from any step. The back button above the first track goes back one step instead, and shows the colour of the step it returns to, with that step lit to its left: vibrant pink in outro editing, it returns to intro editing (SET INTRO); vibrant blue in intro editing, it returns to landing editing (SET LANDING); vibrant orange in landing editing, it returns to fill-in editing (SET FILL-IN); vibrant yellow in fill-in editing, it returns to clip editing (EDIT CLIP); vibrant green in clip editing, it returns to clip picking (PICK CLIP); vibrant white in clip picking, it returns to launch mode (LAUNCH). In launch mode it is dark and does nothing. To pick another launch button from fill-in, landing, intro or outro editing, hold the back button down for 200 milliseconds or more before letting go: Launchnik goes straight back to clip picking. The back and forward buttons act when you let go of them, not when you press them, on the front panel and on the Launchpad alike.

## Clearing clips

Click the **clear button** to the left of scene 3 to enter **clear mode**, in which you pick what to clear. The clear button and its caption turn red, like the logo, every launch button that holds a clip flashes in its own colour, so that you can tell which is which, and the scene button of every scene that holds one flashes red; empty launch buttons and scenes are unlit. Tracks go on playing, and the fill-in button, function buttons and function select buttons go on working.

- Click a launch button to clear it: it becomes empty, as if you had switched its clip off with SET/CLEAR in clip editing. It keeps its clip's settings, fill-in, landing, intro, outro and name, so switching it on again in setup mode brings the clip back as it was. If its track is playing that clip, the track stops at once, without waiting for the switch point, even if the clip was filling in or landing, without an outro, and every CV output of the track goes to 0, unipolar and bipolar ones too.
- Click a scene button to clear every launch button of its scene at once.

On a track whose output A is in Rec'n'Run mode, clearing a launch button that holds a clip also tells Launchnik Rec'n'Run, through the track's control output, to erase what it recorded in the pattern of the launch button's row, notes and controllers. Clearing a scene does the same on every such track whose launch button in the scene holds a clip. Rec'n'Run erases at once, whether it is running, off or bypassed, and its KEEP button flashes if the pattern had been kept: click a button on Rec'n'Run before you save the song. Nothing else erases a pattern: switching a clip off with SET/CLEAR in setup mode, or emptying it by copying an empty launch button onto it, leaves Rec'n'Run's pattern as it is. Undoing the clear in Reason brings the clip back but not what Rec'n'Run erased; undoing Rec'n'Run's next keep does.

On a track whose output A is in pattern mode, clearing leaves Rec'n'Run alone, unless you hold the shift key while you click the clear button to enter clear mode **with patterns** (on a Launchpad Pro or Launchpad Pro [MK3], hold Shift and press Clear). Clearing a clip then also tells Rec'n'Run to erase the pattern the clip selects on output A. Only clips that select a pattern flash; clicking a clip on a track whose output A is in unipolar or bipolar mode, or a clip with no pattern, clears nothing and shows an alert box: "To clear a pattern, switch CV output A of the track to pattern or Rec'n'Run mode". A scene button clears the whole scene as usual, erasing the patterns of the clips that have one. The big display reads "Clear+patterns". Tracks in Rec'n'Run mode work the same with or without the shift key.

Either way Launchnik returns to launch mode, and clearing is one step in the undo history. Clicking an empty launch button or the scene button of an empty scene clears nothing and returns to launch mode as well; so do the clear button, the setup button and the back button, which is vibrant white in clear mode, with LAUNCH lit beside it.

The clear button is dim white in launch mode. In setup mode, duplicate mode and quantise mode it does nothing, so it is dark and its caption dark grey.

## Duplicating clips and scenes

Click the **duplicate button** to the left of scene 4 to enter **duplicate mode**, in which you copy one launch button onto another, or one scene onto another. The duplicate button and its caption turn fuchsia, like the logo. Tracks go on playing, and the fill-in button, function buttons and function select buttons go on working.

1. **Source picking.** Every launch button that holds a clip flashes in its own colour, and the scene button of every scene that holds one flashes fuchsia; empty launch buttons and scenes are unlit. Click the launch button or scene button you want to copy, the **source**.
2. **Destination picking.** If you picked a launch button, it stops flashing and stays lit in its colour, while every other launch button flashes, in its clip's colour or, if empty, in white, and the scene buttons go dark. If you picked a scene, its scene button stays lit in fuchsia, the other scene buttons flash fuchsia, and the launch buttons go dark. Click where the copy goes, the **destination**; clicking the source again does nothing.

The destination becomes exactly like the source: whether it holds a clip, its colour, and every CV output's pattern, unipolar value, bipolar value and transition, its fill-in, landing, intro and outro included, with their one-bar pattern, whether or not they are switched on. Whatever the destination held before is overwritten. A scene is copied launch button by launch button, so a launch button that is empty in the source scene is made empty in the destination scene, as clear mode would; if its track was playing it, the track stops at once. A destination that is playing changes as if you had set it up by hand. Names are not copied: clip names and scene names stay as they were, since a control surface cannot write names and a duplicate should do the same wherever you make it.

On a track whose output A is in Rec'n'Run mode, a launch button can only be copied onto another launch button of the same track: in destination picking the launch buttons of the other tracks are dark. The copy plays the pattern of its own row, and Launchnik tells Launchnik Rec'n'Run, through the track's control output, to copy what it recorded in the source's pattern onto the destination's, replacing what that held. Copying a scene does the same on every such track whose launch button in the source scene holds a clip. Rec'n'Run copies at once, whether it is running, off or bypassed, and its KEEP button flashes: as with recording, click a button on Rec'n'Run before you save the song. Undoing the duplicate in Reason does not undo Rec'n'Run's copy; undoing Rec'n'Run's next keep does.

On a track whose output A is in pattern mode, duplicating leaves Rec'n'Run alone, unless you hold the shift key while you click the duplicate button to enter duplicate mode **with patterns** (on a Launchpad Pro or Launchpad Pro [MK3], hold Shift and press Duplicate). A clip on such a track can then only be copied within its track, and Launchnik tells Rec'n'Run to copy the pattern the source clip selects on output A onto the pattern of the destination's row; the copy plays that pattern, the pattern of its own row, on output A, while its fill-in, landing, intro and outro keep the source's patterns. Only clips that select a pattern can be picked as the source; clicking one on a track whose output A is in unipolar or bipolar mode, or one with no pattern, shows an alert box: "To duplicate a pattern, switch CV output A of the track to pattern or Rec'n'Run mode". A scene is copied whole, as usual, copying the patterns of the clips that have one. The big display reads "Dup.+patterns". Tracks in Rec'n'Run mode work the same with or without the shift key.

Launchnik then returns to launch mode, and the copy is one step in the undo history. The duplicate button, the setup button and the back button, which is vibrant white with LAUNCH lit beside it, return to launch mode without copying anything.

The duplicate button is dim white in launch mode. In setup mode, clear mode and quantise mode it does nothing, so it is dark and its caption dark grey. It cannot be automated.

## Quantising clips

With Launchnik Rec'n'Run, you can tighten the timing of what you recorded into a clip. Connect a track as for [recording clips](#recording-clips) and make it live. Quantising acts on the clip's **Rec'n'Run pattern**: with output A in Rec'n'Run mode, the pattern of the clip's row; in pattern mode, the pattern the clip selects on output A. A clip with no pattern, or on a track whose output A is in unipolar or bipolar mode, has none.

Click the **quantise button** to the left of scene 5 to enter **quantise mode**. The quantise button and its caption turn turquoise, like the logo. Every launch button of a live track that holds a clip with a Rec'n'Run pattern flashes in its own colour, and the scene button of every scene that holds one flashes turquoise; everything else is dark. Clicking a clip of a live track that has no Rec'n'Run pattern, or a scene button whose live tracks' clips have none, quantises nothing and shows an alert box: "To quantise, switch CV output A of the track to pattern or Rec'n'Run mode". Tracks go on playing, and the fill-in button, function buttons and function select buttons go on working.

- Click a launch button to quantise its pattern: Launchnik tells Rec'n'Run, through the track's control output, to give the clip's Rec'n'Run pattern the default quantisation you chose in quantise setup (see below), or to turn its quantisation off if the quantise setting is OFF.
- Click a scene button to do the same for every such launch button of its scene at once.

Rec'n'Run keeps the notes as you played them and quantises them as it plays them back, notes you record afterwards included, so you can change the quantisation or turn it off again at any time. Its KEEP button flashes if the quantisation changed: click a button on Rec'n'Run before you save the song. Launchnik's own clips do not change. Undoing the quantise in Reason does not bring the old quantisation back; undoing Rec'n'Run's next keep does.

Launchnik then returns to launch mode, and quantising is one step in the undo history. The quantise button and the back button, which is vibrant white with LAUNCH lit beside it, return to launch mode without quantising anything; the setup button, the clear button and the duplicate button are dark and do nothing.

The quantise button is dim white in launch mode and clip picking. In the other steps of setup mode, in clear mode and duplicate mode, and while no track is live, it does nothing, so it is dark and its caption dark grey. While no track is live, a click in launch mode shows an **alert box** on the big display for three seconds: "To quantise, select a live track (cyan buttons at the bottom)". It cannot be automated.

To quantise an overdub differently from what you recorded before, **bake** the pattern first: double-click the quantise button in launch mode, or double-tap Quantise on a Launchpad. Launchnik enters quantise mode and leaves it again, quantising nothing, and tells the Rec'n'Run of every track it last recorded through, all those whose recording started at the same switch point, by the control output, to bake the pattern of the clip it recorded into. Rec'n'Run then keeps every note recorded into it so far where its quantisation plays it, whatever the quantisation becomes afterwards; the notes you record next are quantised as usual. Record a kick drum quantised to 1/4, bake it, set the quantisation to 1/8 and record the hi-hats: the kick drum stays on the crotchets. Baking changes nothing you hear. Until a clip has recorded since the song was opened, a double-click does nothing more than enter and leave quantise mode; a track whose clip has no Rec'n'Run pattern by then is left out, and if that goes for all of them, it shows the alert box "To quantise, switch CV output A of the track to pattern or Rec'n'Run mode". Undoing the double-click in Reason does not take the bake back; Rec'n'Run's UNDO, or a double-click on the clear button, does, until Rec'n'Run keeps it.

### Quantise setup

In step 1 of setup mode, click the quantise button instead of a launch button to enter **quantise setup**, where you choose the default quantisation. The logo, the setup button, the quantise button and its caption turn cyan, every name on the front panel is hidden, and the big display reads "Quantise: SETUP" with the setting in words. The launch buttons of scenes 1 and 2 stand for the settings, with their labels below the colours:

| | Track 1 | Tracks 2–7 | Track 8 |
|---|---|---|---|
| Scene 1 | TRIPLETS | the grid: 1/32, 1/16, 1/8, 1/4, 1/2, 1 BAR | OFF/ON/AUTO |
| Scene 2 | | the shuffle: 53%, 56%, 60%, 65%, 70%, 75% | SHUFFLE |

- **OFF/ON/AUTO** steps through the quantise setting: OFF (dim red), ON (vibrant green) and AUTO (vibrant orange). With OFF, quantise mode turns a pattern's quantisation off. With ON, quantise mode gives it the default quantisation; a pattern you record plays as you played it until you quantise it. With AUTO, a pattern you record into an empty pattern slot is quantised as well, once recording is over (while you record, the notes play as you played them), and whenever you change the grid, triplets or shuffle, the pattern that each live track in Rec'n'Run mode is playing is quantised with the new setting at once; a pattern still being recorded gets the new setting when recording is over. Notes you record into a pattern that is already quantised also play as you played them until recording is over. A new device has ON, with a 1/16 grid, triplets off and shuffle off.
- While it is ON or AUTO, the grids are dim cyan, the one chosen vibrant (1/16 to begin with); TRIPLETS and SHUFFLE are dim red while off and vibrant green while on. While shuffle is on, the amounts are dim pink, the one chosen vibrant (56% to begin with). Shuffle plays every second step of the grid later; triplets play without it. Rec'n'Run cannot follow Reason's global shuffle, which rack extensions cannot read.
- While the setting is OFF, or shuffle is off, the buttons that depend on it are dark and do nothing, but keep what you chose.

The labels of the buttons that do something are cyan. In launch mode and quantise mode, while the setting is ON or AUTO, the labels of the grid, TRIPLETS if it is on and the shuffle chosen are white, so you can see what quantise mode will give a pattern.

The back button and the quantise button return to step 1; the setup button leaves setup mode. The scene buttons, the clear button and the duplicate button are dark and do nothing. The default quantisation is saved with the song and in patches, and every change is a step in the undo history.

## Recording clips

With Launchnik Rec'n'Run you can record what you play into a clip. Connect a track's three live outputs to Rec'n'Run's live inputs, and one of its CV outputs in pattern mode to Rec'n'Run's Pattern Select input, and make the track live. With output A in Rec'n'Run mode, each launch button records into the pattern of its row, and duplicating clips copies their recordings too; in pattern mode, it records into the pattern the clip selects, and duplicating copies recordings only with the shift key held (see [Duplicating clips and scenes](#duplicating-clips-and-scenes)).

1. Click the **record button** to the left of scene 8. It turns red: **record mode** is on. Everything else stays as it was, the logo, the big display, the interval meter and the launch buttons included; only the live buttons of live tracks turn red as well.
2. Launch a clip on a live track. It is the track's **record clip**: it is queued and flashes, as any other. An empty launch button is switched on with a new clip, as SET/CLEAR does in setup mode. A new clip plays the pattern of its row on every CV output in pattern mode (pattern 2 in row 2, and so on), so that each records into a pattern of its own. Launching the clip that is already playing relaunches it. On tracks that are not live, clips are launched as usual.
3. At the next switch point Launchnik tells Rec'n'Run, through the control output, to record into the clip's pattern, starting it if it was paused, and the record button and the track's live button flash red. Rec'n'Run's patterns play in step with the song, so recording starts at the place in the pattern that the song position matches; a pattern that holds nothing yet takes the length of the switch intervals, so that one take fills it once. At the switch point after that it tells it to stop recording; the clip and Rec'n'Run play on, and the buttons are steady red again.
4. Launch the next clip to record, or click the record button again to switch record mode off.

Every live track records on its own, so you can record on several at once: launch a clip on each, or click a scene button, which records into its row on every live track and launches the clips of the others. If you launch a clip on a track that is recording, the same one or another, the next take starts at the switch point at which this one ends, without a gap.

While the transport is stopped, the clip is launched at once, and recording starts at the first switch point the song reaches. If you switch record mode off during a take, the take still ends at its switch point, and clips waiting to record are only launched. To end a take at once, make its track not live. To stop a live track in record mode, use the function stop or make it not live first, as an empty launch button records instead of stopping it. A take also ends, and a waiting one is called off, when the length becomes shorter than a bar, the transport stops or the song position jumps; record mode stays on. A loop that wraps round just as recording starts does not end it, as long as the loop starts on a switch point: with an 8-bar length and a loop from bar 9 to bar 17, recording starts at bar 9.

The record button is dim white while record mode is off, and it works in every mode; launch buttons only record in launch mode. While no track is live, a click switches record mode on all the same, and shows an **alert box** on the big display for three seconds: "To record, select a live track (cyan buttons at the bottom)". While the length is shorter than a bar (one beat, half a bar or immediate), nothing can be recorded: the record button is dark, its caption dark grey, and a click does nothing; record mode, if it was on, comes back once the length is a bar or more. Each click is a step in the undo history. Record mode is not saved with the song or in patches and cannot be automated, and clips launched by automation are never recorded into. Rec'n'Run keeps what it recorded only with your next click on its KEEP, REC, RUN or a pattern button, so click one of them before you save the song.

Messed up a take? Double-click the **clear button** in launch mode, or double-tap Clear on a Launchpad: Launchnik enters clear mode and leaves it again, clearing nothing, and tells the Rec'n'Run of every track it last recorded through, all those whose recording started at the same switch point, by the control output, to undo, as its UNDO button does. Rec'n'Run takes back its newest change not yet kept, such as the take you just recorded; double-click again to take back the one before. Until a clip has recorded since the song was opened, a double-click does nothing more than enter and leave clear mode. An undo cannot be undone: undoing the double-click in Reason does nothing in Rec'n'Run.

## Fill-ins

A fill-in is a pattern that a clip plays for a short while instead of its own, such as a drum fill leading into the next pattern. Click the **fill-in button** to the left of scene 2: every track whose playing clip has a fill-in switches to it at once, without waiting for a switch point, and its launch button flashes in the fill-in's colour. At the next switch point each track goes back to its clip, or on to whatever was launched in the meantime. Tracks without a fill-in carry on as before.

The fill-in button is dim white, and vibrant orange, with its caption, from the click until the switch point, whether or not any track has a fill-in to play. It works in launch mode, setup mode, clear mode, duplicate mode and quantise mode alike. A click while a fill-in is playing does nothing, and so does a click while the switch interval is "immediate", which has no switch point to end the fill-in at. With the transport stopped, a fill-in goes on until the song plays through the next switch point.

With **one-bar pattern** on, the outputs in pattern mode play the fill-in's patterns only in the last bar before the switch point, or from the click if that comes later, and the clip's until then; a drum fill one bar long thus leads straight into the switch point. The unipolar and bipolar outputs and the flashing launch button start at the click as usual. A new fill-in has it on; switch it off for a fill-in whose patterns should play from the click.

Changing a playing clip's fill-in takes effect at once. A launch button keeps its fill-in while it is empty, so that it comes back with the clip; fill-ins are part of a patch.

On unipolar and bipolar outputs a fill-in's transition works differently from a clip's: it moves from whatever the output emits at the click to the fill-in's own value, landing on it at the switch point, like a riser, and then the output jumps to the clip's value, or to the queued clip's. With transition off the value jumps to the fill-in's at the click. While a fill-in plays, any transition of its clip is hidden.

## Landings

A landing is what a clip plays for its first switch interval, instead of its own patterns and values, such as a crash cymbal at the start of a drum pattern. It plays when the clip becomes active at a switch point, whether the track was stopped or playing another clip, and each track of a launched scene lands on its own. A clip that has played its fill-in lands again at the switch point where the fill-in ends, unless another clip or stop was queued meanwhile. The launch button shows the landing's colour meanwhile. At the next switch point the clip goes on with its own settings. Launching a clip that is already playing **relaunches** it: whatever was queued on the track is taken back, the launch button flashes in the landing's colour, and the clip lands at the next switch point. Queueing another clip or stop takes the relaunch back. A song that is opened, a clip chosen while the transport is stopped and the switch interval "immediate" never land; moving the song position ends a landing.

On unipolar and bipolar outputs a landing's transition works the other way round from a clip's: it starts at the landing's value at the switch point and moves towards the clip's value, so that the clip's value is reached by the end.

| Transition | Moves | When |
|---|---|---|
| Off | Not at all: the landing's value, then a jump to the clip's | At the next switch point |
| A | In a straight line | Across the whole switch interval |
| B | Along an exponential curve, quickly at first | Across the whole switch interval |
| C | In a straight line | Within the first bar; the clip's value after that |
| D | Along an exponential curve, quickly at first | Within the first bar; the clip's value after that |

With a switch interval of one bar or less, C and D behave like A and B.

With **one-bar pattern** on, the outputs in pattern mode play the landing's patterns for the first bar only, then the clip's, so that a one-bar pattern such as a crash cymbal sounds once even with a longer switch interval. The unipolar and bipolar outputs and the launch button's colour go on with the landing until the switch point. A new landing has it on; switching the landing off and on again keeps it.

While a clip that holds a landing is queued, the playing clip's transition moves towards the landing's value. If another clip is queued while a landing plays, the landing's movement stops and the playing clip's own transition moves on from where the output is. A fill-in lies over a landing as it does over a clip. Changing a playing landing takes effect at once. A launch button keeps its landing while it is empty; landings are part of a patch.

## Intros

An intro is what a clip plays from the moment it is queued on a stopped track until the switch point at which it starts, so that a melody can begin before the bar, as a chorus may start with a few notes before its first downbeat. It plays only when the track is stopped, also while an outro plays there, which it cuts short; a clip queued while another clip is playing has none. The queued launch button flashes in the intro's colour. At the switch point the clip takes over, or its landing if it holds one. Taking the queued clip back, by choosing stop or another clip, drops the intro at once: the outputs in pattern mode emit nothing and the unipolar and bipolar outputs hold the value they had, unless the newly queued clip has an intro of its own. As with landings, the transport stopped, a song being opened and the switch interval "immediate" play no intro, since nothing is queued; moving the song position drops it.

On unipolar and bipolar outputs an intro's transition moves from the intro's value towards the clip's, or towards its landing's, like a clip's transition: A and B from the moment of queueing to the switch point, C and D within the last bar only. With transition off the intro's value holds until the switch point.

With **one-bar pattern** on, the outputs in pattern mode play the intro's patterns only in the last bar before the switch point (from the queueing, if that comes later) and nothing before that. The unipolar and bipolar outputs start at the queueing all the same. A new intro has it on.

## Outros

An outro is what a clip plays for one switch interval after it stops at a switch point, so that, say, a long delay that the clip switched on can die away rather than stop dead or ring on. It plays when stop takes over from the clip, by the stop button, an empty launch button or a scene, but not when another clip takes over, and not when the playing launch button is emptied, which stops the track at once. The launch button that was stopped stays vibrant in the outro's colour meanwhile. When the outro is over, the outputs in pattern mode emit nothing and the unipolar and bipolar outputs keep the outro's value. A clip launched during an outro takes over at the next switch point, where the outro ends anyway; one that holds an intro cuts the outro short. Stopping while the transport is stopped, a song being opened and the switch interval "immediate" play no outro; moving the song position drops it, and the outputs hold the value they had.

On unipolar and bipolar outputs an outro's transition moves from the value emitted before the switch point towards the outro's value, like a landing's: A and B across the whole switch interval, B and D quickly at first, C and D within the first bar only. With transition off the value jumps to the outro's at the switch point.

With **one-bar pattern** on, the outputs in pattern mode play the outro's patterns for the first bar only and nothing after that. A new outro has it on.

Changing a playing intro or outro takes effect at once. A launch button keeps its intro and outro while it is empty; both are part of a patch.

## Setting the length of the switch interval

In clip picking the scene buttons flash as well. They stand for the eight **lengths** the switch interval can have; the current one flashes in green, the others in white. Click one to choose it, which also returns to launch mode. Clicking the green one returns to launch mode without changing anything.

| Scene button | Length |
|---|---|
| 1 (top) | 16 bars |
| 2 | 8 bars |
| 3 | 4 bars, as on a new device |
| 4 | 2 bars |
| 5 | 1 bar |
| 6 | Half a bar |
| 7 | One beat |
| 8 (bottom) | Immediate: no switch points, every click takes effect at once |

A beat is the beat of the time signature: a crotchet in 4/4, a quaver in 6/8. Where a bar has an odd number of beats, half a bar falls between two beats.

Switch points are always counted from the start of the song, so changing the length while the song plays only moves the next switch point: whatever is queued switches there, or at once if the new length is "immediate".

Changing the pattern of the clip that is playing takes effect at the next switch point, and its launch button flashes until then; a pattern change while the transport is stopped is heard at once. Switching that clip off stops its track at once, whether the transport runs or not, with 0 on every CV output.

Clips are saved with the song, and each change is a step in the undo history. Setup mode itself is not saved: a song always opens in launch mode.

## Patches

A **patch** is what all 64 launch buttons hold, their clip names included, together with the length of the switch interval, the CV modes and names of the CV outputs and the track and scene names, saved as a file, so that the same set of clips can be used in any song. The header of the panel, folded or not, shows the name of the patch and Reason's buttons for stepping through patches, browsing and saving.

A patch does not hold what the tracks are playing. Loading one does not change what any track has selected, so it can be loaded while the song plays: a clip whose pattern changes switches at the next switch point, and a track whose playing launch button is now empty stops at once, with 0 on every CV output. If the patch has another length, the switch points move as they do when the length is changed by hand.

Launchnik comes with two patches: "Init Patch", in which every launch button is empty and which a new device starts with, and "All Patterns", in which every launch button holds a clip, with patterns 1–8 in rows 1–8 and each track in its own colour. Both have a switch interval of four bars and the default names. Patches saved with earlier versions load with the default names too, for the CV outputs those from before 1.0.0d15 (see [0007](docs/adr/0007-an-empty-name-stands-for-the-default.md)).

## How launching works

- The song is divided into **switch intervals**, counted from the start of the song; they are four bars long unless another length is chosen. The moment one ends and the next begins is a **switch point** (bars 1, 5, 9, 13 and so on with four bars).
- With the length "immediate" there are no switch points: a click takes effect at once, whether the transport is running or not.
- **While the transport is running**, a click queues the button. At the next switch point it becomes active, the previously active button on the track goes off, and the CV changes.
- **While the transport is stopped**, a click takes effect at once.
- Clicking another button on the same track before the switch point replaces the queued one. Clicking the queued button again does nothing. Clicking the active button cancels whatever is queued.
- When the transport stops, queued buttons become active immediately, without a transition, and the CV outputs otherwise keep their values.
- Each track's choice is saved with the song. On reopening, it is active straight away.
- **With Loop on in the transport**, the loop must start on a switch point and be at least one switch interval long, best a whole number of them: with four bars, a loop from bar 5 to bar 13. A loop shorter than that, such as bar 5 to bar 7, may never play through a switch point: queued buttons and an armed record clip wait for one indefinitely, and the interval meter never reaches the top. A loop that does not start on a switch point, such as bar 3 to bar 11, ends a recording when it wraps round.

## Automation and Remote

Each track has one automatable parameter, "Track N Selection", with nine values: Stop and Clip 1–8, the clip being the one in that row. Automated changes behave like clicks. A change that falls exactly on a switch point takes effect there, not one switch interval later. A selection that names an empty launch button counts as Stop.

Whether a track is live can be automated too, as "Track N Live"; automation records the state, on or off, not the clicks (see [0013](docs/adr/0013-live-is-a-saved-state-not-a-press.md)).

The fill-in button can be automated as well, as "Fill-In": it records being pressed and released, and a fill-in plays back where it was pressed. So can each track's mute and solo button, as "Track N Mute" and "Track N Solo": a recorded session plays back with the same mutes and solos, whichever function is chosen during playback (see [0005](docs/adr/0005-mute-and-solo-are-presses.md)). Every launch also records a press of "Track N Relaunch", so that relaunches play back too; a selection alone never relaunches.

Right-clicking a launch button offers automation and Remote Override for its track's selection, in any mode; a function button does so for what it changes in the current function: the selection, the mute or solo press, or whether the track is live; alt-clicking opens the automation lane. The fill-in button does the same for "Fill-In". A scene launch is recorded in the selection lanes of the eight tracks; there is no lane of its own for scenes (see [0004](docs/adr/0004-a-scene-press-writes-eight-selections.md)).

Clips, fill-ins, setup mode, clear mode, duplicate mode, quantise mode, the function, the length of the switch interval and the names cannot be automated.

For control surfaces, Launchnik provides these Remote items (N is the track, M the row, both 1–8):

| Remote item | Direction | Values |
|---|---|---|
| `Track N Selection` (8 items) | Input and output | 0 = stop, 1–8 = clip in that row |
| `Track N Function Light` (8 items) | Output only | 0 = unlit, 1 = dim, 2 = vibrant, 3 = flashing, in the colour of the function (cyan for live); in live function 3 is flashing red, recording, and 4 vibrant red, live while record mode is on |
| `Track N Mute` (8 items) | Input and output | 1 while the track's mute button is held down, 0 otherwise |
| `Track N Solo` (8 items) | Input and output | 1 while the track's solo button is held down, 0 otherwise |
| `Track N Relaunch` (8 items) | Input and output | 1 while a launch on the track is held down, 0 otherwise; a codec holds it down with every launch in launch mode, from a pad or a scene button |
| `Show Clip` | Input and output | 1–64 while a show press of that launch button is held down, counted down track 1 first, 0 otherwise; in launch mode it makes the button's clip the shown clip of the big display without launching it |
| `Function` | Input and output | 0 = stop, 1 = mute, 2 = solo, 3 = live |
| `Track N Live` (8 items) | Input and output | 1 while the track is live, 0 otherwise; a codec writes the opposite of what it reads when a live button is pressed |
| `Control 1` to `Control 8` | Input | 0–127, passed on through the control output of every live track; for the keyboard's Remote map |
| `Switch 1` to `Switch 8` | Input | Off or on, passed on likewise |
| `Foot Switch` | Input | Off or on, passed on likewise |
| `Track N Clip M Light` (64 items) | Output only | 0 = unlit, then three values per colour: dim, vibrant, flashing (1–3 white, 4–6 red, … 40–42 pink); in launch mode plus 43 while the clip is queued for recording, and plus 86 while it is being recorded |
| `Scene M Light` (8 items) | Output only | As for a launch button; in practice 0 = unlit, 4 = dim red, 10 = dim yellow, 16 = dim green, in clip picking 3 = flashing white, 18 = flashing green, in clear mode 6 = flashing red, in duplicate mode 39 = flashing fuchsia, 38 = vibrant fuchsia, and in quantise mode 21 = flashing turquoise |
| `Track N Clip M Switches` (64 items) | Input and output | 1 if the launch button holds a clip, + 2 × its colour (0–13 for white to pink), 0–27; see [0008](docs/adr/0008-settings-and-switches-are-packed.md) |
| `Track N Clip M Output X` (384 items, X = A–F) | Input and output | The pattern (0–7 for patterns 1–8) + 8 × the unipolar value (0–6 for 0 to 100) + 56 × the bipolar value (0–6 for −100 to +100) + 392 × the transition (0 = off, 1–4 = A–D) + 1,960 × the quarter steps of the unipolar value (0–3) + 7,840 × those of the bipolar value (0–3), 0–31359; see [0008](docs/adr/0008-settings-and-switches-are-packed.md) and [0010](docs/adr/0010-quarter-steps-lie-above-the-packed-settings.md) |
| `Track N Clip M Fill-In Switches` (64 items) | Input and output | 1 if the clip holds a fill-in, + 2 × its colour, + 28 if one-bar pattern is on (the fill-in's patterns play in the last bar only), + 56 if it has been set up before (switched on again, it keeps its settings), 0–111 |
| `Track N Clip M Fill-In Output X` (384 items) | Input and output | As for the clip |
| `Track N Clip M Landing Switches` (64 items) | Input and output | As for the fill-in; with one-bar pattern the landing's patterns play for the first bar only |
| `Track N Clip M Landing Output X` (384 items) | Input and output | As for the clip |
| `Track N Clip M Intro Switches`, `… Outro Switches` (64 items each) | Input and output | As for the fill-in; with one-bar pattern the intro's patterns play in the last bar only, the outro's in the first bar only |
| `Track N Clip M Intro Output X`, `… Outro Output X` (384 items each) | Input and output | As for the clip |
| `Track N Output X CV Mode` (48 items) | Output only | 0 = bipolar, 1 = unipolar, 2 = pattern, 3 = Rec'n'Run (output A only); a copy of the switch on the back panel, which only the mouse can change |
| `Fill-In` | Input and output | 1 while the fill-in button is held down, 0 otherwise |
| `Fill-In Light` | Output only | As for a launch button: 1 = dim white, 8 = vibrant orange |
| `Forward Light` | Output only | As for a launch button: 0 = unlit, 8 = vibrant orange, 29 = vibrant blue, 41 = vibrant pink, 20 = vibrant turquoise |
| `Switch Interval` | Input and output | 0 = immediate, 1 = one beat, 2 = half a bar, 3–7 = 1, 2, 4, 8 and 16 bars |
| `Setup` | Input and output | 0 = launch mode, 1 = clip picking, 2–65 = clip editing, 66–129 = fill-in editing, 130–193 = landing editing, 194–257 = intro editing and 258–321 = outro editing for launch button 1–64, counted down track 1 first, 322 = clear mode, 323 = source picking, 324–387 = destination picking for launch button 1–64 as the source, 388–395 = destination picking for scene 1–8 as the source, 396 = quantise mode, 397 = quantise setup, and with patterns (see [0023](docs/adr/0023-the-modes-with-patterns-are-setup-states-of-their-own.md)): 398 = clear mode, 399 = source picking, 400–463 = destination picking for launch button 1–64 and 464–471 for scene 1–8 as the source |
| `Record Mode` | Input and output | 1 while record mode is on, 0 otherwise; a codec writes the opposite of what it reads when the record button is pressed, unless `Record State` is 0 (see [0024](docs/adr/0024-record-mode-is-a-state-beside-the-modes.md)) |
| `Track N Record` (8 items) | Input and output | The record clip picked on the track: 0 = none, otherwise its row (1–8) + 8 × a count (0–2) that each pick moves on by one, from 0 after none, so that picking the same launch button again is a change. A codec writes it, after the selection and the relaunch press, when a clip is launched on a live track in launch mode while `Record Mode` is 1 and `Record State` is not 0 |
| `Record State` | Output only | What the record button shows: 0 = dark, the length is shorter than a bar and a press does nothing, 1 = record mode is off (dim white), 2 = it is on (vibrant red), 3 = a track is recording, whether or not record mode is still on (flashing red) |
| `Duplicate` | Input and output | Written with every duplicate, every clear in clear mode, every quantise in quantise mode, every double-click on the clear button or the quantise button and every refused press of the record button or the quantise button, so that Launchnik can tell Rec'n'Run to copy, erase, quantise or bake patterns, or to undo, or show an alert box: 0 = none, otherwise 1 + 1231 × a count (0–2) that each duplicate moves on by one, from 0 after none, + 64 × the track of the launch button copied (0–7), or 8 for a scene, + 8 × the source's row (0–7) + the destination's row (0–7). A clear has the row of the launch button or scene cleared as both the source's and the destination's. A quantise is 1 + 1231 × the count + 576 + 8 × the track of the launch button quantised (0–7), or 8 for a scene, + its row (0–7). A double-click on the clear button, which tells Rec'n'Run to undo, is 1 + 1231 × the count + 648. A refused press of the record button is 1 + 1231 × the count + 649, of the quantise button 1 + 1231 × the count + 650. A double-click on the quantise button, which tells Rec'n'Run to bake, is 1 + 1231 × the count + 651. A duplicate or clear with patterns is laid out as one without, plus 652. A pick refused for want of a Rec'n'Run pattern is 1 + 1231 × the count + 1228 in quantise mode, + 1229 in clear mode and + 1230 in duplicate mode with patterns. Undo takes the count back, which Launchnik ignores |
| `Quantisation` | Input and output | The default quantisation and the quantise setting: the setting (0 = OFF, 1 = ON, 2 = AUTO) + 3 × the grid (0–5 = 1/32, 1/16, 1/8, 1/4, 1/2, 1 bar) + 18 if triplets are on + 36 if shuffle is on + 72 × the shuffle amount (0–5 = 53%, 56%, 60%, 65%, 70%, 75%) |

A light is what the launch button shows on the panel, in launch mode and in setup mode alike, so a surface that shows the lights mirrors the panel. "Flashing" is one steady value; the surface flashes by itself.

The output-only items can be used from a Remote map, but they do not appear in "Edit Remote Override Mapping". A codec has to translate a pad press into the property change the same press makes on the panel; see the decision records [0001](docs/adr/0001-selection-in-state-out.md) and [0002](docs/adr/0002-realtime-computes-lights-writers-change-clips.md) for why, and `Press.h` for the rules. A scene button has no Remote item for presses: a codec writes the eight selections itself, in clip picking the length and the setup state, in clear mode the scene's `Switches` items, keeping their colours, the `Duplicate` item and the setup state, in quantise mode the `Duplicate` item and the setup state, and in duplicate mode every setting of the destination scene's launch buttons and the setup state, see [0004](docs/adr/0004-a-scene-press-writes-eight-selections.md).

Launchnik does not respond to MIDI CC messages.

## Known limitations

- Nothing shows the length of the switch interval outside clip picking.
- At the lengths of one beat and half a bar the interval meter runs very fast.
- Switch points are worked out from the current time signature. In a song whose time signature changes part-way through, they may not line up with the bar numbers in the sequencer.
- Only playing through a switch point fires a queued button. Dragging the song position past one does not, and a loop that neither contains nor ends on a switch point keeps a button queued indefinitely; see the rule for loops under [How launching works](#how-launching-works).
- A clip that was switched off while its track's selection still named it is queued again as soon as it is switched back on, or its clear undone.
- There is no stop-all button.
- A scene launch is recorded as automation of each track's selection, not as one event.
- Patches cannot be loaded or saved from a control surface.
- Names cannot be shown or changed from a control surface.
- Nothing stops a name from being longer than its space; it is then shown cut off at both ends.
- Only one patch besides the empty one is included; the Shop expects more.

## Building

From this directory:

```bash
python3 build45.py local45 Testing
```

This compiles the device and installs it for Reason Recon. Restart Recon to pick up a new build.

### Building on Windows

Open a command prompt with the Visual Studio build tools set up, then tell the build where the Jukebox SDK is:

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
set JUKEBOX_SDK_DIR=C:\path\to\JukeboxSDK\SDK
set LINK=/FORCE:MULTIPLE
python build45.py local45 Testing
```

`JUKEBOX_SDK_DIR` is needed whenever this directory is not inside the SDK's `Examples` folder. `LINK=/FORCE:MULTIPLE` works around a clash over `frexp` between the SDK and Windows UCRT 10.0.26100 and newer. The build installs to `%APPDATA%\Propellerhead Software\RackExtensions_Dev`.

To render the graphics with `tools/preview.sh`, set `RE2DRENDER` to the path of `RE2DRender.exe`.

Every button has a film strip of 29 frames: unlit, then dim and vibrant for each of the fourteen colours. There are five of them, one for each kind of button: side buttons (the fill-in button, the setup button, the clear button, the duplicate button and the function select buttons), back button, forward buttons (the scene buttons and the forward button), launch buttons and function buttons. Each is built from a source image in `Image_Sources` that holds an unlit, a vibrant red and a dim red frame; the other colours are made from the red ones with ImageMagick:

```bash
./tools/make-button-strips.py
```

The logo's fourteen frames, one for each colour, are built from the white lettering:

```bash
./tools/make-logo-strip.sh
```

The labels below the launch buttons in scenes 1 and 2, of the scene buttons and the other buttons, and the SETUP caption are drawn with ImageMagick; those of the CV outputs and the transition diagrams with their labels with Pillow, through uv, which also copies the CV mode switch into `GUI2D`:

```bash
./tools/make-label-strips.sh
```

```bash
./tools/make-cv-labels.py
```

The back panel is one picture, `GUI2D/Launchnik_Back_Panel_1frame.png`, with every caption and decoration drawn in. The small logo of the folded back panel is copied from `Image_Sources` onto a canvas RE2DRender accepts:

```bash
./tools/make-back-decals.sh
```

After changing anything in `GUI2D`, regenerate the panel graphics first, from the `RE2DRender` directory of the SDK download:

```bash
./RE2DRender ~/JukeboxSDK/SDK/Examples/Launchnik/GUI2D ~/JukeboxSDK/SDK/Examples/Launchnik/GUI
```

Two things to know when changing panel graphics:

- Image sizes in `GUI2D` must be multiples of 5 pixels. For any other size, RE2DRender writes a corrected `-reframed.png` copy next to the original and keeps using that copy on later runs, even after the original has changed.
- Reason Recon caches panel graphics and does not refresh them on restart. If a changed image does not show up in the rack, quit Recon and clear the cache:

```bash
rm -rf ~/Library/Caches/"Reason Recon"/GraphicsCache
```

## Testing

The rules for switching, lights and presses, what the big display says, and what the live outputs send, read back with Blamsoft's reference receiver, can be tested from the command line, without Reason:

```bash
./tests/run.sh
```

The panel, the CV output into a Combinator, automation and Remote can only be tested in Reason Recon.

## Layout of the code

| Path | Contents |
|---|---|
| `Launcher.h`, `Launcher.cpp` | The rules: when a track switches, what it emits, what every button shows. Plain C++ with no dependency on the SDK. |
| `Press.h`, `Press.cpp` | What a press of a button changes, in launch mode and in setup mode. Also free of the SDK. |
| `Launchnik.h`, `Launchnik.cpp` | Connects the rules to the host: reads selections, clips, CV modes, the setup state and the transport, writes states, lights, lamps, labels and CV. |
| `Live.h`, `Live.cpp` | Passes on what the keyboard plays through the live outputs of the live tracks. Free of the SDK but for its types. |
| `PolyCV.h`, `PolyCV.cpp` | Blamsoft's reference implementation of Poly CV 1.0.1, unchanged (MIT licence). |
| `Panel.h`, `Panel.cpp` | The click handler of the launch buttons, the scene buttons, the function buttons, the function select buttons and the buttons of setup mode and fill-ins. |
| `BigDisplay.h`, `BigDisplay.cpp` | What the big display says: its texts, the widths of its font, and the bytes in which the realtime code tells it what to show. Also free of the SDK. |
| `BigDisplayPanel.h`, `BigDisplayPanel.cpp` | Draws the big display. |
| `Tags.h` | The property tags shared by the two. |
| `JukeBoxExports.cpp` | Entry points the host calls. |
| `motherboard_def.lua` | Properties, Remote items, automation and CV outputs. |
| `realtime_controller.lua` | Which property changes are passed to the realtime code. |
| `GUI2D/` | Panel layout and the graphics it uses; `gui_functions.lua` shows and hides the name fields. |
| `Image_Sources/` | Source graphics that are not stock images. |
| `tools/` | Scripts that build the film strips of the buttons, of the labels and of the logo, and `GUI2D/gui_functions.lua`; `preview.sh` renders the graphics, builds for Recon and clears Recon's graphics cache in one go. |
| `Resources/English/` | Texts shown by the host. |
| `Resources/Public/` | The patches that come with the device. |
| `tests/` | Command-line tests for the rules. |
| `CONTEXT.md` | Glossary of the terms used in the code and in this document. |
| `docs/adr/` | Records of design decisions. |
