#include "NameDefaults.h"

#include "BigDisplay.h"
#include "Launcher.h"

namespace {
const int kFirstClipName = CLauncher::kTrackCount;
const int kFirstSceneName = kFirstClipName + CLauncher::kButtonCount;
const int kFirstOutputName = kFirstSceneName + CLauncher::kRowCount;
} // namespace

int CNameDefaults::TrackNameNumber(int iTrack) {
	return iTrack;
}

int CNameDefaults::ClipNameNumber(int iButton) {
	return kFirstClipName + iButton;
}

int CNameDefaults::SceneNameNumber(int iScene) {
	return kFirstSceneName + iScene;
}

int CNameDefaults::OutputNameNumber(int iTrack, int iOutput) {
	return kFirstOutputName + iTrack * CLauncher::kOutputCount + iOutput;
}

int CNameDefaults::NameNumber(const TArea& iArea) {
	switch (iArea.fKind) {
		case kKind_Track: return TrackNameNumber(iArea.fTrack);
		case kKind_Clip: return ClipNameNumber(iArea.fTrack * CLauncher::kRowCount + iArea.fIndex);
		case kKind_Scene: return SceneNameNumber(iArea.fIndex);
		case kKind_Output: return OutputNameNumber(iArea.fTrack, iArea.fIndex);
	}
	return -1;
}

int CNameDefaults::NameTag(int iNumber) {
	const int clips = kFirstClipName;
	const int scenes = kFirstSceneName;
	const int outputs = kFirstOutputName;
	if (iNumber < clips) {
		return 401 + iNumber;
	}
	if (iNumber < scenes) {
		const int clip = iNumber - clips;
		return 4000 + 10 * (clip / CLauncher::kRowCount + 1) + clip % CLauncher::kRowCount + 1;
	}
	if (iNumber < outputs) {
		return 411 + iNumber - scenes;
	}
	const int output = iNumber - outputs;
	return 500 + 10 * (output / CLauncher::kOutputCount + 1) + output % CLauncher::kOutputCount + 1;
}

int CNameDefaults::NameNumberOfTag(int iTag) {
	// Most tags the realtime code hears of are not names'.
	if (!((iTag > 400 && iTag < 420) || (iTag > 510 && iTag < 590) || (iTag > 4010 && iTag < 4090))) {
		return -1;
	}
	for (int number = 0; number < kNameCount; ++number) {
		if (NameTag(number) == iTag) {
			return number;
		}
	}
	return -1;
}

bool CNameDefaults::IsShown(const TArea& iArea, int iSetup) {
	if (iArea.fPlace == kPlace_Back) {
		return true;
	}
	// The launch button being edited, or -1 outside the editing steps.
	const int edited = CLauncher::PickedButton(iSetup);
	const bool editedTrack = edited >= 0 && edited / CLauncher::kRowCount == iArea.fTrack;
	switch (iArea.fKind) {
		case kKind_Track:
			return edited < 0 || editedTrack;
		case kKind_Clip:
			if (iArea.fPlace == kPlace_Edit) {
				return edited == iArea.fTrack * CLauncher::kRowCount + iArea.fIndex;
			}
			return edited < 0;
		case kKind_Scene:
			return !CLauncher::IsSetupMode(iSetup);
		case kKind_Output:
			return editedTrack;
	}
	return false;
}

void CNameDefaults::DefaultName(const TArea& iArea, char oName[]) {
	switch (iArea.fKind) {
		case kKind_Track:
			CBigDisplay::DefaultTrackName(iArea.fTrack, oName);
			return;
		case kKind_Clip:
			CBigDisplay::DefaultClipName(iArea.fIndex + 1, oName);
			return;
		case kKind_Scene:
			CBigDisplay::DefaultSceneName(iArea.fIndex, oName);
			return;
		case kKind_Output:
			CBigDisplay::DefaultOutputName(iArea.fTrack, iArea.fIndex, oName);
			return;
	}
	oName[0] = '\0';
}
