#pragma once

#include "Jukebox.h"

// The click handler of the front panel. The launch buttons, the scene buttons,
// the function buttons, the function select buttons, the setup button, the
// clear button, the duplicate button, the quantise button, the record button,
// the back button, the forward button and the fill-in button are lamps with a
// transparent display on top; a click on a display
// ends up here, where the rules in CPress decide which property it changes.

// Identifiers of the displays, as given in hdgui_2D.lua.
const TJBox_DisplayID kDisplayID_Grid = 1;
const TJBox_DisplayID kDisplayID_SetupButton = 2;
const TJBox_DisplayID kDisplayID_SceneButtons = 3;
const TJBox_DisplayID kDisplayID_BackButton = 4;
const TJBox_DisplayID kDisplayID_FillInButton = 5;
const TJBox_DisplayID kDisplayID_ForwardButton = 6;
const TJBox_DisplayID kDisplayID_FunctionButtons = 7;
// One display for each function select button, numbered from here by
// function as in Launcher.h: stop, mute, solo.
const TJBox_DisplayID kDisplayID_FirstFunctionSelectButton = 8;
const TJBox_DisplayID kDisplayID_ClearButton = 11;
const TJBox_DisplayID kDisplayID_DuplicateButton = 12;
// The logo, on the front panel and on the folded front panel.
const TJBox_DisplayID kDisplayID_Logo = 13;
const TJBox_DisplayID kDisplayID_FoldedLogo = 14;
// The big display, which is drawn by BigDisplayPanel.cpp and takes no clicks.
const TJBox_DisplayID kDisplayID_BigDisplay = 15;
// An invisible strip at the foot of the front panel that stands for every
// track's live state and the keyboard's controls and switches: the host wants
// a widget on the front panel for every Remote item. It takes no clicks.
const TJBox_DisplayID kDisplayID_Keyboard = 16;
// The displays of the names on the front panel and the back panel, drawn by
// NamesPanel.cpp, which take the clicks on the names (see docs/adr/0015).
const TJBox_DisplayID kDisplayID_FrontNames = 17;
const TJBox_DisplayID kDisplayID_BackNames = 18;
// The labels below the launch buttons: all six rows of the CV outputs share
// one id (see LabelsPanel.h).
const TJBox_DisplayID kDisplayID_OutputLabels = 19;
const TJBox_DisplayID kDisplayID_LaunchLabels = 20;
// The record button.
const TJBox_DisplayID kDisplayID_RecordButton = 21;
// The quantise button.
const TJBox_DisplayID kDisplayID_QuantiseButton = 22;
// The labels of the scene buttons, the lines beside the back button and the
// forward button, and the captions of the side buttons, the function select
// buttons and the setup button (see LabelsPanel.h). It lies below every
// display that takes clicks and takes none itself.
const TJBox_DisplayID kDisplayID_SetupLabels = 23;

void HandlePanelGesture(TJBox_GestureArgs& iArgs);

// Tells the host which property each part of a display stands for, so that it
// offers automation, Remote Override and alt-click there: every launch button
// and every function button stands for its track's selection, in every mode
// and function, and the fill-in button for the fill-in property. The other
// displays stand for no automatable property.
void SetUpPanelDisplay(const TJBox_DisplayArgs& iArgs);
