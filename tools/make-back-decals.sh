#!/bin/sh
# Copies the decoration of the folded back panel from Image_Sources into GUI2D:
# the small logo, centred on a transparent canvas whose sides are multiples of
# 5 pixels, the only sizes RE2DRender accepts. The back panel's decorations are
# part of its background, GUI2D/Launchnik_Back_Panel_1frame.png.
#
# Needs ImageMagick.
set -e
cd "$(dirname "$0")/.."

decal() {
	magick "Image_Sources/$1.png" -background none -gravity center -extent "$2" +repage "PNG32:GUI2D/$1.png"
	echo "Wrote GUI2D/$1.png"
}

decal Launchnik_Logo_small 235x95
