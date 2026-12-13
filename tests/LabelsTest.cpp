// Command-line tests for which labels below the launch buttons are lit, and
// for the strips of their words. Run with tests/run.sh, from the root of the
// Rack Extension.

#include "../Labels.h"
#include "../Launcher.h"
#include "../SetupWordPlaces.h"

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
	// Every launch button of scenes 1 and 2 has exactly one word, and one of
	// quantise setup below it, but the first of scene 2.
	int words[CLauncher::kTrackCount][2] = {};
	int quantiseWords[CLauncher::kTrackCount][2] = {};
	for (int index = 0; index < L::kLaunchWordCount; ++index) {
		const L::TLaunchWord word = L::LaunchWord(index);
		++(word.fKind == L::kKind_Quantise ? quantiseWords : words)[word.fTrack][word.fScene];
	}
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(words[track][0] == 1 && words[track][1] == 1);
		CHECK(quantiseWords[track][0] == 1 && quantiseWords[track][1] == (track == 0 ? 0 : 1));
	}
	// TRIPLETS, 1/32, OFF/ON/AUTO, 53% and SHUFFLE.
	CHECK(L::LaunchWord(16).fKind == L::kKind_Quantise && L::LaunchWord(16).fTrack == 0 && L::LaunchWord(16).fScene == 0);
	CHECK(L::LaunchWord(17).fTrack == 1 && L::LaunchWord(17).fScene == 0);
	CHECK(L::LaunchWord(23).fTrack == 7 && L::LaunchWord(23).fScene == 0);
	CHECK(L::LaunchWord(24).fTrack == 1 && L::LaunchWord(24).fScene == 1);
	CHECK(L::LaunchWord(30).fTrack == 7 && L::LaunchWord(30).fScene == 1);
}

void TestQuantiseWordsLightAsQuantiseSetupAndTheQuantisationSay() {
	const int setup = CLauncher::kLaunchLabelsQuantiseSetup;
	// Quantise setup, OFF: only OFF/ON/AUTO is cyan.
	for (int index = 0; index < L::kLaunchWordCount; ++index) {
		const L::ELabelColour colour = L::QuantiseWordColour(setup, index);
		CHECK(colour == (index == 23 ? L::kLabelCyan : L::kLabelUnlit));
	}
	// ON, shuffle off: all but the amounts; shuffle on: all.
	for (int index = 16; index < L::kLaunchWordCount; ++index) {
		const bool amount = index >= 24 && index < 30;
		CHECK(L::QuantiseWordColour(setup + 1, index) == (amount ? L::kLabelUnlit : L::kLabelCyan));
		CHECK(L::QuantiseWordColour(setup + 2, index) == L::kLabelCyan);
	}
	// Launch mode: 1/8 triplets with 65% lights 1/8, TRIPLETS and 65% in
	// white, never OFF/ON/AUTO or SHUFFLE.
	CLauncher::TQuantisation q = { CLauncher::kQuantiseOn, 2, true, true, 3 };
	const int frame = CLauncher::kLaunchLabelsQuantised + CLauncher::QuantisationMessage(q) - 1;
	for (int index = 16; index < L::kLaunchWordCount; ++index) {
		const bool lit = index == 16 || index == 19 || index == 27;
		CHECK(L::QuantiseWordColour(frame, index) == (lit ? L::kLabelWhite : L::kLabelUnlit));
	}
	// Without shuffle no amount is lit; the other words never light here.
	q.fShuffle = false;
	q.fTriplets = false;
	const int plain = CLauncher::kLaunchLabelsQuantised + CLauncher::QuantisationMessage(q) - 1;
	for (int index = 16; index < L::kLaunchWordCount; ++index) {
		CHECK(L::QuantiseWordColour(plain, index) == (index == 19 ? L::kLabelWhite : L::kLabelUnlit));
	}
	for (int index = 0; index < 16; ++index) {
		CHECK(L::QuantiseWordColour(frame, index) == L::kLabelUnlit);
	}
	// The frames of quantise setup and the quantisation light none of the
	// other words.
	CHECK(L::LaunchRows(setup).fColour == -1 && !L::LaunchRows(setup).fControl);
	CHECK(L::LaunchRows(frame).fColour == -1 && !L::LaunchRows(frame).fControl);
	CHECK(L::QuantiseWordColour(0, 20) == L::kLabelUnlit);
	CHECK(L::QuantiseWordColour(5, 20) == L::kLabelUnlit);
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
	CHECK(ImageSize("GUI2D/Labels_Launch_Words_31frames.png", width, height));
	CHECK(L::kLaunchWordCount == 31);
	CHECK(width == 260 && height == 31 * 30);
	// The middle of a launch word's frame is where tools/make-label-strips.sh
	// always centred a label: 102 pixels into its button.
	CHECK(L::kLaunchWordInset + 205 / 2 == 260 / 2);
	CHECK(ImageSize("GUI2D/Labels_Setup_Words_27frames.png", width, height));
	CHECK(L::kSetupWordCount == 27);
	CHECK(width == L::kSetupWordWidth && height == L::kSetupWordCount * L::kSetupWordHeight);
}

