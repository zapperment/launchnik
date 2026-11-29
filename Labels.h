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

	// GUI2D/Labels_Launch_Words_16frames.png: SET/CLEAR, the colours of
	// scene 1, those of scene 2, then 1 BAR PATT. Each word belongs to the
	// launch button of a track and a scene, both counted from 0.
	public: enum TWordKind { kKind_Control, kKind_Setting, kKind_Overlay };
	public: struct TLaunchWord {
		TWordKind fKind;
		int fTrack;
		int fScene;
	};
	public: static const int kLaunchWordCount = 16;
	public: static TLaunchWord LaunchWord(int iWord);
	// A frame of this strip is 260 pixels wide, room enough for TURQUOISE,
	// and starts kLaunchWordInset pixels left of its button, so that its
	// middle is the button's.
	public: static const int kLaunchWordInset = 28;
};
