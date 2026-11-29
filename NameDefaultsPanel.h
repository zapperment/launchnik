#pragma once

#include "Jukebox.h"

// Draws the default names of the front panel or the back panel: for each
// name whose text widget is shown and empty, its default, where the host
// draws the name (see NameDefaults.h and docs/adr/0015). Everything it shows
// comes from the values listed for the display in hdgui_2D.lua: the setup
// state and which names are empty.
void DrawFrontNameDefaults(const TJBox_DisplayArgs& iArgs);
void DrawBackNameDefaults(const TJBox_DisplayArgs& iArgs);
