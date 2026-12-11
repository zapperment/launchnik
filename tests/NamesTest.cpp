// Command-line tests for which names are drawn, where, and what a click on
// one does. Run with tests/run.sh.

#include "../Launcher.h"
#include "../NameAreas.h"
#include "../Names.h"

#include "Check.h"

#include <cstdio>
#include <cstring>

namespace {

typedef CNames N;

bool Same(const char* iText, const char* iExpected) {
	return std::strcmp(iText, iExpected) == 0;
}

int Count(const N::TArea iAreas[], int iCount, N::TKind iKind, N::TPlace iPlace) {
	int count = 0;
	for (int i = 0; i < iCount; ++i) {
		if (iAreas[i].fKind == iKind && iAreas[i].fPlace == iPlace) {
			++count;
		}
	}
	return count;
}

// The area of a name in a place, or nullptr.
const N::TArea* Find(N::TKind iKind, N::TPlace iPlace, int iTrack, int iIndex) {
	const bool back = iPlace == N::kPlace_Back;
	const N::TArea* areas = back ? kBackNameAreas : kFrontNameAreas;
	const int count = back ? kBackNameAreaCount : kFrontNameAreaCount;
	for (int i = 0; i < count; ++i) {
		const N::TArea& area = areas[i];
		if (area.fKind == iKind && area.fPlace == iPlace && area.fTrack == iTrack && area.fIndex == iIndex) {
			return &area;
		}
	}
	return nullptr;
}

bool Shown(N::TKind iKind, N::TPlace iPlace, int iTrack, int iIndex, int iSetup) {
	const N::TArea* area = Find(iKind, iPlace, iTrack, iIndex);
	return area != nullptr && N::IsShown(*area, iSetup);
}

void TestEveryNameHasItsAreas() {
	CHECK(Count(kFrontNameAreas, kFrontNameAreaCount, N::kKind_Track, N::kPlace_Launch) == 8);
	CHECK(Count(kFrontNameAreas, kFrontNameAreaCount, N::kKind_Clip, N::kPlace_Launch) == 64);
	CHECK(Count(kFrontNameAreas, kFrontNameAreaCount, N::kKind_Clip, N::kPlace_Edit) == 64);
	CHECK(Count(kFrontNameAreas, kFrontNameAreaCount, N::kKind_Output, N::kPlace_Edit) == 48);
	CHECK(Count(kFrontNameAreas, kFrontNameAreaCount, N::kKind_Scene, N::kPlace_Launch) == 8);
	CHECK(Count(kBackNameAreas, kBackNameAreaCount, N::kKind_Track, N::kPlace_Back) == 8);
	CHECK(Count(kBackNameAreas, kBackNameAreaCount, N::kKind_Output, N::kPlace_Back) == 48);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(Find(N::kKind_Track, N::kPlace_Launch, track, 0) != nullptr);
		CHECK(Find(N::kKind_Track, N::kPlace_Back, track, 0) != nullptr);
		for (int row = 0; row < CLauncher::kRowCount; ++row) {
			CHECK(Find(N::kKind_Clip, N::kPlace_Launch, track, row) != nullptr);
			CHECK(Find(N::kKind_Clip, N::kPlace_Edit, track, row) != nullptr);
		}
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			CHECK(Find(N::kKind_Output, N::kPlace_Edit, track, output) != nullptr);
			CHECK(Find(N::kKind_Output, N::kPlace_Back, track, output) != nullptr);
		}
	}
	for (int scene = 0; scene < CLauncher::kRowCount; ++scene) {
		CHECK(Find(N::kKind_Scene, N::kPlace_Launch, 0, scene) != nullptr);
	}
}

