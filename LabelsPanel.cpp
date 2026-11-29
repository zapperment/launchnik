#include "LabelsPanel.h"

#include "Labels.h"
#include "Launcher.h"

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
const char* const kLaunchWords = "Labels_Launch_Words_16frames";

// The grey of an unlit label, and the editing colours: yellow, orange, blue,
// pink and turquoise.
const TJBox_Color kUnlit = JBOX_COLOR_O(77, 77, 77);
const TJBox_Color kEditingColours[CLauncher::kEditingColourCount] = {
	JBOX_COLOR_O(250, 254, 7),
	JBOX_COLOR_O(254, 136, 28),
	JBOX_COLOR_O(5, 152, 254),
	JBOX_COLOR_O(253, 58, 169),
	JBOX_COLOR_O(33, 255, 194),
};

TJBox_Color Colour(int iColour, bool iLit) {
	if (!iLit || iColour < 0 || iColour >= CLauncher::kEditingColourCount) {
		return kUnlit;
	}
	return kEditingColours[iColour];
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
	for (int index = 0; index < CLabels::kLaunchWordCount; ++index) {
		const CLabels::TLaunchWord word = CLabels::LaunchWord(index);
		const bool lit = word.fKind == CLabels::kKind_Control ? rows.fControl
			: word.fKind == CLabels::kKind_Setting ? rows.fSettings : rows.fOverlay;
		const TJBox_Float32 left = kMargin + kTrackPitch * word.fTrack - CLabels::kLaunchWordInset;
		DrawWord(words, index, left, kRowPitch * word.fScene, Colour(rows.fColour, lit));
	}
}
