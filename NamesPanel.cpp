#include "NamesPanel.h"

#include "NameAreas.h"
#include "Names.h"
#include "Tags.h"

#include <cstring>

namespace {

// The areas are given in pixels of the panel; one unit of the display's
// coordinate system is five of them, the size at which the host draws its
// fonts, as in the big display.
const TJBox_Float32 kPixelsPerUnit = 5.0f;

// The track names above the launch buttons are drawn this many pixels higher
// than their area: there, unlike everywhere else, the names otherwise sit a
// little lower than the host drew them in a text widget (found by eye in
// Recon).
const TJBox_Float32 kFrontTrackNameRaise = 3.0f;

// The light grey of the names, the cyan of the big display's text for the
// selected name and the name field's frame (its text is FIELD_COLOUR in
// hdgui_2D.lua), and the name field's background.
const TJBox_Color kNameColour = JBOX_COLOR_O(208, 208, 208);
const TJBox_Color kSelectedColour = JBOX_COLOR_O(0, 179, 179);
const TJBox_Color kFieldColour = JBOX_COLOR_O(20, 20, 20);
// A darker cyan for what an empty name field says.
const TJBox_Color kHintColour = JBOX_COLOR_O(0, 128, 128);
// The width of the frame of the name field and the selected name, in units.
const TJBox_Float32 kFrameWidth = 0.6f;

// A name is drawn cut off after this many bytes; an area has room for far
// fewer characters. One longer than kMaxEntryLength cannot be edited in the
// back panel's name field.
const TJBox_UInt32 kMaxNameLength = 96;
const TJBox_UInt32 kMaxEntryLength = 1024;

// The values of both displays, in the order of NAMES_VALUES in hdgui_2D.lua.
const TJBox_UInt32 kParam_Setup = 0;
const TJBox_UInt32 kParam_NameField = 2;
const TJBox_UInt32 kParam_NameSelected = 3;
const TJBox_UInt32 kParam_NameEntry = 4;
const TJBox_UInt32 kParamCount = 5;

TJBox_Rect Rect(TJBox_Float32 iLeft, TJBox_Float32 iTop, TJBox_Float32 iRight, TJBox_Float32 iBottom) {
	TJBox_Rect rect;
	rect.fLeft = iLeft / kPixelsPerUnit;
	rect.fTop = iTop / kPixelsPerUnit;
	rect.fRight = iRight / kPixelsPerUnit;
	rect.fBottom = iBottom / kPixelsPerUnit;
	return rect;
}

CNames::TSelection LoadSelection(const TJBox_Value iParams[]) {
	CNames::TSelection selection;
	selection.fField = static_cast<CNames::TField>(static_cast<int>(JBox_GetNumber(iParams[kParam_NameField])));
	selection.fName = static_cast<int>(JBox_GetNumber(iParams[kParam_NameSelected]));
	return selection;
}

// A string cut off after kMaxNameLength bytes without leaving part of a UTF-8
// character at the end. Returns false for an empty one.
bool LoadText(const TJBox_Value& iValue, char oText[]) {
	TJBox_UInt32 length = JBox_GetStringLength(iValue);
	if (length > kMaxNameLength) {
		length = kMaxNameLength;
	}
	JBox_GetSubstring(iValue, 0, length, oText);
	oText[length] = '\0';
	if (length == kMaxNameLength) {
		while (length > 0 && (static_cast<unsigned char>(oText[length - 1]) & 0xC0) == 0x80) {
			--length;
		}
		if (length > 0 && (static_cast<unsigned char>(oText[length - 1]) & 0x80) != 0) {
			--length;
		}
		oText[length] = '\0';
	}
	return length > 0;
}

TJBox_Value LoadNameValue(TJBox_ObjectRef iCustomProps, int iName) {
	return JBox_LoadMOMPropertyByTag(iCustomProps, static_cast<TJBox_Tag>(CNames::NameTag(iName)));
}

// A black box with a cyan frame, as the name field and the selected name are
// drawn in; the frame lies just inside the box.
void DrawBox(TJBox_Float32 iLeft, TJBox_Float32 iTop, TJBox_Float32 iRight, TJBox_Float32 iBottom) {
	const TJBox_Rect rect = Rect(iLeft, iTop, iRight, iBottom);
	const TJBox_PathStyle fill = { 0.0f, kJBox_Cap_Butt, kJBox_Join_Miter };
	JBox_DrawRect(&rect, kFieldColour, &fill, nullptr);
	const TJBox_Float32 inset = kFrameWidth / 2.0f;
	const TJBox_Rect frameRect = { rect.fLeft + inset, rect.fTop + inset, rect.fRight - inset, rect.fBottom - inset };
	const TJBox_PathStyle frame = { kFrameWidth, kJBox_Cap_Butt, kJBox_Join_Miter };
	JBox_DrawRect(&frameRect, kSelectedColour, &frame, nullptr);
}

// What the name field says while the name is empty, centred in it in the
// font of its text.
void DrawFieldHint(const CNames::TRect& iField, const char* iHint) {
	TJBox_Text text;
	text.fRect = Rect(iField.fLeft, iField.fTop, iField.fRight, iField.fBottom);
	text.fHAlign = kJBox_HAlign_Center;
	text.fText = iHint;
	text.fFont = kJBox_Font_ArialMediumSmall;
	JBox_DrawText(&text, kHintColour, nullptr);
}

// The name, centred in its area and cut off at both ends if it is too long,
// as a text widget of the host shows it.
void DrawName(const char* iName, const CNames::TArea& iArea, TJBox_Color iColour) {
	const bool raised = iArea.fKind == CNames::kKind_Track && iArea.fPlace == CNames::kPlace_Launch;
	const TJBox_Float32 raise = raised ? kFrontTrackNameRaise : 0.0f;
	const TJBox_Rect area = Rect(iArea.fLeft, iArea.fTop, iArea.fRight, iArea.fBottom);
	TJBox_ClipRegion region;
	region.fRectangles = &area;
	region.fRectangleCount = 1;
	region.fPaths = nullptr;
	region.fPathCount = 0;
	JBox_SetClip(&region, nullptr, true);

	TJBox_Text text;
	text.fRect = Rect(iArea.fLeft, iArea.fTop - raise, iArea.fRight, iArea.fBottom - raise);
	text.fHAlign = kJBox_HAlign_Center;
	text.fText = iName;
	text.fFont = CNames::IsLarge(iArea) ? kJBox_Font_ArialMediumSmall : kJBox_Font_ArialSmall;
	JBox_DrawText(&text, iColour, nullptr);

	JBox_SetClip(nullptr, nullptr, true);
}

// Every shown name, the selected one in cyan in a box like the name field's,
// and the name field's box while it is shown. What the back panel's name field holds
// stands in for the selected name on both panels until it is written, or its
// default if it is empty.
void DrawNames(const TJBox_DisplayArgs& iArgs, const CNames::TArea iAreas[], int iCount, const CNames::TRect& iField, CNames::TField iPanel) {
	if (iArgs.fDisplayInfo.fParamCount < kParamCount) {
		return;
	}
	const int setup = static_cast<int>(JBox_GetNumber(iArgs.fParams[kParam_Setup]));
	const CNames::TSelection selection = LoadSelection(iArgs.fParams);
	if (selection.fField == iPanel) {
		DrawBox(iField.fLeft, iField.fTop, iField.fRight, iField.fBottom);
	}
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	if (selection.fField == iPanel) {
		// The field shows the name, or nothing while it is empty: then the
		// hint shows through it.
		const TJBox_Value shown = iPanel == CNames::kField_Back ? iArgs.fParams[kParam_NameEntry] : LoadNameValue(customProps, selection.fName);
		if (JBox_GetStringLength(shown) == 0) {
			DrawFieldHint(iField, CNames::FieldHint(selection.fName));
		}
	}
	for (int i = 0; i < iCount; ++i) {
		const CNames::TArea& area = iAreas[i];
		if (!CNames::IsShown(area, setup)) {
			continue;
		}
		const int number = CNames::NameNumber(area);
		const bool pending = CNames::IsSelected(selection, CNames::kField_Back, number);
		const TJBox_Value value = pending ? iArgs.fParams[kParam_NameEntry] : LoadNameValue(customProps, number);
		char name[kMaxNameLength + 1];
		if (!LoadText(value, name)) {
			CNames::DefaultName(area, name);
		}
		const bool selected = CNames::IsSelected(selection, iPanel, area);
		if (selected) {
			// On the back panel, a track name's box reaches 15 pixels above its
			// area, which is barely higher than its text, and 27 below.
			const bool tall = area.fKind == CNames::kKind_Track && area.fPlace == CNames::kPlace_Back;
			const TJBox_Float32 above = tall ? 15.0f : 0.0f;
			const TJBox_Float32 below = tall ? 27.0f : 0.0f;
			DrawBox(area.fLeft, area.fTop - above, area.fRight, area.fBottom + below);
		}
		DrawName(name, area, selected ? kSelectedColour : kNameColour);
	}
}

// Writes what the back panel's name field holds to the selected name, unless
// it is the same: one step of the undo history, named after the change of
// the name unless the click already names one.
void WriteNameEntry(TJBox_GestureArgs& ioArgs, TJBox_ObjectRef iCustomProps, int iName) {
	const TJBox_Value entry = JBox_LoadMOMPropertyByTag(iCustomProps, kCustomPropsTag_NameEntry);
	const TJBox_Value current = LoadNameValue(iCustomProps, iName);
	const TJBox_UInt32 length = JBox_GetStringLength(entry);
	char text[kMaxEntryLength];
	char currentText[kMaxEntryLength];
	if (length > kMaxEntryLength) {
		return;
	}
	JBox_GetSubstring(entry, 0, length, text);
	if (JBox_GetStringLength(current) == length) {
		JBox_GetSubstring(current, 0, length, currentText);
		if (std::memcmp(text, currentText, length) == 0) {
			return;
		}
	}
	JBox_StoreMOMPropertyStringTag(iCustomProps, static_cast<TJBox_Tag>(CNames::NameTag(iName)), length, reinterpret_cast<const TJBox_UInt8*>(text));
	if (ioArgs.fGestureNameKey == nullptr) {
		ioArgs.fGestureNameKey = "gesture_rename";
	}
}

// Puts a name into the back panel's name field.
void LoadNameEntry(TJBox_ObjectRef iCustomProps, int iName) {
	const TJBox_Value value = LoadNameValue(iCustomProps, iName);
	TJBox_UInt32 length = JBox_GetStringLength(value);
	if (length > kMaxEntryLength) {
		length = kMaxEntryLength;
	}
	char text[kMaxEntryLength];
	JBox_GetSubstring(value, 0, length, text);
	JBox_StoreMOMPropertyStringTag(iCustomProps, kCustomPropsTag_NameEntry, length, reinterpret_cast<const TJBox_UInt8*>(text));
}

void HandleNamesGesture(TJBox_GestureArgs& ioArgs, const CNames::TArea iAreas[], int iCount, const CNames::TRect& iField, CNames::TField iPanel) {
	const bool back = iPanel == CNames::kField_Back;
	if (ioArgs.fCall != kJBox_OnTap || ioArgs.fTap != kJBox_TapRegular
		|| ioArgs.fDisplayInfo.fParamCount < kParamCount) {
		return;
	}
	const TJBox_Float32 x = ioArgs.fStartState.fPoint.fX * kPixelsPerUnit;
	const TJBox_Float32 y = ioArgs.fStartState.fPoint.fY * kPixelsPerUnit;
	// A click on the name field is the field's own.
	if (x >= iField.fLeft && x < iField.fRight && y >= iField.fTop && y < iField.fBottom) {
		return;
	}
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	const int setup = static_cast<int>(JBox_GetNumber(ioArgs.fParams[kParam_Setup]));
	const CNames::TArea* area = CNames::AreaAt(iAreas, iCount, setup, x, y);
	const CNames::TSelection before = LoadSelection(ioArgs.fParams);
	const CNames::TSelection after = CNames::Click(before, iPanel, area);
	// Whatever the back panel's name field holds is written before the
	// selection changes, wherever the click is.
	if (before.fField == CNames::kField_Back) {
		WriteNameEntry(ioArgs, customProps, before.fName);
	}
	if (back && after.fField == CNames::kField_Back) {
		LoadNameEntry(customProps, after.fName);
	}
	ioArgs.fParams[kParam_NameField] = JBox_MakeNumber(after.fField);
	ioArgs.fParams[kParam_NameSelected] = JBox_MakeNumber(after.fName);
	ioArgs.fConsumeFlag = area != nullptr;
}

} // namespace