void TestAreasLieInsideTheirDisplay() {
	CHECK(static_cast<int>(kFrontNamesWidth) % 5 == 0);
	CHECK(static_cast<int>(kFrontNamesHeight) % 5 == 0);
	CHECK(static_cast<int>(kBackNamesWidth) % 5 == 0);
	CHECK(static_cast<int>(kBackNamesHeight) % 5 == 0);
	for (int i = 0; i < kFrontNameAreaCount; ++i) {
		const N::TArea& area = kFrontNameAreas[i];
		CHECK(area.fLeft >= 0 && area.fTop >= 0 && area.fRight > area.fLeft && area.fBottom > area.fTop);
		CHECK(area.fRight <= kFrontNamesWidth && area.fBottom <= kFrontNamesHeight);
	}
	for (int i = 0; i < kBackNameAreaCount; ++i) {
		const N::TArea& area = kBackNameAreas[i];
		CHECK(area.fLeft >= 0 && area.fTop >= 0 && area.fRight > area.fLeft && area.fBottom > area.fTop);
		CHECK(area.fRight <= kBackNamesWidth && area.fBottom <= kBackNamesHeight);
	}
}

void TestNamesAreNumberedInOrder() {
	CHECK(N::kNameCount == CLauncher::kTrackCount + CLauncher::kButtonCount + CLauncher::kRowCount
		+ CLauncher::kTrackCount * CLauncher::kOutputCount);
	CHECK(N::NameNumber(*Find(N::kKind_Track, N::kPlace_Launch, 0, 0)) == 0);
	CHECK(N::NameNumber(*Find(N::kKind_Track, N::kPlace_Back, 7, 0)) == 7);
	CHECK(N::NameNumber(*Find(N::kKind_Clip, N::kPlace_Launch, 0, 0)) == 8);
	CHECK(N::NameNumber(*Find(N::kKind_Clip, N::kPlace_Edit, 1, 2)) == 8 + 8 + 2);
	CHECK(N::NameNumber(*Find(N::kKind_Clip, N::kPlace_Launch, 7, 7)) == 71);
	CHECK(N::NameNumber(*Find(N::kKind_Scene, N::kPlace_Launch, 0, 0)) == 72);
	CHECK(N::NameNumber(*Find(N::kKind_Scene, N::kPlace_Launch, 0, 7)) == 79);
	CHECK(N::NameNumber(*Find(N::kKind_Output, N::kPlace_Edit, 0, 0)) == 80);
	CHECK(N::NameNumber(*Find(N::kKind_Output, N::kPlace_Back, 2, 1)) == 80 + 12 + 1);
	CHECK(N::NameNumber(*Find(N::kKind_Output, N::kPlace_Back, 7, 5)) == N::kNameCount - 1);
	CHECK(N::TrackNameNumber(3) == 3);
	CHECK(N::ClipNameNumber(CLauncher::kButtonCount - 1) == 71);
	CHECK(N::SceneNameNumber(2) == 74);
	CHECK(N::OutputNameNumber(2, 1) == 80 + 12 + 1);
	// The two places of a name have the same number.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(N::NameNumber(*Find(N::kKind_Track, N::kPlace_Launch, track, 0)) == N::NameNumber(*Find(N::kKind_Track, N::kPlace_Back, track, 0)));
		for (int row = 0; row < CLauncher::kRowCount; ++row) {
			CHECK(N::NameNumber(*Find(N::kKind_Clip, N::kPlace_Launch, track, row)) == N::NameNumber(*Find(N::kKind_Clip, N::kPlace_Edit, track, row)));
		}
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			CHECK(N::NameNumber(*Find(N::kKind_Output, N::kPlace_Edit, track, output)) == N::NameNumber(*Find(N::kKind_Output, N::kPlace_Back, track, output)));
		}
	}
}

// That the tags are those of motherboard_def.lua is checked by tests/run.sh.
void TestTagsLeadBackToTheirNames() {
	CHECK(N::NameTag(0) == 401);
	CHECK(N::NameTag(8) == 4011);
	CHECK(N::NameTag(71) == 4088);
	CHECK(N::NameTag(72) == 411);
	CHECK(N::NameTag(80) == 511);
	CHECK(N::NameTag(N::kNameCount - 1) == 586);
	for (int number = 0; number < N::kNameCount; ++number) {
		CHECK(N::NameNumberOfTag(N::NameTag(number)) == number);
	}
	int names = 0;
	for (int tag = 0; tag < 40000; ++tag) {
		if (N::NameNumberOfTag(tag) >= 0) {
			++names;
		}
	}
	CHECK(names == N::kNameCount);
}


