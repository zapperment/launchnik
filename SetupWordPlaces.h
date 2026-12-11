#pragma once

// Written by tools/make-name-areas.lua from GUI2D/device_2D.lua; run that
// instead of changing this.

#include "Labels.h"

// The top-left corner of each word's frame within the display of the setup
// labels, in pixels of the panel, in the order of CLabels::kSetupWord*.
const int kSetupWordPlaceCount = 27;
const CLabels::TPlace kSetupWordPlaces[kSetupWordPlaceCount] = {
	{ 239, 0 }, // back_launch
	{ 239, 29 }, // back_pick_clip
	{ 239, 58 }, // back_edit_clip
	{ 239, 87 }, // back_fill_in
	{ 239, 116 }, // back_landing
	{ 239, 145 }, // back_intro
	{ 972, 29 }, // forward_fill_in
	{ 972, 58 }, // forward_landing
	{ 972, 87 }, // forward_intro
	{ 972, 116 }, // forward_outro
	{ 2712, 422 }, // scene1
	{ 2712, 672 }, // scene2
	{ 2712, 922 }, // scene3
	{ 2712, 1172 }, // scene4
	{ 2712, 1422 }, // scene5
	{ 2712, 1672 }, // scene6
	{ 2712, 1922 }, // scene7
	{ 2712, 2172 }, // scene8
	{ 196, 1672 }, // fill_in
	{ 196, 922 }, // clear
	{ 196, 1172 }, // duplicate
	{ 196, 1422 }, // quantise
	{ 196, 2172 }, // record
	{ 2445, 2512 }, // stop
	{ 747, 2512 }, // mute
	{ 1030, 2512 }, // solo
	{ 3, 2295 }, // setup
};