void TestSetupWordsComeInOrder() {
	CHECK(L::kFirstForwardWord == L::kFirstBackWord + L::kBackWordCount);
	CHECK(L::kFirstSceneWord == L::kFirstForwardWord + L::kForwardWordCount);
	CHECK(L::kFillInWord == L::kFirstSceneWord + CLauncher::kRowCount);
	CHECK(L::kClearWord == L::kFillInWord + 1);
	CHECK(L::kDuplicateWord == L::kClearWord + 1);
	CHECK(L::kQuantiseWord == L::kDuplicateWord + 1);
	CHECK(L::kRecordWord == L::kQuantiseWord + 1);
	CHECK(L::kFirstFunctionSelectWord == L::kRecordWord + 1);
	CHECK(L::kSetupWord == L::kFirstFunctionSelectWord + CLauncher::kFunctionSelectCount);
	CHECK(L::kSetupWordCount == L::kSetupWord + 1);
	CHECK(kSetupWordPlaceCount == L::kSetupWordCount);
	// The lines beside the back button stand 29 pixels apart, aligned with
	// those beside the forward button.
	for (int line = 1; line < L::kBackWordCount; ++line) {
		CHECK(kSetupWordPlaces[L::kFirstBackWord + line].fTop - kSetupWordPlaces[L::kFirstBackWord + line - 1].fTop == 29);
	}
	CHECK(kSetupWordPlaces[L::kFirstForwardWord].fTop == kSetupWordPlaces[L::kFirstBackWord + 1].fTop);
}

// The frames the lamps used to show, with every other part of the state in
// launch mode.
L::TSetupState LaunchModeState() {
	L::TSetupState state = {};
	state.fRecordState = CLauncher::kRecordReady;
	return state;
}

void TestLaunchModeShowsWhiteCaptions() {
	int colours[L::kSetupWordCount];
	L::SetupColours(LaunchModeState(), colours);
	for (int word = L::kFirstBackWord; word < L::kFirstSceneWord; ++word) {
		CHECK(colours[word] == L::kLabelUnlit);
	}
	for (int scene = 0; scene < CLauncher::kRowCount; ++scene) {
		CHECK(colours[L::kFirstSceneWord + scene] == L::kLabelUnlit);
	}
	for (int word = L::kFillInWord; word < L::kSetupWordCount; ++word) {
		CHECK(colours[word] == L::kLabelWhite);
	}
}

void TestOneStepLineIsLitAtATime() {
	const int back[] = { L::kLabelWhite, L::kLabelStepGreen, L::kLabelYellow, L::kLabelOrange, L::kLabelBlue, L::kLabelPink };
	for (int frame = 0; frame <= L::kBackWordCount; ++frame) {
		L::TSetupState state = LaunchModeState();
		state.fBackLabel = frame;
		int colours[L::kSetupWordCount];
		L::SetupColours(state, colours);
		for (int line = 0; line < L::kBackWordCount; ++line) {
			CHECK(colours[L::kFirstBackWord + line] == (line == frame - 1 ? back[line] : L::kLabelUnlit));
		}
	}
	const int forward[] = { L::kLabelOrange, L::kLabelBlue, L::kLabelPink, L::kLabelTurquoise };
	for (int frame = 0; frame <= L::kForwardWordCount; ++frame) {
		L::TSetupState state = LaunchModeState();
		state.fForwardLabel = frame;
		int colours[L::kSetupWordCount];
		L::SetupColours(state, colours);
		for (int line = 0; line < L::kForwardWordCount; ++line) {
			CHECK(colours[L::kFirstForwardWord + line] == (line == frame - 1 ? forward[line] : L::kLabelUnlit));
		}
	}
}

