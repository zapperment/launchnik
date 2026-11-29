# Labels are drawn word by word

The **labels** below the **launch buttons** are drawn by our own C++ code, one display for the launch buttons of scenes 1 and 2 and one for each **CV output**'s row in scenes 3 to 8. Each display draws its words from a small film strip of white words in Arial Bold (`GUI2D/Labels_Launch_Words_16frames.png`, `GUI2D/Labels_Output_Words_27frames.png`), in the colour each is lit in or in the grey of an unlit label, with `JBox_DrawAlphaImage`. Which are lit it learns from the same frame number the realtime code wrote for the lamps that showed these labels before; `CLabels` turns that into what is lit.

We chose this because Reason pays for the size of every image when it builds the rack window (bug report [#23](https://github.com/zapperment/launchnik/issues/23)). The lamps showed each row as a whole, in every combination of lit labels and colours: 56 frames of 2240 by 75 pixels for the CV outputs and 11 frames of 2240 by 280 pixels for scenes 1 and 2, 65 MB of images in all. Without the eight lamps that use those and the transition diagrams (78 MB), the rack window took 1.98 seconds to appear in Recon instead of 2.22, far more than eight widgets cost. With the labels drawn word by word, it took 1.95 seconds. The words take about 1.5 MB, and the panel looks exactly as before: the tools render each word in the same font, size and place as they rendered the rows, which a comparison of the two found identical to the pixel.

## Considered options

- **Lamps with whole rows, as before.** Simple, but too slow.
- **Text drawn with the host's fonts** (`JBox_DrawText`). Needs no images at all, but the host has no bold Arial as small as the 32-pixel values, and C++ code cannot measure text, so OFF A B C D ran together in the last track.
- **A lamp for each label.** Small images, but 112 widgets instead of 7, each costing about 4 ms.

## Consequences

- The words and their order are shared by `tools/make-label-strips.sh`, `tools/make-cv-labels.py` and `CLabels`; `tests/LabelsTest.cpp` checks the number and size of the frames of each strip.
- The editing colours and the grey of an unlit label are written down twice, in the tools and in `LabelsPanel.cpp`.
- The transition diagrams are still a lamp with a strip of whole frames (13 MB): they are drawings, not words.
