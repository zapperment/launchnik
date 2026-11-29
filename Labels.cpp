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
	if (iFrame <= 0 || iFrame >= CLauncher::kLaunchLabelsFrameCount) {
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
	if (iWord >= kLaunchWordCount - 1) {
		return { kKind_Overlay, lastTrack, 1 };
	}
	const int setting = iWord - 1;
	return { kKind_Setting, setting % lastTrack, setting / lastTrack };
}
