#!/bin/sh
# Builds the film strips of the labels below the launch buttons and the scene
# buttons, and beside the back button and the forward button (see "Label" in
# CONTEXT.md):
#
# - GUI2D/Labels_Launch_Words_31frames.png holds the words of the labels of the
#   launch buttons in scenes 1 and 2, white, each in a frame wider than a
#   launch button and centred on it: SET/CLEAR, the colours of scene
#   1, those of scene 2, then 1 BAR PATT, then the second line of quantise
#   setup: TRIPLETS, 1/32 to 1 BAR and OFF/ON/AUTO for scene 1, 53% to 75% and
#   SHUFFLE for scene 2. LabelsPanel.cpp draws them in the colour they are lit
#   in, or grey (see Labels.h and docs/adr/0016): SET/CLEAR in every launch
#   button's editing, the colours only while there is something to set up, 1
#   BAR PATT, the one-bar pattern switch of a fill-in, a landing, an intro or
#   an outro, only in their editing; the words of quantise setup cyan in it
#   where a press does something, and the quantisation chosen white in launch
#   mode and quantise mode. The labels of the
#   CV outputs in scenes 3 to 8 are made by tools/make-cv-labels.py.
# - GUI2D/Labels_Setup_Words_27frames.png holds the words of the labels of the
#   scene buttons, of the lines beside the back button and the forward button,
#   and of the captions of the side buttons, the function select buttons and
#   the setup button, white, each in a frame of 300 by 30 pixels. LabelsPanel.cpp
#   draws them in the colour CLabels::SetupColours gives:
#   - a scene label unlit, white for the length chosen, or green in clip
#     picking;
#   - one line beside the back button lit at a time, the step it goes back
#     to: LAUNCH in white, PICK CLIP in green, EDIT CLIP in yellow, SET
#     FILL-IN in orange, SET LANDING in blue, SET INTRO in pink; likewise
#     beside the forward button SET FILL-IN in orange, SET LANDING in blue,
#     SET INTRO in pink, SET OUTRO in turquoise;
#   - FILL-IN white, or orange while held;
#   - CLEAR, DUPLICATE and QUANTISE white in launch mode, otherwise dark grey,
#     or red, fuchsia and turquoise in their own modes; QUANTISE also white in
#     clip picking and cyan in quantise setup, and dark grey while no track
#     is in Rec'n'Run mode;
#   - RECORD dark grey where a press cannot start recording (also while no
#     track can record), otherwise white, or red in record mode, while armed
#     and while recording;
#   - STOP, MUTE and SOLO white, or red, yellow and blue while chosen;
#   - SETUP white in launch mode, otherwise dark grey or the mode colour of
#     the step.
#   Every lit or unlit form of these labels looks exactly as the lamps with a
#   frame for each showed it before (see docs/adr/0016).
# - GUI2D/Side_Button_Clear_8frames.png, Side_Button_Duplicate_8frames.png
#   and Side_Button_Quantise_8frames.png hold the clear button, the duplicate
#   button and the quantise button, a frame for each of launch mode, setup
#   mode and record mode, clear mode, duplicate mode, quantise mode, quantise
#   setup, clip picking with a track in Rec'n'Run mode and launch mode
#   without one (CLauncher::ESideButtonsFrame), cut from
#   Side_Button_29frames.png: dim white, unlit, then vibrant red for the
#   clear button in clear mode, vibrant fuchsia for the duplicate button in
#   duplicate mode, vibrant turquoise for the quantise button in quantise
#   mode and vibrant cyan in quantise setup, the quantise button dim white
#   in clip picking, and the quantise button unlit in launch mode without a
#   track in Rec'n'Run mode.
# - GUI2D/Side_Button_Record_6frames.png holds the record button itself, a
#   frame for each record state, cut from Side_Button_29frames.png: unlit
#   twice (inactive, no track that can record), dim white, vibrant red three
#   times.
#
# The words are set in Arial Bold, capitals 26 pixels high, those beside the
# back button and the forward button 20 pixels high. Where each word stands
# on the panel is in GUI2D/device_2D.lua; the colours are in LabelsPanel.cpp
# and tools/make-cv-labels.py.
#
# Needs ImageMagick.
set -e
cd "$(dirname "$0")/.."

FONT="/System/Library/Fonts/Supplemental/Arial Bold.ttf"
POINTSIZE=36

# The lines beside the back button and the forward button are smaller than
# the other labels, so that six lines fit beside a button.
STEP_POINTSIZE=27

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

