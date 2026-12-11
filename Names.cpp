#include "Names.h"

#include "BigDisplay.h"
#include "Launcher.h"

namespace {
const int kFirstClipName = CLauncher::kTrackCount;
const int kFirstSceneName = kFirstClipName + CLauncher::kButtonCount;
const int kFirstOutputName = kFirstSceneName + CLauncher::kRowCount;
} // namespace

int CNames::TrackNameNumber(int iTrack) {
	return iTrack;
}

int CNames::ClipNameNumber(int iButton) {
	return kFirstClipName + iButton;
}

int CNames::SceneNameNumber(int iScene) {
	return kFirstSceneName + iScene;
}

int CNames::OutputNameNumber(int iTrack, int iOutput) {
	return kFirstOutputName + iTrack * CLauncher::kOutputCount + iOutput;
}

const char* CNames::FieldHint(int iName) {
	if (iName < kFirstClipName) {
		return "Double-click to set track name";
	}
	if (iName < kFirstSceneName) {
		return "Double-click to set clip name";
	}
	if (iName < kFirstOutputName) {
		return "Double-click to set scene name";
	}
	return "Double-click to set output name";
}

int CNames::NameNumber(const TArea& iArea) {
	switch (iArea.fKind) {
		case kKind_Track: return TrackNameNumber(iArea.fTrack);
		case kKind_Clip: return ClipNameNumber(iArea.fTrack * CLauncher::kRowCount + iArea.fIndex);
		case kKind_Scene: return SceneNameNumber(iArea.fIndex);
		case kKind_Output: return OutputNameNumber(iArea.fTrack, iArea.fIndex);
	}
	return -1;
}

int CNames::NameTag(int iNumber) {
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

int CNames::NameNumberOfTag(int iTag) {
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

bool CNames::IsShown(const TArea& iArea, int iSetup) {
	if (iArea.fPlace == kPlace_Back) {
		return true;
	}
	// Quantise setup hides every name on the front panel.
	if (iSetup == CLauncher::kSetupQuantiseSetup) {
		return false;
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

void CNames::DefaultName(const TArea& iArea, char oName[]) {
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

const CNames::TArea* CNames::AreaAt(const TArea iAreas[], int iCount, int iSetup, float iX, float iY) {
	for (int i = 0; i < iCount; ++i) {
		const TArea& area = iAreas[i];
		if (iX >= area.fLeft && iX < area.fRight && iY >= area.fTop && iY < area.fBottom && IsShown(area, iSetup)) {
			return &area;
		}
	}
	return nullptr;
}

CNames::TSelection CNames::Click(const TSelection& iSelection, TField iPanel, const TArea* iArea) {
	if (iArea == nullptr) {
		return { kField_None, iSelection.fName };
	}
	const int name = NameNumber(*iArea);
	if (iSelection.fField == iPanel && iSelection.fName == name) {
		return { kField_None, name };
	}
	return { iPanel, name };
}

bool CNames::IsSelected(const TSelection& iSelection, TField iPanel, const TArea& iArea) {
	return IsSelected(iSelection, iPanel, NameNumber(iArea));
}

bool CNames::IsSelected(const TSelection& iSelection, TField iPanel, int iName) {
	return iSelection.fField == iPanel && iSelection.fName == iName;
}
