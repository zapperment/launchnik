# The control output extends Poly CV with controller pairs

Each **track** has three **live outputs**. The gate and note outputs speak Blamsoft's Poly CV 1.0.1 as specified, all notes on channel 0, using Blamsoft's reference code (`PolyCV.h`, `PolyCV.cpp`, MIT licence). Poly CV defines only gate and note, so the **control output** speaks a protocol of our own on top of Poly CV's framing:

- The cable carries Poly CV packets: always negative, the same packing of two (channel, data) events per batch, and the same handshake on channel 15 while idle, sent by the reference sender. A receiver detects it and checks the handshake as it would for a Poly CV note cable.
- A controller change is one packet, one batch: (channel 0, controller number) and (channel 1, value), each 0 to 127. One controller is sent per batch, taking turns, so a pitch bend that keeps moving holds nothing else up; only the sustain pedal goes before all others, since Rec'n'Run holds notes with it.
- Controller numbers are MIDI control change numbers where one exists, and numbers MIDI leaves undefined otherwise:

  | Controller | Number |
  |---|---|
  | Mod wheel | 1 |
  | Expression pedal | 11 |
  | Pitch bend, most significant 7 bits | 14 |
  | Channel aftertouch | 15 |
  | Pitch bend, least significant 7 bits | 46 |
  | Sustain pedal (0 or 127) | 64 |
  | Foot switch (0 or 127) | 68 |
  | Control 1 to 4 | 71 to 74 |
  | Switch 1 to 4 (0 or 127) | 75 to 78 |
  | Control 5 to 8 | 89 to 92 |
  | Switch 5 to 8 (0 or 127) | 93 to 96 |
  | Record message (0 stop, 64 armed, 127 record) | 102 |
  | Duplicate message (0 none, 1 to 64 a copy) | 103 |
  | Clear message (0 none, 1 to 8 a pattern) | 104 |
  | Quantise message (0 none, 1 to 8 a pattern) | 105 |
  | Length message (1 to 16 bars) | 106 |

- Pitch bend is 14 bits, 8192 at rest. The least significant bits are sent before the most significant ones, which always follow them, with nothing in between but the sustain pedal, so a receiver applies the bend when the most significant bits arrive.
- A receiver reads the cable like a note cable and, after each batch in which channel 0 or channel 1 changed, sets the controller numbered on channel 0 to the value on channel 1. A packet repeating the one before carries nothing new, so it may be ignored.
- When a track becomes **live**, every controller is sent once, at its current value; after that only changes are sent. When it stops being live, the sustain pedal and the foot switch are sent as off; a receiver does the same when the cable is unplugged. Everything else stays where it was.

This leaves room for more controllers later. The first was the record message of clip recording: it is not a controller of the keyboard but tells Rec'n'Run to arm, start or stop recording. It goes before every other controller, sustain included, since recording starts at a switch point, and is sent also from a track that is not live, so that a stop always arrives; a receiver reads 0 to 31 as stop, 32 to 95 as armed and 96 to 127 as record, and treats an unplugged cable as a stop.

The second was the duplicate message: a duplicate on a track whose output A is in Rec'n'Run mode tells Rec'n'Run to copy one pattern onto another. Its value is 8 times the source pattern, less 8, plus the destination pattern, so 1 to 64, and it is followed in the next batch by 0, so that the same copy twice is two changes. It goes right after the record message, also from a track that is not live, and is never sent again, also not when a track becomes live, since a copy made twice could overwrite what was recorded since; a receiver copies when the value changes to 1 to 64, and treats an unplugged cable as 0.

The third was the clear message, controller 104: clearing a clip in clear mode on such a track tells Rec'n'Run to erase the pattern of the clip's row. Its value is the pattern, 1 to 8, followed in the next batch by 0. It shares a queue with the duplicate message, so that copies and clears arrive in the order they were made, and follows the same rules; a receiver erases when the value changes to 1 to 8.

The fourth was the quantise message, controller 105, which works as the clear message does but quantises the pattern.

The fifth was the length message, controller 106: just before a record message that starts recording, it tells Rec'n'Run how long the switch intervals are, in bars (1, 2, 4, 8 or 16), so that a pattern that holds nothing yet takes that length. It goes right before the record message, in the batch before it, also from a track that is not live. A receiver keeps the last value it got and uses it at the next record; until one arrives, and after the cable is unplugged, it counts four bars.

## Considered options

- **One Poly CV channel per controller, the value as data.** No pairs, but only 15 channels for 22 controllers, and 7-bit pitch bend, which steps audibly on long bends.
- **Plain CV per controller.** No protocol, but 22 more jacks per track.
- **A mono/poly switch with mono fallback on the live outputs.** A sender cannot tell what is at the other end of a cable, so this needs a switch; the user chose Poly CV only.

## Consequences

- Only Launchnik Rec'n'Run understands the control output; another vendor's Poly CV device plugged into it would read controller pairs as notes. The manual must say so.
- The numbers above are a contract with Rec'n'Run and must not change once released.
- At one controller per batch (64 frames, about 1.5 ms at 44.1 kHz), all 22 controllers moving at once refresh about every 32 ms.