# The words of the labels of the launch buttons, in the order of
# CLabels::LaunchWord, with "|" for a space. A frame is 260 pixels wide, room
# enough for TURQUOISE, and starts 28 pixels left of its button
# (CLabels::kLaunchWordInset), so that its middle is the button's.
LAUNCH_WORDS="SET/CLEAR WHITE RED ORANGE YELLOW LIME GREEN TURQUOISE CYAN LIGHT|BLUE BLUE DARK|BLUE PURPLE FUCHSIA PINK 1|BAR|PATT TRIPLETS 1/32 1/16 1/8 1/4 1/2 1|BAR OFF/ON/AUTO 53% 56% 60% 65% 70% 75% SHUFFLE"
LAUNCH_WORD_SIZE=260x30
index=0
for word in $LAUNCH_WORDS; do
	magick -size "$LAUNCH_WORD_SIZE" xc:none -font "$FONT" -pointsize "$POINTSIZE" -fill white -gravity north \
		-annotate +0+0 "$(echo "$word" | tr '|' ' ')" "PNG32:$WORK/word$(printf '%02d' "$index").png"
	index=$((index + 1))
done
magick "$WORK"/word*.png -background none -append +repage "PNG32:GUI2D/Labels_Launch_Words_${index}frames.png"
echo "Wrote GUI2D/Labels_Launch_Words_${index}frames.png"

# The words of the setup labels and captions, in the order of
# CLabels::kSetupWord*, each white in a frame of 300 by 30 pixels, placed in
# it as it stands on the panel (see setup_label_words in GUI2D/device_2D.lua):
# - the lines beside the back button, aligned on the right, and those beside
#   the forward button, aligned on the left, with "|" for a space;
# - the labels of the scene buttons and the captions of the side buttons and
#   the function select buttons, centred;
# - SETUP, aligned on the right and centred vertically.
SETUP_WORD_SIZE=300x30
BACK_WORDS="LAUNCH PICK|CLIP EDIT|CLIP SET|FILL-IN SET|LANDING SET|INTRO"
FORWARD_WORDS="SET|FILL-IN SET|LANDING SET|INTRO SET|OUTRO"
CENTRED_WORDS="16|BARS 8|BARS 4|BARS 2|BARS 1|BAR 1/2|BAR 1|BEAT IMMEDIATE FILL-IN CLEAR DUPLICATE QUANTISE RECORD STOP MUTE SOLO"
index=0
setup_word() {
	magick -size "$SETUP_WORD_SIZE" xc:none -font "$FONT" -fill white "$@" "PNG32:$WORK/setup$(printf '%02d' "$index").png"
	index=$((index + 1))
}
for word in $BACK_WORDS; do
	setup_word -pointsize "$STEP_POINTSIZE" -gravity northeast -annotate +0+0 "$(echo "$word" | tr '|' ' ')"
done
for word in $FORWARD_WORDS; do
	setup_word -pointsize "$STEP_POINTSIZE" -gravity northwest -annotate +0+0 "$(echo "$word" | tr '|' ' ')"
done
for word in $CENTRED_WORDS; do
	setup_word -pointsize "$POINTSIZE" -gravity north -annotate +0+0 "$(echo "$word" | tr '|' ' ')"
done
# SETUP is 118 by 26 pixels when trimmed.
magick -size 300x80 xc:none -font "$FONT" -pointsize "$POINTSIZE" -fill white -annotate +10+50 SETUP -trim +repage \
	-background none -gravity east -extent "$SETUP_WORD_SIZE" "PNG32:$WORK/setup$(printf '%02d' "$index").png"
index=$((index + 1))
magick "$WORK"/setup*.png -background none -append +repage "PNG32:GUI2D/Labels_Setup_Words_${index}frames.png"
echo "Wrote GUI2D/Labels_Setup_Words_${index}frames.png"

# The frames of Side_Button_29frames.png are 135 pixels high: 0 is unlit, 1
# dim white, 4 vibrant red, 14 vibrant turquoise, 16 vibrant cyan, 26 vibrant
# fuchsia. side_button_strip cuts the
# frames given out of it, in order, into the file given first.
side_button_strip() {
	target=$1
	shift
	index=0
	for frame in "$@"; do
		magick GUI2D/Side_Button_29frames.png -crop "130x135+0+$((frame * 135))" +repage "PNG32:$WORK/lamp$index.png"
		index=$((index + 1))
	done
	magick "$WORK"/lamp[0-$((index - 1))].png -background none -append +repage "PNG32:$target"
	rm "$WORK"/lamp*.png
	echo "Wrote $target"
}
side_button_strip GUI2D/Side_Button_Clear_8frames.png 1 0 4 0 0 0 0 1
side_button_strip GUI2D/Side_Button_Duplicate_8frames.png 1 0 0 26 0 0 0 1
side_button_strip GUI2D/Side_Button_Quantise_8frames.png 1 0 0 0 14 16 1 0
side_button_strip GUI2D/Side_Button_Record_6frames.png 0 0 1 4 4 4