void TestInLaunchModeTheNamesAboveTheButtonsAreShown() {
	const int setup = CLauncher::kSetupLaunchMode;
	CHECK(Shown(N::kKind_Track, N::kPlace_Launch, 0, 0, setup));
	CHECK(Shown(N::kKind_Clip, N::kPlace_Launch, 3, 4, setup));
	CHECK(Shown(N::kKind_Scene, N::kPlace_Launch, 0, 7, setup));
	CHECK(!Shown(N::kKind_Clip, N::kPlace_Edit, 3, 4, setup));
	CHECK(!Shown(N::kKind_Output, N::kPlace_Edit, 0, 0, setup));
}

void TestInClipPickingTheSceneNamesAreHidden() {
	const int setup = CLauncher::kSetupClipPicking;
	CHECK(Shown(N::kKind_Track, N::kPlace_Launch, 0, 0, setup));
	CHECK(Shown(N::kKind_Clip, N::kPlace_Launch, 0, 0, setup));
	CHECK(!Shown(N::kKind_Scene, N::kPlace_Launch, 0, 0, setup));
	CHECK(!Shown(N::kKind_Output, N::kPlace_Edit, 0, 0, setup));
}

void TestClearModeAndDuplicateModeShowWhatLaunchModeShows() {
	const int states[] = { CLauncher::kSetupClearMode, CLauncher::kSetupSourcePicking,
		CLauncher::SetupForClipDestinationPicking(2, 3), CLauncher::SetupForSceneDestinationPicking(8) };
	for (int setup : states) {
		CHECK(Shown(N::kKind_Track, N::kPlace_Launch, 5, 0, setup));
		CHECK(Shown(N::kKind_Clip, N::kPlace_Launch, 5, 2, setup));
		CHECK(Shown(N::kKind_Scene, N::kPlace_Launch, 0, 2, setup));
		CHECK(!Shown(N::kKind_Clip, N::kPlace_Edit, 5, 2, setup));
		CHECK(!Shown(N::kKind_Output, N::kPlace_Edit, 5, 2, setup));
	}
}

// In every editing step of the launch button of track 2, row 4: its track
// name, its clip name in the place for the editing steps, and the CV output
// names of its track.
void TestTheEditingStepsShowTheNamesOfTheEditedButton() {
	const int states[] = { CLauncher::SetupForClipEditing(1, 4), CLauncher::SetupForFillInEditing(1, 4),
		CLauncher::SetupForLandingEditing(1, 4), CLauncher::SetupForIntroEditing(1, 4),
		CLauncher::SetupForOutroEditing(1, 4) };
	for (int setup : states) {
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			CHECK(Shown(N::kKind_Track, N::kPlace_Launch, track, 0, setup) == (track == 1));
			for (int row = 0; row < CLauncher::kRowCount; ++row) {
				CHECK(!Shown(N::kKind_Clip, N::kPlace_Launch, track, row, setup));
				CHECK(Shown(N::kKind_Clip, N::kPlace_Edit, track, row, setup) == (track == 1 && row == 3));
			}
			for (int output = 0; output < CLauncher::kOutputCount; ++output) {
				CHECK(Shown(N::kKind_Output, N::kPlace_Edit, track, output, setup) == (track == 1));
			}
		}
		CHECK(!Shown(N::kKind_Scene, N::kPlace_Launch, 0, 0, setup));
	}
}

// Quantise setup hides every name on the front panel.
void TestQuantiseSetupHidesTheFrontNames() {
	for (int i = 0; i < kFrontNameAreaCount; ++i) {
		CHECK(!N::IsShown(kFrontNameAreas[i], CLauncher::kSetupQuantiseSetup));
	}
}

void TestTheBackPanelShowsEveryName() {
	for (int setup = 0; setup < CLauncher::kSetupCount; ++setup) {
		for (int i = 0; i < kBackNameAreaCount; ++i) {
			CHECK(N::IsShown(kBackNameAreas[i], setup));
		}
	}
}

