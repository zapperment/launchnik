#pragma once

#include "Jukebox.h"

// Draws the labels of one CV output's row, or of the launch buttons in scenes
// 1 and 2, from small film strips of their words, each in the colour it is
// lit in or grey (see Labels.h and docs/adr/0016). The display's only value
// is the frame number the realtime code writes for its row.
void DrawOutputLabels(const TJBox_DisplayArgs& iArgs);
void DrawLaunchLabels(const TJBox_DisplayArgs& iArgs);
// Draws the labels of the scene buttons, the lines beside the back button and
// the forward button, and the captions of the side buttons, the function
// select buttons and the setup button, from one film strip of their words.
// The display's only value is the realtime string setup_labels, the colour of
// each word (see CLabels::EncodeSetup).
void DrawSetupLabels(const TJBox_DisplayArgs& iArgs);
