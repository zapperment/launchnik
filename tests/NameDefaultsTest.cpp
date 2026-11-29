// Command-line tests for which default names are drawn, and where. Run with
// tests/run.sh.

#include "../Launcher.h"
#include "../NameAreas.h"
#include "../NameDefaults.h"

#include "Check.h"

#include <cstdio>
#include <cstring>

namespace {

typedef CNameDefaults N;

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
	CHECK(static_cast<int>(kFrontNameDefaultsWidth) % 5 == 0);
	CHECK(static_cast<int>(kFrontNameDefaultsHeight) % 5 == 0);
	CHECK(static_cast<int>(kBackNameDefaultsWidth) % 5 == 0);
	CHECK(static_cast<int>(kBackNameDefaultsHeight) % 5 == 0);
	for (int i = 0; i < kFrontNameAreaCount; ++i) {
		const N::TArea& area = kFrontNameAreas[i];
		CHECK(area.fLeft >= 0 && area.fTop >= 0 && area.fRight > area.fLeft && area.fBottom > area.fTop);
		CHECK(area.fRight <= kFrontNameDefaultsWidth && area.fBottom <= kFrontNameDefaultsHeight);
	}
	for (int i = 0; i < kBackNameAreaCount; ++i) {
		const N::TArea& area = kBackNameAreas[i];
		CHECK(area.fLeft >= 0 && area.fTop >= 0 && area.fRight > area.fLeft && area.fBottom > area.fTop);
		CHECK(area.fRight <= kBackNameDefaultsWidth && area.fBottom <= kBackNameDefaultsHeight);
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

const char* KindName(N::TKind iKind) {
	switch (iKind) {
		case N::kKind_Track: return "kKind_Track";
		case N::kKind_Clip: return "kKind_Clip";
		case N::kKind_Scene: return "kKind_Scene";
		case N::kKind_Output: return "kKind_Output";
	}
	return "";
}

const char* PlaceName(N::TPlace iPlace) {
	switch (iPlace) {
		case N::kPlace_Launch: return "kPlace_Launch";
		case N::kPlace_Edit: return "kPlace_Edit";
		case N::kPlace_Back: return "kPlace_Back";
	}
	return "";
}

// What IsShown says for every area in every setup state, in the form of
// luajit tools/make-name-areas.lua --visibility, which tests/run.sh compares
// it with.
void PrintVisibility(const N::TArea iAreas[], int iCount) {
	for (int i = 0; i < iCount; ++i) {
		const N::TArea& area = iAreas[i];
		for (int setup = 0; setup < CLauncher::kSetupCount; ++setup) {
			std::printf("%s %s %d %d %d %d\n", KindName(area.fKind), PlaceName(area.fPlace), area.fTrack, area.fIndex,
				setup, N::IsShown(area, setup) ? 1 : 0);
		}
	}
}

} // namespace

int main(int argc, char* argv[]) {
	if (argc > 1 && std::strcmp(argv[1], "--visibility") == 0) {
		PrintVisibility(kFrontNameAreas, kFrontNameAreaCount);
		PrintVisibility(kBackNameAreas, kBackNameAreaCount);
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
	TestShownAreasNeverOverlap();
	TestDefaultNamesAreThoseOfTheTexts();
	TestOnlyTrackNamesAreLarge();

	return ReportChecks("NameDefaults");
}