// No two defaults are ever drawn on top of each other.
void TestShownAreasNeverOverlap() {
	bool overlap = false;
	for (int setup = 0; setup < CLauncher::kSetupCount && !overlap; ++setup) {
		for (int i = 0; i < kFrontNameAreaCount; ++i) {
			const N::TArea& a = kFrontNameAreas[i];
			if (!N::IsShown(a, setup)) {
				continue;
			}
			for (int j = i + 1; j < kFrontNameAreaCount; ++j) {
				const N::TArea& b = kFrontNameAreas[j];
				if (N::IsShown(b, setup) && a.fLeft < b.fRight && b.fLeft < a.fRight && a.fTop < b.fBottom && b.fTop < a.fBottom) {
					overlap = true;
				}
			}
		}
	}
	CHECK(!overlap);
}

void TestDefaultNamesAreThoseOfTheTexts() {
	char name[N::kDefaultNameSize];
	N::DefaultName(*Find(N::kKind_Track, N::kPlace_Launch, 0, 0), name);
	CHECK(Same(name, "Track 1"));
	N::DefaultName(*Find(N::kKind_Track, N::kPlace_Back, 7, 0), name);
	CHECK(Same(name, "Track 8"));
	N::DefaultName(*Find(N::kKind_Clip, N::kPlace_Launch, 4, 0), name);
	CHECK(Same(name, "Clip 1"));
	N::DefaultName(*Find(N::kKind_Clip, N::kPlace_Edit, 4, 7), name);
	CHECK(Same(name, "Clip 8"));
	N::DefaultName(*Find(N::kKind_Scene, N::kPlace_Launch, 0, 0), name);
	CHECK(Same(name, "Scene 1"));
	N::DefaultName(*Find(N::kKind_Scene, N::kPlace_Launch, 0, 7), name);
	CHECK(Same(name, "Scene 8"));
	N::DefaultName(*Find(N::kKind_Output, N::kPlace_Edit, 2, 1), name);
	CHECK(Same(name, "CV Out 3B"));
	N::DefaultName(*Find(N::kKind_Output, N::kPlace_Back, 7, 5), name);
	CHECK(Same(name, "CV Out 8F"));
}

void TestOnlyTrackNamesAreLarge() {
	CHECK(N::IsLarge(*Find(N::kKind_Track, N::kPlace_Launch, 0, 0)));
	CHECK(N::IsLarge(*Find(N::kKind_Track, N::kPlace_Back, 0, 0)));
	CHECK(!N::IsLarge(*Find(N::kKind_Clip, N::kPlace_Launch, 0, 0)));
	CHECK(!N::IsLarge(*Find(N::kKind_Scene, N::kPlace_Launch, 0, 0)));
	CHECK(!N::IsLarge(*Find(N::kKind_Output, N::kPlace_Back, 0, 0)));
}

void TestAnEmptyNameFieldSaysWhatToDo() {
	CHECK(std::strcmp(N::FieldHint(N::TrackNameNumber(0)), "Double-click to set track name") == 0);
	CHECK(std::strcmp(N::FieldHint(N::TrackNameNumber(7)), "Double-click to set track name") == 0);
	CHECK(std::strcmp(N::FieldHint(N::ClipNameNumber(0)), "Double-click to set clip name") == 0);
	CHECK(std::strcmp(N::FieldHint(N::ClipNameNumber(63)), "Double-click to set clip name") == 0);
	CHECK(std::strcmp(N::FieldHint(N::SceneNameNumber(0)), "Double-click to set scene name") == 0);
	CHECK(std::strcmp(N::FieldHint(N::SceneNameNumber(7)), "Double-click to set scene name") == 0);
	CHECK(std::strcmp(N::FieldHint(N::OutputNameNumber(0, 0)), "Double-click to set output name") == 0);
	CHECK(std::strcmp(N::FieldHint(N::OutputNameNumber(7, 5)), "Double-click to set output name") == 0);
}

// The middle of an area, in pixels relative to its display.
float MiddleX(const N::TArea& iArea) {
	return (iArea.fLeft + iArea.fRight) / 2.0f;
}

