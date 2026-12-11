#pragma once

// What the labels below the launch buttons show, free of any dependency on
// the Jukebox SDK so that it can be compiled and tested on the command line
// (see tests/).
//
// Vocabulary follows CONTEXT.md: label, CV output, editing colour.
//
// The realtime code tells each row of labels which of them are lit by a frame
// number, as CLauncher::GetLaunchLabelsFrame and GetOutputLabelsFrame give it.
// The labels are drawn by LabelsPanel.cpp, one word at a time, from a small
// film strip of white words in Arial Bold, each in the colour it is lit in or
// grey (see docs/adr/0016). Each frame of a strip is at least as wide as a
// launch button, with its word placed within it as on the panel.
class CLabels {
	// The labels of a CV output's row: what is lit, and in which editing
	// colour (0 yellow, 1 orange, 2 blue, 3 pink, 4 turquoise), or -1 if none.
	public: struct TOutputRow {
		int fColour;
		bool fPatterns;
		bool fUnipolar;
		bool fBipolar;
		// The transition lit in the last track, or -1.
		int fTransition;
	};
	public: static TOutputRow OutputRow(int iFrame);

	// GUI2D/Labels_Output_Words_27frames.png: the unipolar values and the
	// bipolar values of tracks 1 to 7, OFF A B C D, then PATTERN 1 to 8. The
	// values stand at the top of the row, the patterns kPatternTop pixels
	// below them.
	public: static const int kOutputWordCount = 27;
	public: static const int kFirstUnipolarWord = 0;
	public: static const int kFirstBipolarWord = 7;
	public: static const int kFirstTransitionWord = 14;
	public: static const int kFirstPatternWord = 19;
	public: static const int kPatternTop = 32;

	// The labels of the launch buttons in scenes 1 and 2: whether SET/CLEAR,
	// the colours and 1 BAR PATT are lit, and in which editing colour, or -1
	// if none.
	public: struct TLaunchRows {
		int fColour;
		bool fControl;
		bool fSettings;
		bool fOverlay;
	};
	public: static TLaunchRows LaunchRows(int iFrame);

	// GUI2D/Labels_Launch_Words_31frames.png: SET/CLEAR, the colours of
	// scene 1, those of scene 2, 1 BAR PATT, then the words of quantise setup:
	// TRIPLETS, 1/32 to 1 BAR and OFF/ON/AUTO, then 53% to 75% and SHUFFLE.
	// Each word belongs to the launch button of a track and a scene, both
	// counted from 0; the words of quantise setup stand kPatternTop pixels
	// below the others.
	public: enum TWordKind { kKind_Control, kKind_Setting, kKind_Overlay, kKind_Quantise };
	public: struct TLaunchWord {
		TWordKind fKind;
		int fTrack;
		int fScene;
	};
	public: static const int kFirstQuantiseWord = 16;
	public: static const int kLaunchWordCount = kFirstQuantiseWord + 15;
	public: static TLaunchWord LaunchWord(int iWord);
	// A frame of this strip is 260 pixels wide, room enough for TURQUOISE,
	// and starts kLaunchWordInset pixels left of its button, so that its
	// middle is the button's.
	public: static const int kLaunchWordInset = 28;

	// The colours a label is drawn in: the grey of an unlit label, white, the
	// green of the scene labels in clip picking, the brighter green of clip
	// picking, the editing colours and the colours of the side buttons and
	// the function select buttons.
	public: enum ELabelColour {
		kLabelUnlit,
		kLabelWhite,
		kLabelGreen,
		kLabelStepGreen,
		kLabelYellow,
		kLabelRed,
		kLabelOrange,
		kLabelBlue,
		kLabelFuchsia,
		kLabelPink,
		kLabelTurquoise,
		kLabelCyan,
		kLabelColourCount
	};
	// The colour of each editing colour (0 yellow, 1 orange, 2 blue, 3 pink,
	// 4 turquoise).
	public: static ELabelColour EditingColour(int iColour);
	// The colour of a word of quantise setup for a frame of the launch
	// labels (CLauncher::GetLaunchLabelsFrame): cyan in quantise setup where
	// a press does something, white in launch mode and quantise mode for
	// what is chosen while the quantise setting is ON or AUTO, otherwise
	// unlit. Other words are unlit here.
	public: static ELabelColour QuantiseWordColour(int iFrame, int iWord);

	// GUI2D/Labels_Setup_Words_27frames.png: the words of the setup labels
	// and captions, each in a frame of kSetupWordWidth by kSetupWordHeight
	// pixels, placed in it as on the panel. In this order: the lines beside
	// the back button, LAUNCH to SET INTRO; those beside the forward button,
	// SET FILL-IN to SET OUTRO; the labels of the scene buttons, 16 BARS to
	// IMMEDIATE; the captions FILL-IN, CLEAR, DUPLICATE, QUANTISE, RECORD,
	// STOP, MUTE, SOLO and SETUP. SetupWordPlaces.h says where each stands.
	public: static const int kSetupWordCount = 27;
	public: static const int kFirstBackWord = 0;
	public: static const int kBackWordCount = 6;
	public: static const int kFirstForwardWord = 6;
	public: static const int kForwardWordCount = 4;
	public: static const int kFirstSceneWord = 10;
	public: static const int kFillInWord = 18;
	public: static const int kClearWord = 19;
	public: static const int kDuplicateWord = 20;
	public: static const int kQuantiseWord = 21;
	public: static const int kRecordWord = 22;
	// STOP, MUTE and SOLO, in the order of CLauncher::kFunctionStop and on.
	public: static const int kFirstFunctionSelectWord = 23;
	public: static const int kSetupWord = 26;
	public: static const int kSetupWordWidth = 300;
	public: static const int kSetupWordHeight = 30;

	// Where a word's frame stands, in pixels of the panel.
	public: struct TPlace {
		float fLeft;
		float fTop;
	};

	// What the realtime code knows about the setup labels and captions: the
	// frames CLauncher gives for them, as the lamps that showed them used to
	// show them.
	public: struct TSetupState {
		int fSetupCaption;
		int fBackLabel;
		int fForwardLabel;
		int fFillInLabel;
		int fSideButtons;
		int fRecordState;
		int fFunctionSelectCaptions[3];
		int fSceneLabels[8];
	};
	// The colour of each word, an ELabelColour.
	public: static void SetupColours(const TSetupState& iState, int oColours[kSetupWordCount]);
	// The colours as the realtime string setup_labels holds them, one letter
	// each from 'A', and back; a missing or unknown letter is unlit.
	public: static void EncodeSetup(const int iColours[kSetupWordCount], char oBytes[kSetupWordCount]);
	public: static void DecodeSetup(const char* iBytes, int iLength, int oColours[kSetupWordCount]);
};
