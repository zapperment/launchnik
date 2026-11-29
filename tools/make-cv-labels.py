#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["pillow"]
# ///
"""Builds the labels of the CV outputs (see "Label" and "CV output" in
CONTEXT.md):

- GUI2D/Labels_Output_Words_27frames.png holds the words of the labels below
  the launch buttons of scenes 3 to 8, each of which stands for a CV output
  in clip editing, fill-in editing, landing editing, intro editing and outro
  editing. Every launch button has two lines: on top the unipolar value on
  the left and the bipolar value on the right, or in the last track the
  transitions OFF A B C D; below it the pattern. The strip holds each word
  in white, in a frame as wide as a launch button, placed within it as on the
  panel: the unipolar values and the bipolar values of tracks 1 to 7, OFF A B
  C D, then PATTERN 1 to 8. LabelsPanel.cpp draws them in the colour they
  are lit in, or grey (see Labels.h and docs/adr/0016).
- GUI2D/Transition_Diagrams_6frames.png holds the five sets of transition
  diagrams in two columns: TRANSITION alone in the first row, FILL-IN and
  LANDING in the second, INTRO and OUTRO in the third, each with its letters A to D
  and its four diagrams. An intro moves like a clip or a fill-in, towards
  the switch point; an outro like a landing, away from it. In the first
  frame all are grey; in the others one set is lit, TRANSITION in yellow,
  FILL-IN in orange, LANDING in blue, INTRO in pink or OUTRO in turquoise,
  with its diagrams in colour.

The captions of the back panel are part of its background,
GUI2D/Launchnik_Back_Panel_1frame.png, which is drawn by hand.

It also copies the CV mode switch into GUI2D.
Labels are set in Arial Bold like those of tools/make-label-strips.sh. The
layout numbers must match GUI2D/device_2D.lua.

Needs uv. Run: tools/make-cv-labels.py
"""
import shutil
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
GUI = ROOT / "GUI2D"
SOURCES = ROOT / "Image_Sources"
STOCK = ROOT.parent.parent.parent / "RE2D_Stock_Graphics_1_1"

BOLD = "/System/Library/Fonts/Supplemental/Arial Bold.ttf"

UNLIT = "#4d4d4d"
YELLOW = "#fafe07"
ORANGE = "#fe881c"
BLUE = "#0598fe"
PINK = "#fd3aa9"
TURQUOISE = "#21ffc2"

# The width of a launch button, as in tools/make-label-strips.sh.
BUTTON_WIDTH = 205

# The labels of a scene: the values on top, the pattern 32 pixels below them
# (CLabels::kPatternTop). A frame of the strip of words is high enough for
# either.
WORD_FRAME_HEIGHT = 45
VALUE_SIZE = 32
PATTERN_SIZE = 36

UNIPOLAR = ["0", "16.6", "33.3", "50", "66.6", "83.3", "100"]
BIPOLAR = ["-100", "-66.6", "-33.3", "0", "+33.3", "+66.6", "+100"]
TRANSITIONS = ["OFF", "A", "B", "C", "D"]

# The sets of transition diagrams, within a frame of their film strip: the
# frame's size, and for each set, in rows SET_PITCH pixels apart and columns
# COLUMN_PITCH pixels apart, where its heading and the middle of its letters
# go, and where its diagram is, with the middle of its four boxes
# DIAGRAM_ROWS pixels below its top. The frame sits at 211, 1711 on the front
# panel (see GUI2D/device_2D.lua).
DIAGRAMS_SIZE = (535, 1000)
SET_PITCH = 345
COLUMN_PITCH = 285
HEADING_LEFT = 16
HEADING_TOP = 9
LETTER_CENTRE = 29
DIAGRAM_LEFT = 60
DIAGRAM_TOP = 60
DIAGRAM_ROWS = [28, 92, 156, 219]
# Each set: its heading, the colour it is lit in, its diagrams lit and grey,
# and its column and row.
DIAGRAM_SETS = [
	("TRANSITION", YELLOW, "fill-in", 0, 0),
	("FILL-IN", ORANGE, "fill-in", 0, 1),
	("LANDING", BLUE, "landing", 1, 1),
	("INTRO", PINK, "fill-in", 0, 2),
	("OUTRO", TURQUOISE, "landing", 1, 2),
]