float MiddleY(const N::TArea& iArea) {
	return (iArea.fTop + iArea.fBottom) / 2.0f;
}

void TestTheNameFieldsLieInsideTheirDisplayAndClearOfTheNames() {
	const N::TRect fields[] = { kFrontNameField, kBackNameField };
	const float widths[] = { kFrontNamesWidth, kBackNamesWidth };
	const float heights[] = { kFrontNamesHeight, kBackNamesHeight };
	const N::TArea* areas[] = { kFrontNameAreas, kBackNameAreas };
	const int counts[] = { kFrontNameAreaCount, kBackNameAreaCount };
	for (int panel = 0; panel < 2; ++panel) {
		const N::TRect& field = fields[panel];
		CHECK(field.fLeft >= 0 && field.fTop >= 0 && field.fRight <= widths[panel] && field.fBottom <= heights[panel]);
		// Tall enough for the host's font, which asserts in smaller fields.
		CHECK(field.fBottom - field.fTop >= 60);
		for (int i = 0; i < counts[panel]; ++i) {
			const N::TArea& area = areas[panel][i];
			CHECK(area.fRight <= field.fLeft || area.fLeft >= field.fRight || area.fBottom <= field.fTop || area.fTop >= field.fBottom);
		}
	}
}

void TestAClickFindsTheShownNameUnderIt() {
	const N::TArea& clip = *Find(N::kKind_Clip, N::kPlace_Launch, 2, 4);
	CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, CLauncher::kSetupLaunchMode, MiddleX(clip), MiddleY(clip)) == &clip);
	CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, CLauncher::kSetupLaunchMode, clip.fLeft, clip.fTop) == &clip);
	CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, CLauncher::kSetupLaunchMode, clip.fRight, MiddleY(clip)) != &clip);
	// Where the editing steps show the edited clip's name, the clip names of
	// row 1 stand in launch mode.
	const N::TArea& edit = *Find(N::kKind_Clip, N::kPlace_Edit, 2, 4);
	const N::TArea& rowOne = *Find(N::kKind_Clip, N::kPlace_Launch, 2, 0);
	CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, CLauncher::kSetupLaunchMode, MiddleX(edit), MiddleY(edit)) == &rowOne);
	const int editing = CLauncher::kSetupFirstClipEditing + CLauncher::ButtonIndex(2, 5);
	CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, editing, MiddleX(edit), MiddleY(edit)) == &edit);
	// A hidden name takes no click: scene names in clip picking.
	const N::TArea& scene = *Find(N::kKind_Scene, N::kPlace_Launch, 0, 3);
	CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, CLauncher::kSetupClipPicking, MiddleX(scene), MiddleY(scene)) == nullptr);
	// Nothing between the names.
	CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, CLauncher::kSetupLaunchMode, 0.0f, 0.0f) == nullptr);
	// Every shown name can be clicked in every setup state.
	for (int setup = 0; setup < CLauncher::kSetupCount; ++setup) {
		for (int i = 0; i < kFrontNameAreaCount; ++i) {
			const N::TArea& area = kFrontNameAreas[i];
			if (N::IsShown(area, setup)) {
				CHECK(N::AreaAt(kFrontNameAreas, kFrontNameAreaCount, setup, MiddleX(area), MiddleY(area)) == &area);
			}
		}
	}
}

void TestAClickOnANameOpensTheField() {
	const N::TArea& track = *Find(N::kKind_Track, N::kPlace_Launch, 3, 0);
	const N::TSelection closed = { N::kField_None, 0 };
	const N::TSelection opened = N::Click(closed, N::kField_Front, &track);
	CHECK(opened.fField == N::kField_Front);
	CHECK(opened.fName == N::TrackNameNumber(3));
	CHECK(N::IsSelected(opened, N::kField_Front, track));
	// Another name moves the field to it.
	const N::TArea& output = *Find(N::kKind_Output, N::kPlace_Edit, 5, 2);
	const N::TSelection moved = N::Click(opened, N::kField_Front, &output);
	CHECK(moved.fField == N::kField_Front);
	CHECK(moved.fName == N::OutputNameNumber(5, 2));
	CHECK(!N::IsSelected(moved, N::kField_Front, track));
	// The same name again closes it.
	const N::TSelection again = N::Click(moved, N::kField_Front, &output);
	CHECK(again.fField == N::kField_None);
	CHECK(!N::IsSelected(again, N::kField_Front, output));
	// Then it opens once more.
	CHECK(N::Click(again, N::kField_Front, &output).fField == N::kField_Front);
	// The same name in another place is selected there too.
	const N::TSelection clip = N::Click(closed, N::kField_Front, Find(N::kKind_Clip, N::kPlace_Launch, 4, 6));
	CHECK(N::IsSelected(clip, N::kField_Front, *Find(N::kKind_Clip, N::kPlace_Edit, 4, 6)));
	CHECK(clip.fName == N::ClipNameNumber(CLauncher::ButtonIndex(4, 7)));
}

