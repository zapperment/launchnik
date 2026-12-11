#include "Labels.h"

#include "Launcher.h"

CLabels::TOutputRow CLabels::OutputRow(int iFrame) {
	TOutputRow row = { -1, false, false, false, -1 };
	if (iFrame <= 0 || iFrame >= CLauncher::kOutputLabelsFrameCount) {
		return row;
	}
	const int lit = (iFrame - 1) % CLauncher::kOutputLabelsFramesPerColour;
	row.fColour = (iFrame - 1) / CLauncher::kOutputLabelsFramesPerColour;
	if (lit == 0) {
		row.fPatterns = true;
		return row;
	}
	row.fUnipolar = lit <= CLauncher::kTransitionCount;
	row.fBipolar = !row.fUnipolar;
	row.fTransition = (lit - 1) % CLauncher::kTransitionCount;
	return row;
}

CLabels::TLaunchRows CLabels::LaunchRows(int iFrame) {
	TLaunchRows rows = { -1, false, false, false };
	// The frames of quantise setup and of the quantisation light none of
	// these (see QuantiseWordColour()).
	if (iFrame <= 0 || iFrame >= CLauncher::kLaunchLabelsQuantiseSetup) {
		return rows;
	}
	rows.fColour = (iFrame - 1) / 2;
	rows.fControl = true;
	rows.fSettings = (iFrame - 1) % 2 == 1;
	// 1 BAR PATT has no meaning for a clip, only for what is set up over it.
	rows.fOverlay = rows.fSettings && rows.fColour > 0;
	return rows;
}

CLabels::TLaunchWord CLabels::LaunchWord(int iWord) {
	const int lastTrack = CLauncher::kTrackCount - 1;
	if (iWord <= 0) {
		return { kKind_Control, lastTrack, 0 };
	}
	if (iWord >= kFirstQuantiseWord) {
		const int quantise = iWord - kFirstQuantiseWord;
		// TRIPLETS, the grids and OFF/ON/AUTO in the first scene, the
		// amounts and SHUFFLE from the second track of the second.
		if (quantise < 1 + CLauncher::kGridCount + 1) {
			return { kKind_Quantise, quantise, 0 };
		}
		return { kKind_Quantise, quantise - (1 + CLauncher::kGridCount + 1) + CLauncher::kQuantiseFirstAmountTrack, 1 };
	}
	if (iWord == kFirstQuantiseWord - 1) {
		return { kKind_Overlay, lastTrack, 1 };
	}
	const int setting = iWord - 1;
	return { kKind_Setting, setting % lastTrack, setting / lastTrack };
}

CLabels::ELabelColour CLabels::QuantiseWordColour(int iFrame, int iWord) {
	const TLaunchWord word = LaunchWord(iWord);
	if (word.fKind != kKind_Quantise) {
		return kLabelUnlit;
	}
	const bool settingWord = word.fScene == 0 && word.fTrack == CLauncher::kQuantiseSettingTrack;
	const bool shuffleWord = word.fScene == 1 && word.fTrack == CLauncher::kQuantiseShuffleTrack;
	const bool amountWord = word.fScene == 1 && !shuffleWord;
	// Quantise setup: cyan where a press does something.
	if (iFrame >= CLauncher::kLaunchLabelsQuantiseSetup && iFrame < CLauncher::kLaunchLabelsQuantised) {
		const int lit = iFrame - CLauncher::kLaunchLabelsQuantiseSetup;
		const bool cyan = settingWord || (lit >= 1 && !amountWord) || lit == 2;
		return cyan ? kLabelCyan : kLabelUnlit;
	}
	// Launch mode and quantise mode: what the quantisation message carries,
	// in white.
	if (iFrame >= CLauncher::kLaunchLabelsQuantised && iFrame < CLauncher::kLaunchLabelsFrameCount) {
		if (settingWord || shuffleWord) {
			return kLabelUnlit;
		}
		const int value = iFrame - CLauncher::kLaunchLabelsQuantised;
		const int grid = value % 6;
		const bool triplets = (value / 6) % 2 == 1;
		const int shuffle = value / 12;
		bool lit = false;
		if (word.fScene == 0) {
			lit = word.fTrack == CLauncher::kQuantiseTripletsTrack ? triplets : word.fTrack - CLauncher::kQuantiseFirstGridTrack == grid;
		}
		else {
			lit = shuffle > 0 && word.fTrack - CLauncher::kQuantiseFirstAmountTrack == shuffle - 1;
		}
		return lit ? kLabelWhite : kLabelUnlit;
	}
	return kLabelUnlit;
}

CLabels::ELabelColour CLabels::EditingColour(int iColour) {
	static const ELabelColour kEditing[CLauncher::kEditingColourCount] = {
		kLabelYellow, kLabelOrange, kLabelBlue, kLabelPink, kLabelTurquoise,
	};
	if (iColour < 0 || iColour >= CLauncher::kEditingColourCount) {
		return kLabelUnlit;
	}
	return kEditing[iColour];
}

namespace {

// The colour of entry iFrame of iColours, or unlit beyond it.
CLabels::ELabelColour Pick(const CLabels::ELabelColour* iColours, int iCount, int iFrame) {
	return iFrame >= 0 && iFrame < iCount ? iColours[iFrame] : CLabels::kLabelUnlit;
}

} // namespace