void TestCaptionsFollowTheirFrames() {
	L::TSetupState state = LaunchModeState();
	int colours[L::kSetupWordCount];

	state.fSceneLabels[2] = 1;
	state.fFillInLabel = 1;
	state.fFunctionSelectCaptions[CLauncher::kFunctionMute] = 1;
	L::SetupColours(state, colours);
	CHECK(colours[L::kFirstSceneWord + 2] == L::kLabelWhite);
	CHECK(colours[L::kFirstSceneWord + 3] == L::kLabelUnlit);
	CHECK(colours[L::kFillInWord] == L::kLabelOrange);
	CHECK(colours[L::kFirstFunctionSelectWord + CLauncher::kFunctionStop] == L::kLabelWhite);
	CHECK(colours[L::kFirstFunctionSelectWord + CLauncher::kFunctionMute] == L::kLabelYellow);

	state = LaunchModeState();
	state.fSceneLabels[0] = 2;
	state.fSideButtons = CLauncher::kSideButtonsElsewhere;
	state.fRecordState = CLauncher::kRecordInactive;
	state.fSetupCaption = 2;
	L::SetupColours(state, colours);
	CHECK(colours[L::kFirstSceneWord] == L::kLabelGreen);
	CHECK(colours[L::kClearWord] == L::kLabelUnlit);
	CHECK(colours[L::kDuplicateWord] == L::kLabelUnlit);
	CHECK(colours[L::kQuantiseWord] == L::kLabelUnlit);
	CHECK(colours[L::kRecordWord] == L::kLabelUnlit);
	CHECK(colours[L::kSetupWord] == L::kLabelStepGreen);
	// RECORD is dark grey too while no track can record.
	state = LaunchModeState();
	state.fRecordState = CLauncher::kRecordNoTrack;
	L::SetupColours(state, colours);
	CHECK(colours[L::kRecordWord] == L::kLabelUnlit);

	const int modes[] = { CLauncher::kSideButtonsClearMode, CLauncher::kSideButtonsDuplicateMode, CLauncher::kSideButtonsQuantiseMode };
	const int lit[] = { L::kLabelRed, L::kLabelFuchsia, L::kLabelTurquoise };
	for (int mode = 0; mode < 3; ++mode) {
		state = LaunchModeState();
		state.fSideButtons = modes[mode];
		L::SetupColours(state, colours);
		for (int other = 0; other < 3; ++other) {
			CHECK(colours[L::kClearWord + other] == (other == mode ? lit[mode] : L::kLabelUnlit));
		}
	}

	state = LaunchModeState();
	state.fRecordState = CLauncher::kRecordArmed;
	state.fSetupCaption = 7;
	state.fFunctionSelectCaptions[CLauncher::kFunctionStop] = 1;
	state.fFunctionSelectCaptions[CLauncher::kFunctionSolo] = 1;
	L::SetupColours(state, colours);
	CHECK(colours[L::kRecordWord] == L::kLabelRed);
	CHECK(colours[L::kSetupWord] == L::kLabelTurquoise);
	CHECK(colours[L::kFirstFunctionSelectWord + CLauncher::kFunctionStop] == L::kLabelRed);
	CHECK(colours[L::kFirstFunctionSelectWord + CLauncher::kFunctionSolo] == L::kLabelBlue);

	// Quantise setup: QUANTISE and SETUP cyan; clip picking: QUANTISE white;
	// launch mode without a track in Rec'n'Run mode: QUANTISE dark grey.
	state = LaunchModeState();
	state.fSideButtons = CLauncher::kSideButtonsQuantiseSetup;
	state.fSetupCaption = 8;
	L::SetupColours(state, colours);
	CHECK(colours[L::kQuantiseWord] == L::kLabelCyan);
	CHECK(colours[L::kClearWord] == L::kLabelUnlit && colours[L::kDuplicateWord] == L::kLabelUnlit);
	CHECK(colours[L::kSetupWord] == L::kLabelCyan);
	state.fSideButtons = CLauncher::kSideButtonsClipPicking;
	L::SetupColours(state, colours);
	CHECK(colours[L::kQuantiseWord] == L::kLabelWhite);
	CHECK(colours[L::kClearWord] == L::kLabelUnlit && colours[L::kDuplicateWord] == L::kLabelUnlit);
	state.fSideButtons = CLauncher::kSideButtonsLaunchModeNoQuantise;
	L::SetupColours(state, colours);
	CHECK(colours[L::kQuantiseWord] == L::kLabelUnlit);
	CHECK(colours[L::kClearWord] == L::kLabelWhite && colours[L::kDuplicateWord] == L::kLabelWhite);
}

void TestSetupColoursSurviveTheRealtimeString() {
	int colours[L::kSetupWordCount];
	for (int word = 0; word < L::kSetupWordCount; ++word) {
		colours[word] = word % L::kLabelColourCount;
	}
	char bytes[L::kSetupWordCount];
	L::EncodeSetup(colours, bytes);
	int decoded[L::kSetupWordCount];
	L::DecodeSetup(bytes, L::kSetupWordCount, decoded);
	for (int word = 0; word < L::kSetupWordCount; ++word) {
		CHECK(bytes[word] >= 'A' && bytes[word] < 'A' + L::kLabelColourCount);
		CHECK(decoded[word] == colours[word]);
	}
	// Until the realtime code has written the string, everything is unlit.
	L::DecodeSetup(bytes, 0, decoded);
	for (int word = 0; word < L::kSetupWordCount; ++word) {
		CHECK(decoded[word] == L::kLabelUnlit);
	}
}

} // namespace

int main() {
	TestAnUnlitOutputRowLightsNothing();
	TestOutputRowsLightPatternsOrValuesWithATransition();
	TestLaunchRowsLightSetClearThenEverything();
	TestLaunchWordsBelongToTheirButtons();
	TestQuantiseWordsLightAsQuantiseSetupAndTheQuantisationSay();
	TestOutputWordsComeInOrder();
	TestTheStripsOfWordsHaveTheirFrames();
	TestSetupWordsComeInOrder();
	TestLaunchModeShowsWhiteCaptions();
	TestOneStepLineIsLitAtATime();
	TestCaptionsFollowTheirFrames();
	TestSetupColoursSurviveTheRealtimeString();

	return ReportChecks("Labels");
}