void TestEachPanelHasItsOwnField() {
	const N::TArea& backTrack = *Find(N::kKind_Track, N::kPlace_Back, 2, 0);
	const N::TArea& frontTrack = *Find(N::kKind_Track, N::kPlace_Launch, 2, 0);
	const N::TSelection closed = { N::kField_None, 0 };
	const N::TSelection back = N::Click(closed, N::kField_Back, &backTrack);
	CHECK(back.fField == N::kField_Back);
	CHECK(back.fName == N::TrackNameNumber(2));
	CHECK(N::IsSelected(back, N::kField_Back, backTrack));
	// The same name is not drawn as selected on the other panel.
	CHECK(!N::IsSelected(back, N::kField_Front, frontTrack));
	// Clicking it on the front panel opens the front panel's field.
	const N::TSelection front = N::Click(back, N::kField_Front, &frontTrack);
	CHECK(front.fField == N::kField_Front);
	CHECK(N::IsSelected(front, N::kField_Front, frontTrack));
	CHECK(!N::IsSelected(front, N::kField_Back, backTrack));
	// And on the back panel again, the back panel's.
	CHECK(N::Click(front, N::kField_Back, &backTrack).fField == N::kField_Back);
}

void TestAClickBesideTheNamesClosesTheField() {
	const N::TSelection open = { N::kField_Front, 12 };
	const N::TSelection closed = N::Click(open, N::kField_Front, nullptr);
	CHECK(closed.fField == N::kField_None);
	CHECK(closed.fName == 12);
	CHECK(N::Click(closed, N::kField_Front, nullptr).fField == N::kField_None);
}

} // namespace

int main(int argc, char* argv[]) {
	if (argc > 1 && std::strcmp(argv[1], "--field-tags") == 0) {
		for (int name = 0; name < N::kNameCount; ++name) {
			std::printf("front %d %d\n", name, N::NameTag(name));
		}
		return 0;
	}
	if (argc > 1 && std::strcmp(argv[1], "--name-tags") == 0) {
		for (int number = 0; number < N::kNameCount; ++number) {
			std::printf("%d %d\n", number, N::NameTag(number));
		}
		return 0;
	}
	TestEveryNameHasItsAreas();
	TestAreasLieInsideTheirDisplay();
	TestNamesAreNumberedInOrder();
	TestTagsLeadBackToTheirNames();
	TestInLaunchModeTheNamesAboveTheButtonsAreShown();
	TestInClipPickingTheSceneNamesAreHidden();
	TestClearModeAndDuplicateModeShowWhatLaunchModeShows();
	TestTheEditingStepsShowTheNamesOfTheEditedButton();
	TestTheBackPanelShowsEveryName();
	TestQuantiseSetupHidesTheFrontNames();
	TestShownAreasNeverOverlap();
	TestDefaultNamesAreThoseOfTheTexts();
	TestOnlyTrackNamesAreLarge();
	TestAnEmptyNameFieldSaysWhatToDo();
	TestTheNameFieldsLieInsideTheirDisplayAndClearOfTheNames();
	TestAClickFindsTheShownNameUnderIt();
	TestAClickOnANameOpensTheField();
	TestEachPanelHasItsOwnField();
	TestAClickBesideTheNamesClosesTheField();

	return ReportChecks("Names");
}
