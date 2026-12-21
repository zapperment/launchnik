#pragma once

// Written by tools/make-name-areas.lua from GUI2D/device_2D.lua; run that
// instead of changing this.

#include "Labels.h"

// The top-left corner of each word's frame within the display of the setup
// labels, in pixels of the panel, in the order of CLabels::kSetupWord*.
const int kSetupWordPlaceCount = 27;
const CLabels::TPlace kSetupWordPlaces[kSetupWordPlaceCount] = {
	{ 44, 0 }, // back_launch
	{ 44, 29 }, // back_pick_clip
	{ 44, 58 }, // back_edit_clip
	{ 44, 87 }, // back_fill_in
	{ 44, 116 }, // back_landing
	{ 44, 145 }, // back_intro
	{ 777, 29 }, // forward_fill_in
	{ 777, 58 }, // forward_landing
	{ 777, 87 }, // forward_intro
	{ 777, 116 }, // forward_outro
	{ 2517, 422 }, // scene1
	{ 2517, 672 }, // scene2
	{ 2517, 922 }, // scene3
	{ 2517, 1172 }, // scene4
	{ 2517, 1422 }, // scene5
	{ 2517, 1672 }, // scene6
	{ 2517, 1922 }, // scene7
	{ 2517, 2172 }, // scene8
	{ 1, 672 }, // fill_in
	{ 1, 922 }, // clear
	{ 1, 1172 }, // duplicate
	{ 1, 1422 }, // quantise
	{ 1, 2172 }, // record
	{ 2250, 2512 }, // stop
	{ 552, 2512 }, // mute
	{ 835, 2512 }, // solo
	{ 1401, 142 }, // setup
};
