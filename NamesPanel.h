#pragma once

#include "Jukebox.h"

// The display of the names of the front panel or the back panel (see Names.h
// and docs/adr/0015): draws every shown name, or its default while it is
// empty, where it belongs, the selected one in cyan, and the background of
// the name field while it is shown; a click on a name selects it and opens
// the panel's name field, or closes it. It reads the names themselves; its
// values are the setup state, how often names have changed, which name field
// is open for which name, and what the back panel's holds, which both show
// in place of the selected name until it is written, before the selection
// changes.
void DrawFrontNames(const TJBox_DisplayArgs& iArgs);
void DrawBackNames(const TJBox_DisplayArgs& iArgs);
void HandleFrontNamesGesture(TJBox_GestureArgs& ioArgs);
void HandleBackNamesGesture(TJBox_GestureArgs& ioArgs);

// Closes the name field, as any click on a button does, writing what the
// back panel's holds first.
void CloseNameField(TJBox_GestureArgs& ioArgs);

// Whether the back panel's name field is open for name number iName (see
// Names.h), given the values of name_field and name_selected: then what it
// holds stands in for the name until it is written.
bool IsPendingName(const TJBox_Value& iNameField, const TJBox_Value& iNameSelected, int iName);
