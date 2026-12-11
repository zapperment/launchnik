#include "LabelsPanel.h"

#include "Labels.h"
#include "Launcher.h"
#include "SetupWordPlaces.h"

namespace {

// Pixels of the panel, as in tools/make-label-strips.sh and
// tools/make-cv-labels.py, from the left of the first launch button's
// labels, which is where each display starts; one unit of a display's
// coordinate system is five of them.
const TJBox_Float32 kPixelsPerUnit = 5.0f;
const TJBox_Float32 kMargin = 25.0f;
const TJBox_Float32 kTrackPitch = 283.0f;
const TJBox_Float32 kRowPitch = 250.0f;

const char* const kOutputWords = "Labels_Output_Words_27frames";
const char* const kLaunchWords = "Labels_Launch_Words_31frames";
const char* const kSetupWords = "Labels_Setup_Words_27frames";

// The colours of the labels, in the order of CLabels::ELabelColour, as
// tools/make-label-strips.sh and tools/make-cv-labels.py have them.
const TJBox_Color kLabelColours[CLabels::kLabelColourCount] = {
	JBOX_COLOR_O(77, 77, 77),    // unlit
	JBOX_COLOR_O(208, 208, 208), // white
	JBOX_COLOR_O(26, 172, 8),    // green
	JBOX_COLOR_O(75, 253, 88),   // step green
	JBOX_COLOR_O(250, 254, 7),   // yellow
	JBOX_COLOR_O(255, 94, 94),   // red
	JBOX_COLOR_O(254, 136, 28),  // orange
	JBOX_COLOR_O(5, 152, 254),   // blue
	JBOX_COLOR_O(242, 37, 254),  // fuchsia
	JBOX_COLOR_O(253, 58, 169),  // pink
	JBOX_COLOR_O(33, 255, 194),  // turquoise
	JBOX_COLOR_O(30, 255, 255),  // cyan
};

TJBox_Color LabelColour(int iColour) {
	if (iColour < 0 || iColour >= CLabels::kLabelColourCount) {
		return kLabelColours[CLabels::kLabelUnlit];
	}
	return kLabelColours[iColour];
}

// An editing colour (0 yellow to 4 turquoise) if lit, otherwise grey.
TJBox_Color Colour(int iColour, bool iLit) {
	return LabelColour(iLit ? CLabels::EditingColour(iColour) : CLabels::kLabelUnlit);
}

void DrawWord(const TJBox_Image* iWords, int iWord, TJBox_Float32 iLeft, TJBox_Float32 iTop, TJBox_Color iColour) {
	TJBox_Point topLeft;
	topLeft.fX = iLeft / kPixelsPerUnit;
	topLeft.fY = iTop / kPixelsPerUnit;
	JBox_DrawAlphaImage(iWords, static_cast<TJBox_UInt16>(iWord), &topLeft, iColour);
}

int Frame(const TJBox_DisplayArgs& iArgs) {
	return iArgs.fDisplayInfo.fParamCount < 1 ? 0 : static_cast<int>(JBox_GetNumber(iArgs.fParams[0]));
}

} // namespace

void DrawOutputLabels(const TJBox_DisplayArgs& iArgs) {
	const CLabels::TOutputRow row = CLabels::OutputRow(Frame(iArgs));
	const TJBox_Image* words = JBox_LoadImage(kOutputWords, CLabels::kOutputWordCount, nullptr);
	if (words == nullptr) {
		return;
	}
	const int lastTrack = CLauncher::kTrackCount - 1;
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		const TJBox_Float32 left = kMargin + kTrackPitch * track;
		if (track < lastTrack) {
			DrawWord(words, CLabels::kFirstUnipolarWord + track, left, 0.0f, Colour(row.fColour, row.fUnipolar));
			DrawWord(words, CLabels::kFirstBipolarWord + track, left, 0.0f, Colour(row.fColour, row.fBipolar));
		}
		else {
			for (int transition = 0; transition < CLauncher::kTransitionCount; ++transition) {
				DrawWord(words, CLabels::kFirstTransitionWord + transition, left, 0.0f, Colour(row.fColour, transition == row.fTransition));
			}
		}
		DrawWord(words, CLabels::kFirstPatternWord + track, left, CLabels::kPatternTop, Colour(row.fColour, row.fPatterns));
	}
}

void DrawLaunchLabels(const TJBox_DisplayArgs& iArgs) {
	const CLabels::TLaunchRows rows = CLabels::LaunchRows(Frame(iArgs));
	const TJBox_Image* words = JBox_LoadImage(kLaunchWords, CLabels::kLaunchWordCount, nullptr);
	if (words == nullptr) {
		return;
	}
	const int frame = Frame(iArgs);
	for (int index = 0; index < CLabels::kLaunchWordCount; ++index) {
		const CLabels::TLaunchWord word = CLabels::LaunchWord(index);
		const TJBox_Float32 left = kMargin + kTrackPitch * word.fTrack - CLabels::kLaunchWordInset;
		if (word.fKind == CLabels::kKind_Quantise) {
			DrawWord(words, index, left, kRowPitch * word.fScene + CLabels::kPatternTop, LabelColour(CLabels::QuantiseWordColour(frame, index)));
			continue;
		}
		const bool lit = word.fKind == CLabels::kKind_Control ? rows.fControl
			: word.fKind == CLabels::kKind_Setting ? rows.fSettings : rows.fOverlay;
		DrawWord(words, index, left, kRowPitch * word.fScene, Colour(rows.fColour, lit));
	}
}

void DrawSetupLabels(const TJBox_DisplayArgs& iArgs) {
	static_assert(kSetupWordPlaceCount == CLabels::kSetupWordCount, "SetupWordPlaces.h is out of date");
	// One more for the zero JBox_GetSubstring adds.
	char bytes[CLabels::kSetupWordCount + 1];
	int length = 0;
	if (iArgs.fDisplayInfo.fParamCount >= 1) {
		const TJBox_UInt32 stored = JBox_GetStringLength(iArgs.fParams[0]);
		if (stored == static_cast<TJBox_UInt32>(CLabels::kSetupWordCount)) {
			JBox_GetSubstring(iArgs.fParams[0], 0, stored, bytes);
			length = CLabels::kSetupWordCount;
		}
	}
	int colours[CLabels::kSetupWordCount];
	CLabels::DecodeSetup(bytes, length, colours);
	const TJBox_Image* words = JBox_LoadImage(kSetupWords, CLabels::kSetupWordCount, nullptr);
	if (words == nullptr) {
		return;
	}
	for (int word = 0; word < CLabels::kSetupWordCount; ++word) {
		DrawWord(words, word, kSetupWordPlaces[word].fLeft, kSetupWordPlaces[word].fTop, LabelColour(colours[word]));
	}
}