def font(path, size):
	return ImageFont.truetype(path, size)


def draw_text(draw, xy, text, fill, typeface, anchor):
	draw.text(xy, text, fill=fill, font=typeface, anchor=anchor)


def make_output_words():
	"""Every word of the labels of the CV outputs, white, in a frame as wide as
	a launch button and placed within it as on the panel, for LabelsPanel.cpp
	to draw in the colour it is lit in (see Labels.h)."""
	values = font(BOLD, VALUE_SIZE)
	patterns = font(BOLD, PATTERN_SIZE)
	frames = []

	def frame():
		image = Image.new("RGBA", (BUTTON_WIDTH, WORD_FRAME_HEIGHT))
		frames.append(image)
		return ImageDraw.Draw(image)

	for text in UNIPOLAR:
		draw_text(frame(), (0, 0), text, "white", values, "la")
	for text in BIPOLAR:
		draw_text(frame(), (BUTTON_WIDTH, 0), text, "white", values, "ra")
	# OFF A B C D, centred as a whole.
	measure = ImageDraw.Draw(Image.new("RGBA", (1, 1)))
	space = measure.textlength(" ", font=values)
	widths = [measure.textlength(word, font=values) for word in TRANSITIONS]
	x = BUTTON_WIDTH // 2 - (sum(widths) + space * (len(TRANSITIONS) - 1)) / 2
	for index, word in enumerate(TRANSITIONS):
		draw_text(frame(), (x, 0), word, "white", values, "la")
		x += widths[index] + space
	for track in range(8):
		draw_text(frame(), (BUTTON_WIDTH // 2, 0), f"PATTERN {track + 1}", "white", patterns, "ma")
	strip = Image.new("RGBA", (BUTTON_WIDTH, WORD_FRAME_HEIGHT * len(frames)))
	for index, image in enumerate(frames):
		strip.paste(image, (0, WORD_FRAME_HEIGHT * index))
	target = GUI / f"Labels_Output_Words_{len(frames)}frames.png"
	strip.save(target)
	print(f"Wrote {target.relative_to(ROOT)}")


def make_transition_diagrams():
	typeface = font(BOLD, PATTERN_SIZE)
	width, height = DIAGRAMS_SIZE
	# HEADING_TOP is where the capitals of a heading begin.
	cap_top = typeface.getbbox("T", anchor="ls")[1]
	diagrams = {
		(kind, active): Image.open(SOURCES / f"Launchnik_transition_diagrams_{kind}_{'active' if active else 'inactive'}.png").convert("RGBA")
		for kind in ("fill-in", "landing") for active in (False, True)
	}
	strip = Image.new("RGBA", (width, height * (1 + len(DIAGRAM_SETS))))
	draw = ImageDraw.Draw(strip)
	for frame in range(1 + len(DIAGRAM_SETS)):
		for index, (heading, colour, kind, column, row) in enumerate(DIAGRAM_SETS):
			lit = frame == index + 1
			left = COLUMN_PITCH * column
			top = height * frame + SET_PITCH * row
			colour = colour if lit else UNLIT
			draw_text(draw, (left + HEADING_LEFT, top + HEADING_TOP - cap_top), heading, colour, typeface, "ls")
			for letter, box in zip("ABCD", DIAGRAM_ROWS):
				draw_text(draw, (left + LETTER_CENTRE, top + DIAGRAM_TOP + box), letter, colour, typeface, "mm")
			strip.alpha_composite(diagrams[(kind, lit)], (left + DIAGRAM_LEFT, top + DIAGRAM_TOP))
	target = GUI / f"Transition_Diagrams_{1 + len(DIAGRAM_SETS)}frames.png"
	strip.save(target)
	print(f"Wrote {target.relative_to(ROOT)}")


def copy_graphics():
	shutil.copy(STOCK / "Special" / "Fader_Bypass_3frames.png", GUI / "CV_Mode_Switch_3frames.png")
	print("Copied GUI2D/CV_Mode_Switch_3frames.png")


if __name__ == "__main__":
	make_output_words()
	make_transition_diagrams()
	copy_graphics()
