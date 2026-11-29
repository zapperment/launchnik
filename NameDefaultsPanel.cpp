#include "NameDefaultsPanel.h"

#include "NameAreas.h"
#include "NameDefaults.h"

namespace {

// The areas are given in pixels of the panel; one unit of the display's
// coordinate system is five of them, the size at which the host draws its
// fonts, as in the big display.
const TJBox_Float32 kPixelsPerUnit = 5.0f;

// The track names above the launch buttons are drawn this many pixels higher
// than their area: there, unlike everywhere else, the defaults otherwise sit a
// little lower than the host draws the names (found by eye in Recon).
const TJBox_Float32 kFrontTrackNameRaise = 3.0f;

// The light grey of the names (NAME_COLOUR in hdgui_2D.lua).
const TJBox_Color kNameColour = JBOX_COLOR_O(208, 208, 208);

void DrawNameDefaults(const TJBox_DisplayArgs& iArgs, const CNameDefaults::TArea iAreas[], int iCount) {
	if (iArgs.fDisplayInfo.fParamCount < 2) {
		return;
	}
	const int setup = static_cast<int>(JBox_GetNumber(iArgs.fParams[0]));
	// Until the realtime code has said which names are empty, nothing is drawn
	// rather than a default over a name.
	const TJBox_Value emptyNames = iArgs.fParams[1];
	if (JBox_GetStringLength(emptyNames) != static_cast<TJBox_UInt32>(CNameDefaults::kNameCount)) {
		return;
	}
	char empty[CNameDefaults::kNameCount + 1];
	JBox_GetSubstring(emptyNames, 0, CNameDefaults::kNameCount, empty);
	for (int i = 0; i < iCount; ++i) {
		const CNameDefaults::TArea& area = iAreas[i];
		if (!CNameDefaults::IsShown(area, setup)) {
			continue;
		}
		if (empty[CNameDefaults::NameNumber(area)] != CNameDefaults::kEmpty) {
			continue;
		}
		char name[CNameDefaults::kDefaultNameSize];
		CNameDefaults::DefaultName(area, name);
		const bool raised = area.fKind == CNameDefaults::kKind_Track && area.fPlace == CNameDefaults::kPlace_Launch;
		const TJBox_Float32 raise = raised ? kFrontTrackNameRaise : 0.0f;
		TJBox_Text text;
		text.fRect.fLeft = area.fLeft / kPixelsPerUnit;
		text.fRect.fTop = (area.fTop - raise) / kPixelsPerUnit;
		text.fRect.fRight = area.fRight / kPixelsPerUnit;
		text.fRect.fBottom = (area.fBottom - raise) / kPixelsPerUnit;
		text.fHAlign = kJBox_HAlign_Center;
		text.fText = name;
		text.fFont = CNameDefaults::IsLarge(area) ? kJBox_Font_ArialMediumSmall : kJBox_Font_ArialSmall;
		JBox_DrawText(&text, kNameColour, nullptr);
	}
}

} // namespace

void DrawFrontNameDefaults(const TJBox_DisplayArgs& iArgs) {
	DrawNameDefaults(iArgs, kFrontNameAreas, kFrontNameAreaCount);
}

void DrawBackNameDefaults(const TJBox_DisplayArgs& iArgs) {
	DrawNameDefaults(iArgs, kBackNameAreas, kBackNameAreaCount);
}
