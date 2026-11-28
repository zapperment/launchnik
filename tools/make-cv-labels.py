#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = ["pillow"]
# ///
"""Builds the labels of the CV outputs (see "Label" and "CV output" in
CONTEXT.md):

- GUI2D/Labels_Output_56frames.png holds the labels below the launch buttons
  of one scene from 3 to 8, each of which stands for a CV output in clip
  editing, fill-in editing, landing editing, intro editing and outro
  editing. Every launch button has two
  lines: on top the unipolar value on the left and the bipolar value on the
  right, or in the last track the transitions OFF A B C D; below it the
  pattern. The frames are: all unlit, then in yellow, orange, blue, pink and
  turquoise each the patterns lit, the unipolar values lit with each of the five
  transitions, and the bipolar values lit with each of the five transitions.
  The six scenes share it.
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
EDITING_COLOURS = (YELLOW, ORANGE, BLUE, PINK, TURQUOISE)

# The launch buttons, as in tools/make-label-strips.sh.
TRACK_PITCH = 283
BUTTON_WIDTH = 205
LAUNCH_MARGIN = 25
LAUNCH_WIDTH = 2240

# One frame of the labels of a scene: the values on top, the pattern 32
# pixels below them.
OUTPUT_FRAME_HEIGHT = 75
PATTERN_LINE_TOP = 32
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


def output_frame(top_colour, bottom_colour, lit):
	"""One frame of a scene's labels. lit is "patterns", ("unipolar", t) or
	("bipolar", t); everything else is unlit."""
	image = Image.new("RGBA", (LAUNCH_WIDTH, OUTPUT_FRAME_HEIGHT))
	draw = ImageDraw.Draw(image)
	values = font(BOLD, VALUE_SIZE)
	patterns = font(BOLD, PATTERN_SIZE)
	kind, transition = lit if isinstance(lit, tuple) else (lit, None)
	for track in range(8):
		left = LAUNCH_MARGIN + TRACK_PITCH * track
		centre = left + BUTTON_WIDTH // 2
		if track < 7:
			draw_text(draw, (left, 0), UNIPOLAR[track], top_colour if kind == "unipolar" else UNLIT, values, "la")
			draw_text(draw, (left + BUTTON_WIDTH, 0), BIPOLAR[track], top_colour if kind == "bipolar" else UNLIT, values, "ra")
		else:
			# OFF A B C D, centred as a whole, the chosen transition lit.
			space = draw.textlength(" ", font=values)
			widths = [draw.textlength(word, font=values) for word in TRANSITIONS]
			x = centre - (sum(widths) + space * (len(TRANSITIONS) - 1)) / 2
			for index, word in enumerate(TRANSITIONS):
				colour = top_colour if transition == index else UNLIT
				draw_text(draw, (x, 0), word, colour, values, "la")
				x += widths[index] + space
		draw_text(draw, (centre, PATTERN_LINE_TOP), f"PATTERN {track + 1}", bottom_colour if kind == "patterns" else UNLIT, patterns, "ma")
	return image


def make_output_labels():
	frames = [output_frame(UNLIT, UNLIT, None)]
	for colour in EDITING_COLOURS:
		frames.append(output_frame(colour, colour, "patterns"))
		for kind in ("unipolar", "bipolar"):
			for transition in range(len(TRANSITIONS)):
				frames.append(output_frame(colour, colour, (kind, transition)))
	strip = Image.new("RGBA", (LAUNCH_WIDTH, OUTPUT_FRAME_HEIGHT * len(frames)))
	for index, frame in enumerate(frames):
		strip.paste(frame, (0, OUTPUT_FRAME_HEIGHT * index))
	target = GUI / f"Labels_Output_{len(frames)}frames.png"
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
	make_output_labels()
	make_transition_diagrams()
	copy_graphics()