void DrawFrontNames(const TJBox_DisplayArgs& iArgs) {
	DrawNames(iArgs, kFrontNameAreas, kFrontNameAreaCount, kFrontNameField, CNames::kField_Front);
}

void DrawBackNames(const TJBox_DisplayArgs& iArgs) {
	DrawNames(iArgs, kBackNameAreas, kBackNameAreaCount, kBackNameField, CNames::kField_Back);
}

void HandleFrontNamesGesture(TJBox_GestureArgs& ioArgs) {
	HandleNamesGesture(ioArgs, kFrontNameAreas, kFrontNameAreaCount, kFrontNameField, CNames::kField_Front);
}

void HandleBackNamesGesture(TJBox_GestureArgs& ioArgs) {
	HandleNamesGesture(ioArgs, kBackNameAreas, kBackNameAreaCount, kBackNameField, CNames::kField_Back);
}

void CloseNameField(TJBox_GestureArgs& ioArgs) {
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	const int field = static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_NameField)));
	if (field == CNames::kField_None) {
		return;
	}
	if (field == CNames::kField_Back) {
		const int name = static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_NameSelected)));
		WriteNameEntry(ioArgs, customProps, name);
	}
	JBox_StoreMOMPropertyByTag(customProps, kCustomPropsTag_NameField, JBox_MakeNumber(CNames::kField_None));
}

bool IsPendingName(const TJBox_Value& iNameField, const TJBox_Value& iNameSelected, int iName) {
	CNames::TSelection selection;
	selection.fField = static_cast<CNames::TField>(static_cast<int>(JBox_GetNumber(iNameField)));
	selection.fName = static_cast<int>(JBox_GetNumber(iNameSelected));
	return CNames::IsSelected(selection, CNames::kField_Back, iName);
}
