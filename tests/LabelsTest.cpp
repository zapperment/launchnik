// Command-line tests for which labels below the launch buttons are lit, and
// for the strips of their words. Run with tests/run.sh, from the root of the
// Rack Extension.

#include "../Labels.h"
#include "../Launcher.h"

#include "Check.h"

#include <cstdio>

namespace {

typedef CLabels L;

// The frames of CLauncher::GetOutputLabelsFrame.
int OutputFrame(int iColour, int iLit) {
	return 1 + iColour * CLauncher::kOutputLabelsFramesPerColour + iLit;
}

void TestAnUnlitOutputRowLightsNothing() {
	const L::TOutputRow row = L::OutputRow(0);
	CHECK(row.fColour == -1);
	CHECK(!row.fPatterns && !row.fUnipolar && !row.fBipolar);
	CHECK(row.fTransition == -1);
}

void TestOutputRowsLightPatternsOrValuesWithATransition() {
	for (int colour = 0; colour < CLauncher::kEditingColourCount; ++colour) {
		const L::TOutputRow patterns = L::OutputRow(OutputFrame(colour, 0));
		CHECK(patterns.fColour == colour);
		CHECK(patterns.fPatterns && !patterns.fUnipolar && !patterns.fBipolar);
		CHECK(patterns.fTransition == -1);
		for (int transition = 0; transition < CLauncher::kTransitionCount; ++transition) {
			const L::TOutputRow unipolar = L::OutputRow(OutputFrame(colour, 1 + transition));
			CHECK(unipolar.fColour == colour);
			CHECK(!unipolar.fPatterns && unipolar.fUnipolar && !unipolar.fBipolar);
			CHECK(unipolar.fTransition == transition);
			const L::TOutputRow bipolar = L::OutputRow(OutputFrame(colour, 1 + CLauncher::kTransitionCount + transition));
			CHECK(bipolar.fColour == colour);
			CHECK(!bipolar.fPatterns && !bipolar.fUnipolar && bipolar.fBipolar);
			CHECK(bipolar.fTransition == transition);
		}
	}
	CHECK(OutputFrame(CLauncher::kEditingColourCount, 0) == CLauncher::kOutputLabelsFrameCount);
	CHECK(L::OutputRow(CLauncher::kOutputLabelsFrameCount).fColour == -1);
}

void TestLaunchRowsLightSetClearThenEverything() {
	const L::TLaunchRows unlit = L::LaunchRows(0);
	CHECK(unlit.fColour == -1);
	CHECK(!unlit.fControl && !unlit.fSettings && !unlit.fOverlay);
	for (int colour = 0; colour < CLauncher::kEditingColourCount; ++colour) {
		const L::TLaunchRows control = L::LaunchRows(1 + 2 * colour);
		CHECK(control.fColour == colour);
		CHECK(control.fControl && !control.fSettings && !control.fOverlay);
		const L::TLaunchRows all = L::LaunchRows(2 + 2 * colour);
		CHECK(all.fColour == colour);
		CHECK(all.fControl && all.fSettings);
		// 1 BAR PATT is lit for all but a clip, which is edited in yellow.
		CHECK(all.fOverlay == (colour > 0));
	}
	CHECK(L::LaunchRows(CLauncher::kLaunchLabelsFrameCount).fColour == -1);
}

void TestLaunchWordsBelongToTheirButtons() {
	CHECK(L::LaunchWord(0).fKind == L::kKind_Control);
	CHECK(L::LaunchWord(0).fTrack == 7 && L::LaunchWord(0).fScene == 0);
	CHECK(L::LaunchWord(1).fKind == L::kKind_Setting);
	CHECK(L::LaunchWord(1).fTrack == 0 && L::LaunchWord(1).fScene == 0);
	CHECK(L::LaunchWord(7).fTrack == 6 && L::LaunchWord(7).fScene == 0);
	CHECK(L::LaunchWord(8).fTrack == 0 && L::LaunchWord(8).fScene == 1);
	CHECK(L::LaunchWord(14).fTrack == 6 && L::LaunchWord(14).fScene == 1);
	CHECK(L::LaunchWord(15).fKind == L::kKind_Overlay);
	CHECK(L::LaunchWord(15).fTrack == 7 && L::LaunchWord(15).fScene == 1);
	// Every launch button of scenes 1 and 2 has exactly one word.
	int words[CLauncher::kTrackCount][2] = {};
	for (int index = 0; index < L::kLaunchWordCount; ++index) {
		const L::TLaunchWord word = L::LaunchWord(index);
		++words[word.fTrack][word.fScene];
	}
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(words[track][0] == 1 && words[track][1] == 1);
	}
}

void TestOutputWordsComeInOrder() {
	CHECK(L::kFirstBipolarWord == L::kFirstUnipolarWord + CLauncher::kTrackCount - 1);
	CHECK(L::kFirstTransitionWord == L::kFirstBipolarWord + CLauncher::kTrackCount - 1);
	CHECK(L::kFirstPatternWord == L::kFirstTransitionWord + CLauncher::kTransitionCount);
	CHECK(L::kOutputWordCount == L::kFirstPatternWord + CLauncher::kTrackCount);
}

// The width and height of a PNG, from its header.
bool ImageSize(const char* iPath, int& oWidth, int& oHeight) {
	std::FILE* file = std::fopen(iPath, "rb");
	if (file == nullptr) {
		return false;
	}
	unsigned char header[24];
	const bool read = std::fread(header, 1, sizeof(header), file) == sizeof(header);
	std::fclose(file);
	if (!read) {
		return false;
	}
	oWidth = (header[16] << 24) | (header[17] << 16) | (header[18] << 8) | header[19];
	oHeight = (header[20] << 24) | (header[21] << 16) | (header[22] << 8) | header[23];
	return true;
}

// The strips are written by the tools; their frames must be as many and as
// large as LabelsPanel.cpp expects, in multiples of 5 pixels for RE2DRender.
void TestTheStripsOfWordsHaveTheirFrames() {
	int width = 0;
	int height = 0;
	CHECK(ImageSize("GUI2D/Labels_Output_Words_27frames.png", width, height));
	CHECK(L::kOutputWordCount == 27);
	CHECK(width == 205 && height == 27 * 45);
	CHECK(ImageSize("GUI2D/Labels_Launch_Words_16frames.png", width, height));
	CHECK(L::kLaunchWordCount == 16);
	CHECK(width == 260 && height == 16 * 30);
	// The middle of a launch word's frame is where tools/make-label-strips.sh
	// always centred a label: 102 pixels into its button.
	CHECK(L::kLaunchWordInset + 205 / 2 == 260 / 2);
}

} // namespace

int main() {
	TestAnUnlitOutputRowLightsNothing();
	TestOutputRowsLightPatternsOrValuesWithATransition();
	TestLaunchRowsLightSetClearThenEverything();
	TestLaunchWordsBelongToTheirButtons();
	TestOutputWordsComeInOrder();
	TestTheStripsOfWordsHaveTheirFrames();

	return ReportChecks("Labels");
}