void CLabels::SetupColours(const TSetupState& iState, int oColours[kSetupWordCount]) {
	for (int word = 0; word < kSetupWordCount; ++word) {
		oColours[word] = kLabelUnlit;
	}

	// One line beside the back button is lit at a time, the line of the step
	// it goes back to, in that step's colour; likewise beside the forward
	// button. Frame 0 lights none.
	static const ELabelColour kBack[kBackWordCount] = {
		kLabelWhite, kLabelStepGreen, kLabelYellow, kLabelOrange, kLabelBlue, kLabelPink,
	};
	if (iState.fBackLabel >= 1 && iState.fBackLabel <= kBackWordCount) {
		oColours[kFirstBackWord + iState.fBackLabel - 1] = kBack[iState.fBackLabel - 1];
	}
	static const ELabelColour kForward[kForwardWordCount] = {
		kLabelOrange, kLabelBlue, kLabelPink, kLabelTurquoise,
	};
	if (iState.fForwardLabel >= 1 && iState.fForwardLabel <= kForwardWordCount) {
		oColours[kFirstForwardWord + iState.fForwardLabel - 1] = kForward[iState.fForwardLabel - 1];
	}

	static const ELabelColour kScene[] = { kLabelUnlit, kLabelWhite, kLabelGreen };
	for (int scene = 0; scene < CLauncher::kRowCount; ++scene) {
		oColours[kFirstSceneWord + scene] = Pick(kScene, 3, iState.fSceneLabels[scene]);
	}

	static const ELabelColour kFillIn[] = { kLabelWhite, kLabelOrange };
	oColours[kFillInWord] = Pick(kFillIn, 2, iState.fFillInLabel);

	// The side buttons' captions are white in launch mode; elsewhere each is
	// lit in its own mode only.
	static const ELabelColour kClear[CLauncher::kSideButtonsFrameCount] = {
		kLabelWhite, kLabelUnlit, kLabelRed, kLabelUnlit, kLabelUnlit, kLabelUnlit, kLabelUnlit, kLabelWhite,
	};
	static const ELabelColour kDuplicate[CLauncher::kSideButtonsFrameCount] = {
		kLabelWhite, kLabelUnlit, kLabelUnlit, kLabelFuchsia, kLabelUnlit, kLabelUnlit, kLabelUnlit, kLabelWhite,
	};
	static const ELabelColour kQuantise[CLauncher::kSideButtonsFrameCount] = {
		kLabelWhite, kLabelUnlit, kLabelUnlit, kLabelUnlit, kLabelTurquoise, kLabelCyan, kLabelWhite, kLabelUnlit,
	};
	oColours[kClearWord] = Pick(kClear, CLauncher::kSideButtonsFrameCount, iState.fSideButtons);
	oColours[kDuplicateWord] = Pick(kDuplicate, CLauncher::kSideButtonsFrameCount, iState.fSideButtons);
	oColours[kQuantiseWord] = Pick(kQuantise, CLauncher::kSideButtonsFrameCount, iState.fSideButtons);

	// Dark grey while a press does nothing, white while it would start
	// something, red in record mode, while armed and while recording.
	static const ELabelColour kRecord[CLauncher::kRecordStateCount] = {
		kLabelUnlit, kLabelWhite, kLabelWhite, kLabelRed, kLabelRed, kLabelRed,
	};
	oColours[kRecordWord] = Pick(kRecord, CLauncher::kRecordStateCount, iState.fRecordState);

	// White, or lit in the colour of the function while it is selected.
	static const ELabelColour kFunction[CLauncher::kFunctionSelectCount] = {
		kLabelRed, kLabelYellow, kLabelBlue,
	};
	for (int function = 0; function < CLauncher::kFunctionSelectCount; ++function) {
		oColours[kFirstFunctionSelectWord + function] =
			iState.fFunctionSelectCaptions[function] == 1 ? kFunction[function] : kLabelWhite;
	}

	static const ELabelColour kSetup[CLauncher::kSetupCaptionFrameCount] = {
		kLabelWhite, kLabelUnlit, kLabelStepGreen, kLabelYellow, kLabelOrange, kLabelBlue, kLabelPink, kLabelTurquoise, kLabelCyan,
	};
	oColours[kSetupWord] = Pick(kSetup, CLauncher::kSetupCaptionFrameCount, iState.fSetupCaption);
}

void CLabels::EncodeSetup(const int iColours[kSetupWordCount], char oBytes[kSetupWordCount]) {
	for (int word = 0; word < kSetupWordCount; ++word) {
		const int colour = iColours[word] >= 0 && iColours[word] < kLabelColourCount ? iColours[word] : kLabelUnlit;
		oBytes[word] = static_cast<char>('A' + colour);
	}
}

void CLabels::DecodeSetup(const char* iBytes, int iLength, int oColours[kSetupWordCount]) {
	for (int word = 0; word < kSetupWordCount; ++word) {
		const int colour = word < iLength ? iBytes[word] - 'A' : kLabelUnlit;
		oColours[word] = colour >= 0 && colour < kLabelColourCount ? colour : kLabelUnlit;
	}
}
