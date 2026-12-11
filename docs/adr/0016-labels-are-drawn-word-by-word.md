# Labels are drawn word by word

The **labels** below the **launch buttons** are drawn by our own C++ code, one display for the launch buttons of scenes 1 and 2 and one for each **CV output**'s row in scenes 3 to 8. Each display draws its words from a small film strip of white words in Arial Bold (`GUI2D/Labels_Launch_Words_16frames.png`, `GUI2D/Labels_Output_Words_27frames.png`), in the colour each is lit in or in the grey of an unlit label, with `JBox_DrawAlphaImage`. Which are lit it learns from the same frame number the realtime code wrote for the lamps that showed these labels before; `CLabels` turns that into what is lit.

The other **labels** and the captions are drawn the same way, since version 1.0.0d49 ([#61](https://github.com/zapperment/launchnik/issues/61)): the labels of the **scene buttons**, the lines beside the **back button** and the **forward button**, and the captions of the side buttons, the **function select buttons** and the **setup button**. One display covers them all and draws their words from `GUI2D/Labels_Setup_Words_27frames.png`. The realtime code tells it the colour of each word in one realtime string, `setup_labels` (`CLabels::EncodeSetup`), rather than a frame number for each, so that this display, which covers most of the panel, lists only one value (see [0015](0015-names-are-drawn-by-one-display-per-panel.md) on what listed values cost). Each of them used to be a lamp with a frame for each colour: 19 lamps, 19 images and 14 frame properties. Every lit and unlit form of them was rendered again from the new strip and found identical to the pixel.

We chose this because Reason pays for the size of every image when it builds the rack window (bug report [#23](https://github.com/zapperment/launchnik/issues/23)). The lamps showed each row as a whole, in every combination of lit labels and colours: 56 frames of 2240 by 75 pixels for the CV outputs and 11 frames of 2240 by 280 pixels for scenes 1 and 2, 65 MB of images in all. Without the eight lamps that use those and the transition diagrams (78 MB), the rack window took 1.98 seconds to appear in Recon instead of 2.22, far more than eight widgets cost. With the labels drawn word by word, it took 1.95 seconds. The words take about 1.5 MB, and the panel looks exactly as before: the tools render each word in the same font, size and place as they rendered the rows, which a comparison of the two found identical to the pixel.

## Considered options

- **Lamps with whole rows, as before.** Simple, but too slow.
- **Text drawn with the host's fonts** (`JBox_DrawText`). Needs no images at all, but the host has no bold Arial as small as the 32-pixel values, and C++ code cannot measure text, so OFF A B C D ran together in the last track.
- **A lamp for each label.** Small images, but 112 widgets instead of 7, each costing about 4 ms. The labels of the scene buttons, the lines beside the back button and the forward button and the captions were drawn like that until 1.0.0d48, with the whole label in each colour.
- **Text drawn with the host's fonts for the captions only**, where "Arial small" is about the right size. The lines beside the back button and the forward button are smaller than any bold Arial of the host, and the labels would have been drawn in two ways.

## Consequences

- The words and their order are shared by `tools/make-label-strips.sh`, `tools/make-cv-labels.py` and `CLabels`; `tests/LabelsTest.cpp` checks the number and size of the frames of each strip.
- Where each word of the setup strip stands is in `GUI2D/device_2D.lua` (`setup_label_words`), which `tools/make-name-areas.lua` writes to `SetupWordPlaces.h`; `tests/run.sh` fails if that is out of date.
- The colours of the labels are in `LabelsPanel.cpp`; `tools/make-cv-labels.py` has those it draws the transition diagrams in.
- The transition diagrams are still a lamp with a strip of whole frames (13 MB): they are drawings, not words.
