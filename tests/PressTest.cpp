// Command-line tests for what a press changes. Run with tests/run.sh.
//
// A codec for a control surface has to pass the same cases; see docs/adr/0002.

#include "../Launcher.h"
#include "../Press.h"

#include "Check.h"

namespace {

bool IsChange(const CPress::TChange& iChange, CPress::EProperty iProperty, int iIndex, int iValue) {
	return iChange.fProperty == iProperty && iChange.fIndex == iIndex && iChange.fValue == iValue;
}

// The switches that a change sets, all in one number: whether there is a
// clip, fill-in, landing, intro or outro, its colour and one-bar pattern.
enum ESwitch { kPresentSwitch, kColourSwitch, kOneBarPatternSwitch };

int SwitchOf(int iPacked, ESwitch iSwitch) {
	const CLauncher::TSwitches switches = CLauncher::UnpackSwitches(iPacked);
	switch (iSwitch) {
		case kPresentSwitch: return switches.fPresent ? 1 : 0;
		case kColourSwitch: return switches.fColour;
		default: return switches.fOneBarPattern ? 1 : 0;
	}
}

// Whether a change sets the switches, with one of them iValue.
bool IsSwitchChange(const CPress::TChange& iChange, CPress::EProperty iProperty, ESwitch iSwitch, int iIndex, int iValue) {
	return iChange.fProperty == iProperty && iChange.fIndex == iIndex && SwitchOf(iChange.fValue, iSwitch) == iValue;
}

// The colours of the clips of a scene, by track, which clearing keeps.
const int kColours[CLauncher::kTrackCount] = { 1, 2, 3, 5, 7, 9, 11, 13 };

bool IsNoChange(const CPress::TChange& iChange) {
	return iChange.fProperty == CPress::kNothing;
}

const int kLaunchMode = CLauncher::kSetupLaunchMode;
const int kClipPicking = CLauncher::kSetupClipPicking;

void TestLaunchModeSelectsTheClip() {
	CHECK(IsChange(CPress::LaunchButton(kLaunchMode, 2, 5, true, CPress::Edited(false)), CPress::kSelection, 2, 5));
	CHECK(IsChange(CPress::LaunchButton(kLaunchMode, 7, 8, true, CPress::Edited(false)), CPress::kSelection, 7, 8));
}

void TestLaunchModeEmptyLaunchButtonSelectsStop() {
	CHECK(IsChange(CPress::LaunchButton(kLaunchMode, 2, 5, false, CPress::Edited(false)), CPress::kSelection, 2, CLauncher::kSelectionStop));
}

void TestStopButtonSelectsStopInEveryMode() {
	CHECK(IsChange(CPress::StopButton(4), CPress::kSelection, 4, CLauncher::kSelectionStop));
}

void TestSetupButtonSwitchesBetweenLaunchModeAndClipPicking() {
	CHECK(IsChange(CPress::SetupButton(kLaunchMode), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::SetupButton(kClipPicking), CPress::kSetup, 0, kLaunchMode));
	// From clip editing it leaves setup mode altogether.
	CHECK(IsChange(CPress::SetupButton(CLauncher::SetupForClipEditing(3, 3)), CPress::kSetup, 0, kLaunchMode));
}

void TestClipPickingOpensThePressedLaunchButton() {
	CHECK(IsChange(CPress::LaunchButton(kClipPicking, 0, 1, false, CPress::Edited(false)), CPress::kSetup, 0, 2));
	CHECK(IsChange(CPress::LaunchButton(kClipPicking, 7, 8, true, CPress::Edited(false)), CPress::kSetup, 0, 65));
	CHECK(IsChange(CPress::LaunchButton(kClipPicking, 3, 6, true, CPress::Edited(false)), CPress::kSetup, 0, CLauncher::SetupForClipEditing(3, 6)));
}

void TestClipEditingToggleSwitchesThePickedClip() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	CHECK(IsSwitchChange(CPress::LaunchButton(editing, 7, 1, false, CPress::Edited(false)), CPress::kClipSwitches, kPresentSwitch, picked, 1));
	CHECK(IsSwitchChange(CPress::LaunchButton(editing, 7, 1, false, CPress::Edited(true)), CPress::kClipSwitches, kPresentSwitch, picked, 0));
}

void TestBackButtonGoesBackOneStep() {
	CHECK(IsNoChange(CPress::BackButton(kLaunchMode)));
	CHECK(IsChange(CPress::BackButton(kClipPicking), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::BackButton(CLauncher::SetupForClipEditing(3, 6)), CPress::kSetup, 0, kClipPicking));
	// From fill-in editing it returns to clip editing of the same launch
	// button, and from landing editing to fill-in editing.
	CHECK(IsChange(CPress::BackButton(CLauncher::SetupForFillInEditing(3, 6)), CPress::kSetup, 0, CLauncher::SetupForClipEditing(3, 6)));
	CHECK(IsChange(CPress::BackButton(CLauncher::SetupForLandingEditing(3, 6)), CPress::kSetup, 0, CLauncher::SetupForFillInEditing(3, 6)));
	// From intro editing to landing editing, and from outro editing to intro
	// editing.
	CHECK(IsChange(CPress::BackButton(CLauncher::SetupForIntroEditing(3, 6)), CPress::kSetup, 0, CLauncher::SetupForLandingEditing(3, 6)));
	CHECK(IsChange(CPress::BackButton(CLauncher::SetupForOutroEditing(3, 6)), CPress::kSetup, 0, CLauncher::SetupForIntroEditing(3, 6)));
}

void TestHoldingTheBackButtonReturnsToClipPicking() {
	CHECK(IsChange(CPress::HeldBackButton(CLauncher::SetupForFillInEditing(3, 6)), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::HeldBackButton(CLauncher::SetupForLandingEditing(3, 6)), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::HeldBackButton(CLauncher::SetupForIntroEditing(3, 6)), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::HeldBackButton(CLauncher::SetupForOutroEditing(3, 6)), CPress::kSetup, 0, kClipPicking));
	// Elsewhere a hold does what a click does.
	CHECK(IsChange(CPress::HeldBackButton(CLauncher::SetupForClipEditing(3, 6)), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::HeldBackButton(kClipPicking), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::HeldBackButton(CLauncher::kSetupClearMode), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::HeldBackButton(CLauncher::kSetupSourcePicking), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsNoChange(CPress::HeldBackButton(kLaunchMode)));
}

void TestAHoldLastsAtLeastTheHoldTime() {
	const int pressed = CPress::PressTime(5000000000LL);
	CHECK(!CPress::IsHold(pressed, CPress::PressTime(5000199999LL)));
	CHECK(CPress::IsHold(pressed, CPress::PressTime(5000200000LL)));
	CHECK(CPress::IsHold(pressed, CPress::PressTime(5030000000LL)));
	// across the wrap of the press time
	const int beforeWrap = CPress::kPressTimeSteps - 100;
	CHECK(!CPress::IsHold(beforeWrap, 99));
	CHECK(CPress::IsHold(beforeWrap, 100));
	CHECK(CPress::PressTime(-1000) >= 0);
}

// A step of a unipolar or bipolar value, which is counted in quarter steps.
const int kStep = CLauncher::kQuarterStepCount;

// The four settings of a CV output that a change sets, all in one number.
enum ESetting { kPatternSetting, kUnipolarSetting, kBipolarSetting, kTransitionSetting };

int SettingOf(int iPacked, ESetting iSetting) {
	const CLauncher::TOutputSettings settings = CLauncher::UnpackOutputSettings(iPacked);
	switch (iSetting) {
		case kPatternSetting: return settings.fPattern;
		case kUnipolarSetting: return settings.fUnipolar;
		case kBipolarSetting: return settings.fBipolar;
		default: return settings.fTransition;
	}
}

// Whether a change sets a CV output's settings, with one of them iValue.
bool IsSettingChange(const CPress::TChange& iChange, CPress::EProperty iProperty, ESetting iSetting, int iIndex, int iOutput, int iValue) {
	return iChange.fProperty == iProperty && iChange.fIndex == iIndex && iChange.fOutput == iOutput && SettingOf(iChange.fValue, iSetting) == iValue;
}

// Output A in pattern mode, B unipolar, C bipolar, the others as on a new
// device; transitions off, except C at B and D at D.
CPress::TEdited MixedModes(bool iPresent) {
	CPress::TEdited edited = CPress::Edited(iPresent);
	edited.fCVModes[2] = CLauncher::kCVModeBipolar;
	edited.fTransitions[2] = CLauncher::kTransitionB;
	edited.fTransitions[3] = CLauncher::kTransitionD;
	return edited;
}

void TestClipEditingColourRows() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	for (int column = 0; column < 7; ++column) {
		CHECK(IsSwitchChange(CPress::LaunchButton(editing, column, 1, false, CPress::Edited(true)), CPress::kClipSwitches, kColourSwitch, picked, column));
		CHECK(IsSwitchChange(CPress::LaunchButton(editing, column, 2, false, CPress::Edited(true)), CPress::kClipSwitches, kColourSwitch, picked, 7 + column));
	}
	// Column 8 of the second colour row is not a control.
	CHECK(IsNoChange(CPress::LaunchButton(editing, 7, 2, false, CPress::Edited(true))));
}

void TestClipEditingPatternMode() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	// Output A, in row 3, is in pattern mode: all eight columns are patterns.
	// The first is the one chosen, and clicking it leaves no pattern.
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 0, 3, false, MixedModes(true)), CPress::kClipOutput, kPatternSetting, picked, 0, CLauncher::kNoPattern));
	for (int column = 1; column < 8; ++column) {
		CHECK(IsSettingChange(CPress::LaunchButton(editing, column, 3, false, MixedModes(true)), CPress::kClipOutput, kPatternSetting, picked, 0, column));
	}
	// With no pattern, any column chooses its pattern, the first included,
	// and the other settings stay.
	CPress::TEdited none = MixedModes(true);
	none.fPatterns[0] = CLauncher::kNoPattern;
	none.fUnipolar[0] = 9;
	for (int column = 0; column < 8; ++column) {
		const CPress::TChange change = CPress::LaunchButton(editing, column, 3, false, none);
		CHECK(IsSettingChange(change, CPress::kClipOutput, kPatternSetting, picked, 0, column));
		CHECK(IsSettingChange(change, CPress::kClipOutput, kUnipolarSetting, picked, 0, 9));
	}
}

void TestClipEditingRecNRunModeChangesNothing() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	CPress::TEdited edited = MixedModes(true);
	edited.fCVModes[0] = CLauncher::kCVModeRecNRun;
	for (int column = 0; column < 8; ++column) {
		CHECK(IsNoChange(CPress::LaunchButton(editing, column, 3, false, edited)));
	}
	// The same in fill-in editing.
	const CPress::TClipValues clip = {};
	const CPress::TChanges changes = CPress::FillInEditingLaunchButton(CLauncher::SetupForFillInEditing(3, 6), 2, 3, edited, clip);
	CHECK(changes.fCount == 0);
}

void TestClipEditingUnipolarAndBipolarValues() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	for (int column = 0; column < 7; ++column) {
		// The values are unipolar 0 and bipolar 0, whose own buttons raise
		// them by a quarter step; the other buttons set their step.
		const int unipolar = column == 0 ? 1 : column * kStep;
		const int bipolar = column == CLauncher::kBipolarZero ? CLauncher::kBipolarZeroValue + 1 : column * kStep;
		CHECK(IsSettingChange(CPress::LaunchButton(editing, column, 4, false, MixedModes(true)), CPress::kClipOutput, kUnipolarSetting, picked, 1, unipolar));
		CHECK(IsSettingChange(CPress::LaunchButton(editing, column, 5, false, MixedModes(true)), CPress::kClipOutput, kBipolarSetting, picked, 2, bipolar));
		CHECK(IsSettingChange(CPress::LaunchButton(editing, column, 8, false, MixedModes(true)), CPress::kClipOutput, kUnipolarSetting, picked, 5, unipolar));
	}
}

// A press of the button that is lit raises the value by a quarter of the way
// to the next button, three times, and then goes back; any other button sets
// its own value; the top button stays as it is. The same goes for a fill-in.
void TestAPressOfTheLitButtonRaisesTheValue() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	CPress::TEdited edited = MixedModes(true);
	edited.fUnipolar[1] = 2 * kStep;
	edited.fBipolar[2] = 4 * kStep;
	for (int press = 1; press <= 4; ++press) {
		const CPress::TChange unipolar = CPress::LaunchButton(editing, 2, 4, false, edited);
		CHECK(IsSettingChange(unipolar, CPress::kClipOutput, kUnipolarSetting, picked, 1, 2 * kStep + press % 4));
		edited.fUnipolar[1] = SettingOf(unipolar.fValue, kUnipolarSetting);
		const CPress::TChange bipolar = CPress::LaunchButton(editing, 4, 5, false, edited);
		CHECK(IsSettingChange(bipolar, CPress::kClipOutput, kBipolarSetting, picked, 2, 4 * kStep + press % 4));
		edited.fBipolar[2] = SettingOf(bipolar.fValue, kBipolarSetting);
	}
	// Another button forgets the quarter steps.
	edited.fUnipolar[1] = 2 * kStep + 3;
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 5, 4, false, edited), CPress::kClipOutput, kUnipolarSetting, picked, 1, 5 * kStep));
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 1, 4, false, edited), CPress::kClipOutput, kUnipolarSetting, picked, 1, 1 * kStep));
	// The top button does not raise, the bottom one of a bipolar output does.
	edited.fUnipolar[1] = 6 * kStep;
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 6, 4, false, edited), CPress::kClipOutput, kUnipolarSetting, picked, 1, 6 * kStep));
	edited.fBipolar[2] = 0;
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 0, 5, false, edited), CPress::kClipOutput, kBipolarSetting, picked, 2, 1));

	const CPress::TChanges fillIn = CPress::FillInEditingLaunchButton(CLauncher::SetupForFillInEditing(3, 6), 0, 5, edited, CPress::TClipValues());
	CHECK(fillIn.fCount == 1 && IsSettingChange(fillIn.fChanges[0], CPress::kFillInOutput, kBipolarSetting, picked, 2, 1));
}

void TestClipEditingTransitionButtonGoesRound() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 7, 4, false, MixedModes(true)), CPress::kClipOutput, kTransitionSetting, picked, 1, CLauncher::kTransitionA));
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 7, 5, false, MixedModes(true)), CPress::kClipOutput, kTransitionSetting, picked, 2, CLauncher::kTransitionC));
	// After D it is off again.
	CHECK(IsSettingChange(CPress::LaunchButton(editing, 7, 6, false, MixedModes(true)), CPress::kClipOutput, kTransitionSetting, picked, 3, CLauncher::kTransitionOff));
}

void TestClipEditingUnusedLaunchButtonsDoNothing() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	CHECK(IsNoChange(CPress::LaunchButton(editing, 7, 2, true, CPress::Edited(true))));
}

void TestClipEditingWithoutClipHasNoColourOrCVControls() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	for (int row = 1; row <= 8; ++row) {
		CHECK(IsNoChange(CPress::LaunchButton(editing, 2, row, false, MixedModes(false))));
	}
	CHECK(IsNoChange(CPress::LaunchButton(editing, 7, 4, false, MixedModes(false))));
}

void TestLaunchHoldsTheRelaunchPressInLaunchModeOnly() {
	CHECK(IsChange(CPress::RelaunchButton(kLaunchMode, 2, true), CPress::kRelaunch, 2, 1));
	CHECK(IsNoChange(CPress::RelaunchButton(kClipPicking, 2, true)));
	CHECK(IsNoChange(CPress::RelaunchButton(CLauncher::SetupForClipEditing(3, 6), 2, true)));
	// Letting go is passed on in every mode.
	CHECK(IsChange(CPress::RelaunchButton(kClipPicking, 2, false), CPress::kRelaunch, 2, 0));
	CHECK(IsNoChange(CPress::RelaunchButton(kLaunchMode, 8, true)));
}

void TestAShowPressShowsAClipInLaunchModeOnly() {
	CHECK(IsChange(CPress::ShowButton(kLaunchMode, 2, 5, true, true), CPress::kShow, 0, CLauncher::ButtonIndex(2, 5) + 1));
	CHECK(IsChange(CPress::ShowButton(kLaunchMode, 0, 1, true, true), CPress::kShow, 0, 1));
	CHECK(IsChange(CPress::ShowButton(kLaunchMode, 7, 8, true, true), CPress::kShow, 0, 64));
	// An empty launch button shows nothing.
	CHECK(IsNoChange(CPress::ShowButton(kLaunchMode, 2, 5, false, true)));
	CHECK(IsNoChange(CPress::ShowButton(kClipPicking, 2, 5, true, true)));
	CHECK(IsNoChange(CPress::ShowButton(CLauncher::kSetupClearMode, 2, 5, true, true)));
	CHECK(IsNoChange(CPress::ShowButton(CLauncher::SetupForClipEditing(3, 6), 2, 5, true, true)));
	CHECK(IsNoChange(CPress::ShowButton(kLaunchMode, 8, 5, true, true)));
	CHECK(IsNoChange(CPress::ShowButton(kLaunchMode, 2, 9, true, true)));
	// Letting go is passed on in every mode.
	CHECK(IsChange(CPress::ShowButton(kClipPicking, 2, 5, false, false), CPress::kShow, 0, 0));
}

void TestSceneButtonSelectsItsRowOnEveryTrack() {
	const bool holdsClip[8] = { true, true, true, true, true, true, true, true };
	const CPress::TChanges changes = CPress::SceneButton(kLaunchMode, 3, holdsClip, kColours, 0);
	CHECK(changes.fCount == 16);
	for (int track = 0; track < 8; ++track) {
		CHECK(IsChange(changes.fChanges[track], CPress::kSelection, track, 3));
		// Each track's relaunch press is held down as well.
		CHECK(IsChange(changes.fChanges[8 + track], CPress::kRelaunch, track, 1));
	}
}

void TestSceneButtonStopsTracksWithAnEmptyLaunchButton() {
	const bool holdsClip[8] = { true, false, false, true, false, false, false, true };
	const CPress::TChanges changes = CPress::SceneButton(kLaunchMode, 8, holdsClip, kColours, 0);
	CHECK(changes.fCount == 16);
	for (int track = 0; track < 8; ++track) {
		CHECK(IsChange(changes.fChanges[track], CPress::kSelection, track, holdsClip[track] ? 8 : CLauncher::kSelectionStop));
	}
}

void TestSceneButtonOfAnEmptySceneStopsEveryTrack() {
	const bool holdsClip[8] = { false, false, false, false, false, false, false, false };
	const CPress::TChanges changes = CPress::SceneButton(kLaunchMode, 1, holdsClip, kColours, 0);
	CHECK(changes.fCount == 16);
	for (int track = 0; track < 8; ++track) {
		CHECK(IsChange(changes.fChanges[track], CPress::kSelection, track, CLauncher::kSelectionStop));
	}
}

void TestSceneButtonDoesNothingInClipEditing() {
	const bool holdsClip[8] = { true, true, true, true, true, true, true, true };
	CHECK(CPress::SceneButton(CLauncher::SetupForClipEditing(3, 6), 3, holdsClip, kColours, 0).fCount == 0);
}

void TestSceneButtonInClipPickingChoosesItsLengthAndLeavesSetupMode() {
	const bool holdsClip[8] = { true, true, true, true, true, true, true, true };
	// From the bottom: immediate, one beat, half a bar, 1, 2, 4, 8 and 16 bars.
	for (int scene = 1; scene <= 8; ++scene) {
		const CPress::TChanges changes = CPress::SceneButton(kClipPicking, scene, holdsClip, kColours, 0);
		CHECK(changes.fCount == 2);
		CHECK(IsChange(changes.fChanges[0], CPress::kLength, 0, 8 - scene));
		CHECK(IsChange(changes.fChanges[1], CPress::kSetup, 0, kLaunchMode));
	}
}

const int kClearMode = CLauncher::kSetupClearMode;

void TestClearButtonSwitchesBetweenLaunchModeAndClearMode() {
	CHECK(IsChange(CPress::ClearButton(kLaunchMode), CPress::kSetup, 0, kClearMode));
	CHECK(IsChange(CPress::ClearButton(kClearMode), CPress::kSetup, 0, kLaunchMode));
	// In setup mode it does nothing.
	CHECK(IsNoChange(CPress::ClearButton(kClipPicking)));
	CHECK(IsNoChange(CPress::ClearButton(CLauncher::SetupForClipEditing(3, 6))));
	CHECK(IsNoChange(CPress::ClearButton(CLauncher::SetupForFillInEditing(3, 6))));
	CHECK(IsNoChange(CPress::ClearButton(CLauncher::SetupForLandingEditing(3, 6))));
}

// The second click of a double-click leaves the clear mode the first
// entered and asks for the undo message; elsewhere it is a plain press.
void TestDoubleClickOnTheClearButtonUndoes() {
	const CPress::TChanges undo = CPress::ClearButtonDoubleClick(kClearMode, 0);
	CHECK(undo.fCount == 2);
	CHECK(IsChange(undo.fChanges[0], CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(undo.fChanges[1], CPress::kDuplicate, 0, CLauncher::UndoOf(0)));
	const CPress::TChanges next = CPress::ClearButtonDoubleClick(kClearMode, CLauncher::UndoOf(0));
	CHECK(IsChange(next.fChanges[1], CPress::kDuplicate, 0, CLauncher::UndoOf(CLauncher::UndoOf(0))));
	const CPress::TChanges enter = CPress::ClearButtonDoubleClick(kLaunchMode, 0);
	CHECK(enter.fCount == 1);
	CHECK(IsChange(enter.fChanges[0], CPress::kSetup, 0, kClearMode));
	CHECK(CPress::ClearButtonDoubleClick(kClipPicking, 0).fCount == 0);
}

void TestBackButtonLeavesClearMode() {
	CHECK(IsNoChange(CPress::SetupButton(kClearMode)));
	CHECK(IsChange(CPress::BackButton(kClearMode), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsNoChange(CPress::ForwardButton(kClearMode, true)));
}

void TestClearModeEmptiesThePressedLaunchButtonAndReturns() {
	const int current = CLauncher::ClearOfButton(1, 2, 0);
	const CPress::TChanges changes = CPress::ClearModeLaunchButton(kClearMode, 3, 6, true, 4, CLauncher::kCVModePattern, 0, current);
	CHECK(changes.fCount == 3);
	CHECK(IsSwitchChange(changes.fChanges[0], CPress::kClipSwitches, kPresentSwitch, CLauncher::ButtonIndex(3, 6), 0));
	// The duplicate property tells the realtime code to send the clear
	// message, should the track be in Rec'n'Run mode.
	CHECK(IsChange(changes.fChanges[1], CPress::kDuplicate, 0, CLauncher::ClearOfButton(3, 6, current)));
	CHECK(IsChange(changes.fChanges[2], CPress::kSetup, 0, kLaunchMode));
}

void TestClearModeLeavesAnEmptyLaunchButtonEmpty() {
	const CPress::TChanges changes = CPress::ClearModeLaunchButton(kClearMode, 3, 6, false, 4, CLauncher::kCVModePattern, 0, 0);
	CHECK(changes.fCount == 1);
	CHECK(IsChange(changes.fChanges[0], CPress::kSetup, 0, kLaunchMode));
}

void TestClearModeLaunchButtonDoesNothingElsewhere() {
	CHECK(CPress::ClearModeLaunchButton(kLaunchMode, 3, 6, true, 4, CLauncher::kCVModePattern, 0, 0).fCount == 0);
	CHECK(CPress::ClearModeLaunchButton(kClipPicking, 3, 6, true, 4, CLauncher::kCVModePattern, 0, 0).fCount == 0);
	CHECK(CPress::ClearModeLaunchButton(CLauncher::SetupForClipEditing(3, 6), 3, 6, true, 4, CLauncher::kCVModePattern, 0, 0).fCount == 0);
	// And the ordinary rules do nothing in clear mode, not even a relaunch.
	CHECK(IsNoChange(CPress::LaunchButton(kClearMode, 3, 6, true, CPress::Edited(false))));
	CHECK(IsNoChange(CPress::RelaunchButton(kClearMode, 3, true)));
}

void TestSceneButtonInClearModeEmptiesItsSceneAndReturns() {
	const bool holdsClip[8] = { true, false, true, false, false, false, false, true };
	const int current = CLauncher::DuplicateOfScene(1, 2, 0);
	const CPress::TChanges changes = CPress::SceneButton(kClearMode, 5, holdsClip, kColours, current);
	CHECK(changes.fCount == 5);
	CHECK(IsSwitchChange(changes.fChanges[0], CPress::kClipSwitches, kPresentSwitch, CLauncher::ButtonIndex(0, 5), 0));
	CHECK(IsSwitchChange(changes.fChanges[1], CPress::kClipSwitches, kPresentSwitch, CLauncher::ButtonIndex(2, 5), 0));
	CHECK(IsSwitchChange(changes.fChanges[2], CPress::kClipSwitches, kPresentSwitch, CLauncher::ButtonIndex(7, 5), 0));
	CHECK(IsChange(changes.fChanges[3], CPress::kDuplicate, 0, CLauncher::ClearOfScene(5, current)));
	CHECK(IsChange(changes.fChanges[4], CPress::kSetup, 0, kLaunchMode));

	// A scene without clips only returns to launch mode.
	const bool none[8] = { false, false, false, false, false, false, false, false };
	const CPress::TChanges nothing = CPress::SceneButton(kClearMode, 5, none, kColours, 0);
	CHECK(nothing.fCount == 1);
	CHECK(IsChange(nothing.fChanges[0], CPress::kSetup, 0, kLaunchMode));
}

const int kQuantiseMode = CLauncher::kSetupQuantiseMode;

const int kQuantiseSetup = CLauncher::kSetupQuantiseSetup;

void TestQuantiseButtonSwitchesBetweenClipPickingAndQuantiseSetup() {
	CHECK(IsChange(CPress::QuantiseButton(kClipPicking, true, 0), CPress::kSetup, 0, kQuantiseSetup));
	CHECK(IsNoChange(CPress::QuantiseButton(kClipPicking, false, 0)));
	CHECK(IsChange(CPress::QuantiseButton(kQuantiseSetup, true, 0), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::QuantiseButton(kQuantiseSetup, false, 0), CPress::kSetup, 0, kClipPicking));
	// The back button returns to clip picking, the setup button leaves setup
	// mode; clear, duplicate and record do nothing.
	CHECK(IsChange(CPress::BackButton(kQuantiseSetup), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::HeldBackButton(kQuantiseSetup), CPress::kSetup, 0, kClipPicking));
	CHECK(IsChange(CPress::SetupButton(kQuantiseSetup), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsNoChange(CPress::ClearButton(kQuantiseSetup)));
	CHECK(IsNoChange(CPress::DuplicateButton(kQuantiseSetup)));
	CHECK(IsNoChange(CPress::ForwardButton(kQuantiseSetup, true)));
}

// The second click of a double-click leaves the quantise mode the first
// entered and asks for the bake message; elsewhere it is a plain press.
void TestDoubleClickOnTheQuantiseButtonBakes() {
	const CPress::TChanges bake = CPress::QuantiseButtonDoubleClick(kQuantiseMode, true, 0);
	CHECK(bake.fCount == 2);
	CHECK(IsChange(bake.fChanges[0], CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(bake.fChanges[1], CPress::kDuplicate, 0, CLauncher::BakeOf(0)));
	const CPress::TChanges next = CPress::QuantiseButtonDoubleClick(kQuantiseMode, true, CLauncher::BakeOf(0));
	CHECK(IsChange(next.fChanges[1], CPress::kDuplicate, 0, CLauncher::BakeOf(CLauncher::BakeOf(0))));
	const CPress::TChanges enter = CPress::QuantiseButtonDoubleClick(kLaunchMode, true, 0);
	CHECK(enter.fCount == 1);
	CHECK(IsChange(enter.fChanges[0], CPress::kSetup, 0, kQuantiseMode));
	// In clip picking it opens quantise setup, and closes it again.
	const CPress::TChanges setup = CPress::QuantiseButtonDoubleClick(kClipPicking, true, 0);
	CHECK(setup.fCount == 1);
	CHECK(IsChange(setup.fChanges[0], CPress::kSetup, 0, kQuantiseSetup));
	const CPress::TChanges back = CPress::QuantiseButtonDoubleClick(kQuantiseSetup, true, 0);
	CHECK(back.fCount == 1);
	CHECK(IsChange(back.fChanges[0], CPress::kSetup, 0, kClipPicking));
	// Without a Rec'n'Run track it is a refused press.
	const CPress::TChanges refused = CPress::QuantiseButtonDoubleClick(kLaunchMode, false, 0);
	CHECK(refused.fCount == 1);
	CHECK(IsChange(refused.fChanges[0], CPress::kDuplicate, 0, CLauncher::RefusedQuantiseOf(0)));
}

void TestQuantiseSetupLaunchButtonsChangeTheQuantisation() {
	typedef CLauncher::TQuantisation Q;
	// A new device has ON; here it starts from OFF.
	const int off = CLauncher::kDefaultQuantisation - CLauncher::kQuantiseOn;
	// OFF/ON/AUTO steps through the setting, keeping the rest.
	const CPress::TChange on = CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 7, 1, off);
	CHECK(on.fProperty == CPress::kQuantisation);
	Q q = CLauncher::UnpackQuantisation(on.fValue);
	CHECK(q.fSetting == CLauncher::kQuantiseOn && q.fGrid == 1 && !q.fTriplets && !q.fShuffle && q.fShuffleAmount == 1);
	q = CLauncher::UnpackQuantisation(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 7, 1, on.fValue).fValue);
	CHECK(q.fSetting == CLauncher::kQuantiseAuto);
	CHECK(CLauncher::UnpackQuantisation(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 7, 1, CLauncher::PackQuantisation(q)).fValue).fSetting == CLauncher::kQuantiseOff);
	// While OFF, nothing else does anything.
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 3, 1, off)));
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 0, 1, off)));
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 7, 2, off)));
	// A grid chooses itself; TRIPLETS and SHUFFLE switch.
	q = CLauncher::UnpackQuantisation(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 3, 1, on.fValue).fValue);
	CHECK(q.fGrid == 2 && q.fSetting == CLauncher::kQuantiseOn);
	q = CLauncher::UnpackQuantisation(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 0, 1, CLauncher::PackQuantisation(q)).fValue);
	CHECK(q.fTriplets && q.fGrid == 2);
	// The amounts do nothing while shuffle is off.
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 4, 2, CLauncher::PackQuantisation(q))));
	q = CLauncher::UnpackQuantisation(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 7, 2, CLauncher::PackQuantisation(q)).fValue);
	CHECK(q.fShuffle && q.fShuffleAmount == 1);
	q = CLauncher::UnpackQuantisation(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 6, 2, CLauncher::PackQuantisation(q)).fValue);
	CHECK(q.fShuffleAmount == 5);
	// The first track of scene 2 and the scenes below do nothing; the same
	// grid again changes nothing.
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 0, 2, CLauncher::PackQuantisation(q))));
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 3, 3, CLauncher::PackQuantisation(q))));
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kQuantiseSetup, 3, 1, CLauncher::PackQuantisation(q))));
	// Outside quantise setup it does nothing, and in quantise setup an
	// ordinary launch press does nothing.
	CHECK(IsNoChange(CPress::QuantiseSetupLaunchButton(kClipPicking, 7, 1, off)));
	CHECK(IsNoChange(CPress::LaunchButton(kQuantiseSetup, 7, 1, true, CPress::Edited(true))));
	bool holds[CLauncher::kTrackCount] = {};
	int colours[CLauncher::kTrackCount] = {};
	CHECK(CPress::SceneButton(kQuantiseSetup, 1, holds, colours, 0).fCount == 0);
}

void TestQuantiseButtonSwitchesBetweenLaunchModeAndQuantiseMode() {
	CHECK(IsChange(CPress::QuantiseButton(kLaunchMode, true, 0), CPress::kSetup, 0, kQuantiseMode));
	CHECK(IsChange(CPress::QuantiseButton(kQuantiseMode, true, 0), CPress::kSetup, 0, kLaunchMode));
	// Without a track in Rec'n'Run mode it only writes a refused quantise,
	// so that the big display shows an alert box, but quantise mode is
	// always left.
	CHECK(IsChange(CPress::QuantiseButton(kLaunchMode, false, 0), CPress::kDuplicate, 0, CLauncher::RefusedQuantiseOf(0)));
	CHECK(IsChange(CPress::QuantiseButton(kQuantiseMode, false, 0), CPress::kSetup, 0, kLaunchMode));
	// In the editing steps, clear mode, duplicate mode and record mode it
	// does nothing, and the other mode buttons do nothing in quantise mode,
	// except the back button, which returns to launch mode.
	CHECK(IsNoChange(CPress::QuantiseButton(CLauncher::SetupForOutroEditing(3, 6), true, 0)));
	CHECK(IsNoChange(CPress::QuantiseButton(kClearMode, true, 0)));
	CHECK(IsNoChange(CPress::QuantiseButton(CLauncher::kSetupSourcePicking, true, 0)));
	CHECK(IsNoChange(CPress::QuantiseButton(CLauncher::SetupForSceneDestinationPicking(3), true, 0)));
	CHECK(IsNoChange(CPress::QuantiseButton(CLauncher::kSetupRecordMode, true, 0)));
	CHECK(IsNoChange(CPress::SetupButton(kQuantiseMode)));
	CHECK(IsNoChange(CPress::ClearButton(kQuantiseMode)));
	CHECK(IsNoChange(CPress::DuplicateButton(kQuantiseMode)));
	CHECK(IsNoChange(CPress::RecordButton(kQuantiseMode, CLauncher::kRecordInactive, 0)));
	CHECK(IsNoChange(CPress::ForwardButton(kQuantiseMode, true)));
	CHECK(IsChange(CPress::BackButton(kQuantiseMode), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::HeldBackButton(kQuantiseMode), CPress::kSetup, 0, kLaunchMode));
}

void TestQuantiseModeQuantisesThePressedLaunchButtonAndReturns() {
	const int current = CLauncher::ClearOfButton(1, 2, 0);
	const CPress::TChanges changes = CPress::QuantiseModeLaunchButton(kQuantiseMode, 3, 6, true, true, CLauncher::kCVModeRecNRun, 0, current);
	CHECK(changes.fCount == 2);
	CHECK(IsChange(changes.fChanges[0], CPress::kDuplicate, 0, CLauncher::QuantiseOfButton(3, 6, current)));
	CHECK(IsChange(changes.fChanges[1], CPress::kSetup, 0, kLaunchMode));
	// So does a clip of a live track in pattern mode, with its pattern, 1..8.
	const CPress::TChanges pattern = CPress::QuantiseModeLaunchButton(kQuantiseMode, 3, 6, true, true, CLauncher::kCVModePattern, 4, current);
	CHECK(pattern.fCount == 2 && IsChange(pattern.fChanges[0], CPress::kDuplicate, 0, CLauncher::QuantiseOfButton(3, 6, current)));
	// A launch button of a track that is not live, or that holds no clip,
	// does nothing.
	CHECK(CPress::QuantiseModeLaunchButton(kQuantiseMode, 3, 6, false, true, CLauncher::kCVModeRecNRun, 0, current).fCount == 0);
	CHECK(CPress::QuantiseModeLaunchButton(kQuantiseMode, 3, 6, true, false, CLauncher::kCVModeRecNRun, 0, current).fCount == 0);
	// A clip of a live track without a Rec'n'Run pattern is refused, with
	// an alert, and quantise mode stays.
	const CPress::TChanges unipolar = CPress::QuantiseModeLaunchButton(kQuantiseMode, 3, 6, true, true, CLauncher::kCVModeUnipolar, 0, current);
	CHECK(unipolar.fCount == 1 && IsChange(unipolar.fChanges[0], CPress::kDuplicate, 0, CLauncher::RefusedQuantisePatternOf(current)));
	const CPress::TChanges noPattern = CPress::QuantiseModeLaunchButton(kQuantiseMode, 3, 6, true, true, CLauncher::kCVModePattern, CLauncher::kNoPattern, current);
	CHECK(noPattern.fCount == 1 && IsChange(noPattern.fChanges[0], CPress::kDuplicate, 0, CLauncher::RefusedQuantisePatternOf(current)));
	// Nor does a press elsewhere, and the ordinary rules do nothing in
	// quantise mode.
	CHECK(CPress::QuantiseModeLaunchButton(kLaunchMode, 3, 6, true, true, CLauncher::kCVModeRecNRun, 0, current).fCount == 0);
	CHECK(CPress::QuantiseModeLaunchButton(kClearMode, 3, 6, true, true, CLauncher::kCVModeRecNRun, 0, current).fCount == 0);
	CHECK(IsNoChange(CPress::LaunchButton(kQuantiseMode, 3, 6, true, CPress::Edited(false))));
	CHECK(IsNoChange(CPress::RelaunchButton(kQuantiseMode, 3, true)));
	CHECK(IsNoChange(CPress::ShowButton(kQuantiseMode, 3, 6, true, true)));
}

void TestSceneButtonInQuantiseModeQuantisesItsSceneAndReturns() {
	const int current = CLauncher::DuplicateOfScene(1, 2, 0);
	const CPress::TChanges changes = CPress::QuantiseModeSceneButton(kQuantiseMode, 5, true, true, current);
	CHECK(changes.fCount == 2);
	CHECK(IsChange(changes.fChanges[0], CPress::kDuplicate, 0, CLauncher::QuantiseOfScene(5, current)));
	CHECK(IsChange(changes.fChanges[1], CPress::kSetup, 0, kLaunchMode));
	CHECK(CPress::QuantiseModeSceneButton(kQuantiseMode, 5, false, false, current).fCount == 0);
	// A scene whose live tracks' clips have no Rec'n'Run pattern is refused.
	const CPress::TChanges refused = CPress::QuantiseModeSceneButton(kQuantiseMode, 5, false, true, current);
	CHECK(refused.fCount == 1 && IsChange(refused.fChanges[0], CPress::kDuplicate, 0, CLauncher::RefusedQuantisePatternOf(current)));
	CHECK(CPress::QuantiseModeSceneButton(kLaunchMode, 5, true, true, current).fCount == 0);
	// The ordinary scene button does nothing in quantise mode.
	const bool holdsClip[8] = { true, true, true, true, true, true, true, true };
	CHECK(CPress::SceneButton(kQuantiseMode, 5, holdsClip, kColours, current).fCount == 0);
}

const int kSourcePicking = CLauncher::kSetupSourcePicking;

void TestDuplicateButtonSwitchesBetweenLaunchModeAndDuplicateMode() {
	CHECK(IsChange(CPress::DuplicateButton(kLaunchMode), CPress::kSetup, 0, kSourcePicking));
	// From either step it returns to launch mode, copying nothing.
	CHECK(IsChange(CPress::DuplicateButton(kSourcePicking), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::DuplicateButton(CLauncher::SetupForClipDestinationPicking(3, 6)), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::DuplicateButton(CLauncher::SetupForSceneDestinationPicking(6)), CPress::kSetup, 0, kLaunchMode));
	// In setup mode and clear mode it does nothing.
	CHECK(IsNoChange(CPress::DuplicateButton(kClipPicking)));
	CHECK(IsNoChange(CPress::DuplicateButton(CLauncher::SetupForClipEditing(3, 6))));
	CHECK(IsNoChange(CPress::DuplicateButton(CLauncher::SetupForFillInEditing(3, 6))));
	CHECK(IsNoChange(CPress::DuplicateButton(CLauncher::SetupForLandingEditing(3, 6))));
	CHECK(IsNoChange(CPress::DuplicateButton(kClearMode)));
	// Nor does the clear button in duplicate mode.
	CHECK(IsNoChange(CPress::ClearButton(kSourcePicking)));
	CHECK(IsNoChange(CPress::ClearButton(CLauncher::SetupForClipDestinationPicking(3, 6))));
}

void TestBackButtonLeavesDuplicateMode() {
	const int steps[] = { kSourcePicking, CLauncher::SetupForClipDestinationPicking(3, 6), CLauncher::SetupForSceneDestinationPicking(6) };
	for (int step : steps) {
		CHECK(IsNoChange(CPress::SetupButton(step)));
		CHECK(IsChange(CPress::BackButton(step), CPress::kSetup, 0, kLaunchMode));
		CHECK(IsNoChange(CPress::ForwardButton(step, true)));
		// And the ordinary rules do nothing, not even a relaunch.
		CHECK(IsNoChange(CPress::LaunchButton(step, 3, 6, true, CPress::Edited(false))));
		CHECK(IsNoChange(CPress::RelaunchButton(step, 3, true)));
		const bool holdsClip[8] = { true, true, true, true, true, true, true, true };
		CHECK(CPress::SceneButton(step, 6, holdsClip, kColours, 0).fCount == 0);
	}
}

// Settings that differ from one another and from a new clip's, so that a copy
// can be told from them.
CPress::TSettings SomeSettings(int iSeed) {
	CPress::TSettings settings;
	settings.fPresent = iSeed % 2 == 0;
	settings.fColour = iSeed % CLauncher::kColourCount;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		settings.fPatterns[output] = (iSeed + output) % CLauncher::kPatternCount;
		settings.fUnipolar[output] = (iSeed + output + 1) % (CLauncher::kTopValue + 1);
		settings.fBipolar[output] = (iSeed * 3 + output + 2) % (CLauncher::kTopValue + 1);
		settings.fTransitions[output] = (iSeed + output) % CLauncher::kTransitionCount;
	}
	settings.fOneBarPattern = iSeed % 3 == 0;
	settings.fSetUp = iSeed % 4 < 2;
	return settings;
}

CPress::TButton SomeButton(int iSeed) {
	CPress::TButton button;
	button.fClip = SomeSettings(iSeed);
	button.fClip.fOneBarPattern = false;
	button.fClip.fSetUp = false;
	button.fFillIn = SomeSettings(iSeed + 5);
	button.fLanding = SomeSettings(iSeed + 10);
	button.fIntro = SomeSettings(iSeed + 15);
	button.fOutro = SomeSettings(iSeed + 20);
	return button;
}

// Sets whether there is a clip, fill-in, landing, intro or outro, its colour
// and one-bar pattern from the number a change holds.
void UnpackSwitches(int iPacked, CPress::TSettings& ioSettings) {
	const CLauncher::TSwitches switches = CLauncher::UnpackSwitches(iPacked);
	ioSettings.fPresent = switches.fPresent;
	ioSettings.fColour = switches.fColour;
	ioSettings.fOneBarPattern = switches.fOneBarPattern;
	ioSettings.fSetUp = switches.fSetUp;
}

// Sets a CV output's settings from the number a change holds.
void Unpack(int iPacked, CPress::TSettings& ioSettings, int iOutput) {
	const CLauncher::TOutputSettings settings = CLauncher::UnpackOutputSettings(iPacked);
	ioSettings.fPatterns[iOutput] = settings.fPattern;
	ioSettings.fUnipolar[iOutput] = settings.fUnipolar;
	ioSettings.fBipolar[iOutput] = settings.fBipolar;
	ioSettings.fTransitions[iOutput] = settings.fTransition;
}

// Plays the changes to one launch button back onto a launch button whose
// settings are all -1, and counts them.
void Replay(const CPress::TChange iChanges[], int iCount, int iButtonIndex, CPress::TButton& oButton, int& oCount) {
	CPress::TSettings blank;
	blank.fPresent = false;
	blank.fColour = -1;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		blank.fPatterns[output] = -1;
		blank.fUnipolar[output] = -1;
		blank.fBipolar[output] = -1;
		blank.fTransitions[output] = -1;
	}
	blank.fOneBarPattern = false;
	blank.fSetUp = false;
	oButton.fClip = blank;
	oButton.fFillIn = blank;
	oButton.fLanding = blank;
	oButton.fIntro = blank;
	oButton.fOutro = blank;
	oCount = 0;
	for (int i = 0; i < iCount; ++i) {
		const CPress::TChange& change = iChanges[i];
		if (change.fProperty == CPress::kSetup || change.fIndex != iButtonIndex) {
			continue;
		}
		++oCount;
		const int output = change.fOutput;
		switch (change.fProperty) {
			case CPress::kClipSwitches: UnpackSwitches(change.fValue, oButton.fClip); break;
			case CPress::kClipOutput: Unpack(change.fValue, oButton.fClip, output); break;
			case CPress::kFillInSwitches: UnpackSwitches(change.fValue, oButton.fFillIn); break;
			case CPress::kFillInOutput: Unpack(change.fValue, oButton.fFillIn, output); break;
			case CPress::kLandingSwitches: UnpackSwitches(change.fValue, oButton.fLanding); break;
			case CPress::kLandingOutput: Unpack(change.fValue, oButton.fLanding, output); break;
			case CPress::kIntroSwitches: UnpackSwitches(change.fValue, oButton.fIntro); break;
			case CPress::kIntroOutput: Unpack(change.fValue, oButton.fIntro, output); break;
			case CPress::kOutroSwitches: UnpackSwitches(change.fValue, oButton.fOutro); break;
			case CPress::kOutroOutput: Unpack(change.fValue, oButton.fOutro, output); break;
			default: --oCount; break;
		}
	}
}

bool IsSameSettings(const CPress::TSettings& iA, const CPress::TSettings& iB) {
	if (iA.fPresent != iB.fPresent || iA.fColour != iB.fColour || iA.fOneBarPattern != iB.fOneBarPattern || iA.fSetUp != iB.fSetUp) {
		return false;
	}
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		if (iA.fPatterns[output] != iB.fPatterns[output] || iA.fUnipolar[output] != iB.fUnipolar[output]
			|| iA.fBipolar[output] != iB.fBipolar[output] || iA.fTransitions[output] != iB.fTransitions[output]) {
			return false;
		}
	}
	return true;
}

bool IsSameButton(const CPress::TButton& iA, const CPress::TButton& iB) {
	return IsSameSettings(iA.fClip, iB.fClip) && IsSameSettings(iA.fFillIn, iB.fFillIn) && IsSameSettings(iA.fLanding, iB.fLanding)
		&& IsSameSettings(iA.fIntro, iB.fIntro) && IsSameSettings(iA.fOutro, iB.fOutro);
}

void TestSourcePickingPicksALaunchButtonWithAClip() {
	const CPress::TChanges changes = CPress::DuplicateModeLaunchButton(kSourcePicking, 3, 6, true, SomeButton(1), CLauncher::kCVModePattern, 0);
	CHECK(changes.fCount == 1);
	CHECK(IsChange(changes.fChanges[0], CPress::kSetup, 0, CLauncher::SetupForClipDestinationPicking(3, 6)));
	// An empty launch button cannot be the source.
	CHECK(CPress::DuplicateModeLaunchButton(kSourcePicking, 3, 6, false, SomeButton(1), CLauncher::kCVModePattern, 0).fCount == 0);
}

void TestClipDestinationPickingCopiesEverythingAndReturns() {
	const CPress::TButton source = SomeButton(2);
	const int setup = CLauncher::SetupForClipDestinationPicking(3, 6);
	// The destination may be on another track, empty or not.
	for (int held = 0; held < 2; ++held) {
		const CPress::TChanges changes = CPress::DuplicateModeLaunchButton(setup, 5, 2, held == 1, source, CLauncher::kCVModePattern, 0);
		CHECK(changes.fCount == CPress::kButtonSettingCount + 2);
		CHECK(IsChange(changes.fChanges[changes.fCount - 2], CPress::kDuplicate, 0, CLauncher::DuplicateOfButton(5, 6, 2, 0)));
		CHECK(IsChange(changes.fChanges[changes.fCount - 1], CPress::kSetup, 0, kLaunchMode));
		CPress::TButton copy;
		int count = 0;
		Replay(changes.fChanges, changes.fCount, CLauncher::ButtonIndex(5, 2), copy, count);
		CHECK(count == CPress::kButtonSettingCount);
		CHECK(IsSameButton(copy, source));
	}
	// A source without a fill-in, landing, intro or outro switched on still
	// hands on their
	// settings, and an empty one makes the destination empty.
	CPress::TButton bare = SomeButton(3);
	bare.fFillIn.fPresent = false;
	bare.fLanding.fPresent = false;
	bare.fIntro.fPresent = false;
	bare.fOutro.fPresent = false;
	const CPress::TChanges changes = CPress::DuplicateModeLaunchButton(setup, 0, 1, true, bare, CLauncher::kCVModePattern, 0);
	CPress::TButton copy;
	int count = 0;
	Replay(changes.fChanges, changes.fCount, CLauncher::ButtonIndex(0, 1), copy, count);
	CHECK(IsSameButton(copy, bare));
}

void TestClipDestinationPickingIgnoresTheSource() {
	const int setup = CLauncher::SetupForClipDestinationPicking(3, 6);
	CHECK(CPress::DuplicateModeLaunchButton(setup, 3, 6, true, SomeButton(2), CLauncher::kCVModePattern, 0).fCount == 0);
}

void TestDuplicateModeLaunchButtonDoesNothingElsewhere() {
	const CPress::TButton source = SomeButton(2);
	CHECK(CPress::DuplicateModeLaunchButton(kLaunchMode, 3, 6, true, source, CLauncher::kCVModePattern, 0).fCount == 0);
	CHECK(CPress::DuplicateModeLaunchButton(kClipPicking, 3, 6, true, source, CLauncher::kCVModePattern, 0).fCount == 0);
	CHECK(CPress::DuplicateModeLaunchButton(kClearMode, 3, 6, true, source, CLauncher::kCVModePattern, 0).fCount == 0);
	// With a scene as the source, launch buttons do nothing.
	CHECK(CPress::DuplicateModeLaunchButton(CLauncher::SetupForSceneDestinationPicking(6), 3, 2, true, source, CLauncher::kCVModePattern, 0).fCount == 0);
}

void TestSourcePickingPicksASceneWithAClip() {
	CHECK(IsChange(CPress::DuplicateModeSceneButton(kSourcePicking, 6, true), CPress::kSetup, 0, CLauncher::SetupForSceneDestinationPicking(6)));
	// A scene without clips cannot be the source.
	CHECK(IsNoChange(CPress::DuplicateModeSceneButton(kSourcePicking, 6, false)));
}

void TestSceneDestinationPickingReturnsToLaunchMode() {
	// With clips or without, any scene but the source is a destination.
	CHECK(IsChange(CPress::DuplicateModeSceneButton(CLauncher::SetupForSceneDestinationPicking(6), 2, false), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::DuplicateModeSceneButton(CLauncher::SetupForSceneDestinationPicking(6), 2, true), CPress::kSetup, 0, kLaunchMode));
}

void TestCopyButtonCopiesEverything() {
	// Even seeds hold a clip, odd ones are empty: a copy of an empty launch
	// button empties the destination, as a scene copy needs.
	for (int seed = 0; seed < 2; ++seed) {
		const CPress::TButton source = SomeButton(seed);
		CHECK(source.fClip.fPresent == (seed == 0));
		const CPress::TChanges changes = CPress::CopyButton(source, CLauncher::ButtonIndex(4, 2));
		CHECK(changes.fCount == CPress::kButtonSettingCount);
		CPress::TButton copy;
		int count = 0;
		Replay(changes.fChanges, changes.fCount, CLauncher::ButtonIndex(4, 2), copy, count);
		CHECK(count == CPress::kButtonSettingCount);
		CHECK(IsSameButton(copy, source));
	}
}

void TestClipDestinationPickingStaysOnARecNRunTrack() {
	const CPress::TButton source = SomeButton(2);
	const int setup = CLauncher::SetupForClipDestinationPicking(3, 6);
	// Another track cannot be the destination.
	CHECK(CPress::DuplicateModeLaunchButton(setup, 5, 2, true, source, CLauncher::kCVModeRecNRun, 0).fCount == 0);
	// The same track can, and the duplicate property moves its count on.
	const int current = CLauncher::DuplicateOfButton(1, 1, 2, 0);
	const CPress::TChanges changes = CPress::DuplicateModeLaunchButton(setup, 3, 2, false, source, CLauncher::kCVModeRecNRun, current);
	CHECK(changes.fCount == CPress::kButtonSettingCount + 2);
	CHECK(IsChange(changes.fChanges[changes.fCount - 2], CPress::kDuplicate, 0, CLauncher::DuplicateOfButton(3, 6, 2, current)));
	CHECK(CLauncher::DuplicateOfButton(3, 6, 2, current) != CLauncher::DuplicateOfButton(3, 6, 2, 0));
	CPress::TButton copy;
	int count = 0;
	Replay(changes.fChanges, changes.fCount, CLauncher::ButtonIndex(3, 2), copy, count);
	CHECK(IsSameButton(copy, source));
}

void TestSceneDuplicateWritesTheDuplicateProperty() {
	const int setup = CLauncher::SetupForSceneDestinationPicking(6);
	CHECK(IsChange(CPress::SceneDuplicate(setup, 2, 0), CPress::kDuplicate, 0, CLauncher::DuplicateOfScene(6, 2, 0)));
	CHECK(IsNoChange(CPress::SceneDuplicate(setup, 6, 0)));
	CHECK(IsNoChange(CPress::SceneDuplicate(CLauncher::SetupForClipDestinationPicking(3, 6), 2, 0)));
	CHECK(IsNoChange(CPress::SceneDuplicate(kLaunchMode, 2, 0)));
}

void TestDuplicateModeSceneButtonDoesNothingElsewhere() {
	// The source itself.
	CHECK(IsNoChange(CPress::DuplicateModeSceneButton(CLauncher::SetupForSceneDestinationPicking(6), 6, true)));
	// With a launch button as the source, scene buttons do nothing.
	CHECK(IsNoChange(CPress::DuplicateModeSceneButton(CLauncher::SetupForClipDestinationPicking(3, 6), 2, true)));
	const int steps[] = { kLaunchMode, kClipPicking, kClearMode };
	for (int step : steps) {
		CHECK(IsNoChange(CPress::DuplicateModeSceneButton(step, 2, true)));
	}
}
void TestRecordButton() {
	const int record = CLauncher::kSetupRecordMode;
	CHECK(IsChange(CPress::RecordButton(kLaunchMode, CLauncher::kRecordReady, 0), CPress::kSetup, 0, record));
	// While no track can record, it only writes a refused record, so that
	// the big display shows an alert box; the count moves on.
	CHECK(IsChange(CPress::RecordButton(kLaunchMode, CLauncher::kRecordNoTrack, 0), CPress::kDuplicate, 0, CLauncher::RefusedRecordOf(0)));
	const int refused = CLauncher::RefusedRecordOf(0);
	CHECK(IsChange(CPress::RecordButton(kLaunchMode, CLauncher::kRecordNoTrack, refused), CPress::kDuplicate, 0, CLauncher::RefusedRecordOf(refused)));
	CHECK(CLauncher::RefusedRecordOf(refused) != refused);
	CHECK(IsNoChange(CPress::RecordButton(CLauncher::kSetupClipPicking, CLauncher::kRecordNoTrack, 0)));
	CHECK(IsNoChange(CPress::RecordButton(CLauncher::kSetupClearMode, CLauncher::kRecordInactive, 0)));
	CHECK(IsNoChange(CPress::RecordButton(kLaunchMode, CLauncher::kRecordInactive, 0)));
	CHECK(IsChange(CPress::RecordButton(record, CLauncher::kRecordPicking, 0), CPress::kSetup, 0, kLaunchMode));
	// Armed or recording, a press calls it off or ends it, in any mode.
	CHECK(IsChange(CPress::RecordButton(kLaunchMode, CLauncher::kRecordArmed, 0), CPress::kRecord, 0, 0));
	CHECK(IsChange(CPress::RecordButton(CLauncher::kSetupClipPicking, CLauncher::kRecordRecording, 0), CPress::kRecord, 0, 0));
	// The setup button does nothing in record mode; the back button returns.
	CHECK(IsNoChange(CPress::SetupButton(record)));
	CHECK(IsChange(CPress::BackButton(record), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsNoChange(CPress::ClearButton(record)));
	CHECK(IsNoChange(CPress::DuplicateButton(record)));
	CHECK(IsNoChange(CPress::LaunchButton(record, 2, 5, true, CPress::Edited(false))));
	CHECK(IsNoChange(CPress::RelaunchButton(record, 2, true)));
	const bool holdsClip[CLauncher::kTrackCount] = { true, true, true, true, true, true, true, true };
	const int colours[CLauncher::kTrackCount] = {};
	CHECK(CPress::SceneButton(record, 3, holdsClip, colours, 0).fCount == 0);
}

void TestRecordModeLaunchButton() {
	const int record = CLauncher::kSetupRecordMode;
	const int button = CLauncher::ButtonIndex(2, 5);
	CPress::TEdited held = MixedModes(true);
	held.fColour = 9;
	held.fCVModes[0] = CLauncher::kCVModeRecNRun;
	// A launch button that holds a clip is launched and armed, its settings
	// left as they are.
	const CPress::TChanges picked = CPress::RecordModeLaunchButton(record, 2, 5, held, true, 0);
	CHECK(picked.fCount == 3);
	CHECK(IsChange(picked.fChanges[0], CPress::kSelection, 2, 5));
	CHECK(IsChange(picked.fChanges[1], CPress::kRecord, 0, button + 1));
	CHECK(IsChange(picked.fChanges[2], CPress::kSetup, 0, CLauncher::kSetupLaunchMode));
	// Picking it again flips the record property, so that it is a change.
	const CPress::TChanges again = CPress::RecordModeLaunchButton(record, 2, 5, held, true, button + 1);
	CHECK(IsChange(again.fChanges[1], CPress::kRecord, 0, button + 1 + CLauncher::kButtonCount));
	const CPress::TChanges third = CPress::RecordModeLaunchButton(record, 2, 5, held, true, button + 1 + CLauncher::kButtonCount);
	CHECK(IsChange(third.fChanges[1], CPress::kRecord, 0, button + 1));
	// An empty one is turned on first, keeping its colour, with the pattern
	// of its row, 5, on each output in pattern mode; its other settings and
	// the outputs in other modes are left as they are.
	CPress::TEdited empty = MixedModes(false);
	empty.fColour = 9;
	empty.fCVModes[0] = CLauncher::kCVModeRecNRun;
	empty.fCVModes[1] = CLauncher::kCVModePattern;
	empty.fPatterns[0] = 0;
	empty.fUnipolar[0] = 3;
	empty.fTransitions[0] = CLauncher::kTransitionC;
	int patternOutputs = 0;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		if (empty.fCVModes[output] == CLauncher::kCVModePattern) {
			++patternOutputs;
		}
	}
	CHECK(patternOutputs > 0 && patternOutputs < CLauncher::kOutputCount);
	const CPress::TChanges turnedOn = CPress::RecordModeLaunchButton(record, 2, 5, empty, true, 0);
	CHECK(turnedOn.fCount == 4 + patternOutputs);
	CHECK(turnedOn.fChanges[0].fProperty == CPress::kClipSwitches && turnedOn.fChanges[0].fIndex == button);
	const CLauncher::TSwitches switches = CLauncher::UnpackSwitches(turnedOn.fChanges[0].fValue);
	CHECK(switches.fPresent && switches.fColour == 9);
	int next = 1;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		if (empty.fCVModes[output] != CLauncher::kCVModePattern) {
			continue;
		}
		const CPress::TChange& change = turnedOn.fChanges[next++];
		CHECK(change.fProperty == CPress::kClipOutput && change.fIndex == button && change.fOutput == output);
		const CLauncher::TOutputSettings settings = CLauncher::UnpackOutputSettings(change.fValue);
		CHECK(settings.fPattern == 4);
		CHECK(settings.fUnipolar == empty.fUnipolar[output]);
		CHECK(settings.fBipolar == empty.fBipolar[output]);
		CHECK(settings.fTransition == empty.fTransitions[output]);
	}
	CHECK(IsChange(turnedOn.fChanges[next], CPress::kSelection, 2, 5));
	CHECK(IsChange(turnedOn.fChanges[next + 1], CPress::kRecord, 0, button + 1));
	// Row 1 has pattern 1.
	const CPress::TChanges top = CPress::RecordModeLaunchButton(record, 2, 1, empty, true, 0);
	CHECK(CLauncher::UnpackOutputSettings(top.fChanges[1].fValue).fPattern == 0);
	// On a live track whatever its output A does, but not on a track that is
	// not live, nor outside record mode.
	CHECK(CPress::RecordModeLaunchButton(record, 2, 5, held, false, 0).fCount == 0);
	CHECK(CPress::RecordModeLaunchButton(record, 2, 5, MixedModes(true), true, 0).fCount > 0);
	CHECK(CPress::RecordModeLaunchButton(kLaunchMode, 2, 5, held, true, 0).fCount == 0);
}

} // namespace

bool IsChanges(const CPress::TChanges& iChanges, int iCount) {
	return iChanges.fCount == iCount;
}

void TestSetupButtonLeavesFillInEditing() {
	CHECK(IsChange(CPress::SetupButton(CLauncher::SetupForFillInEditing(3, 3)), CPress::kSetup, 0, kLaunchMode));
}

void TestForwardButtonGoesForwardOneStepWithAClip() {
	CHECK(IsChange(CPress::ForwardButton(CLauncher::SetupForClipEditing(3, 6), true), CPress::kSetup, 0, CLauncher::SetupForFillInEditing(3, 6)));
	CHECK(IsNoChange(CPress::ForwardButton(CLauncher::SetupForClipEditing(3, 6), false)));
	CHECK(IsNoChange(CPress::ForwardButton(kLaunchMode, true)));
	CHECK(IsNoChange(CPress::ForwardButton(kClipPicking, true)));
	// From fill-in editing on to landing editing, intro editing and outro
	// editing, whether or not there is a fill-in, landing or intro, but not
	// beyond.
	CHECK(IsChange(CPress::ForwardButton(CLauncher::SetupForFillInEditing(3, 6), true), CPress::kSetup, 0, CLauncher::SetupForLandingEditing(3, 6)));
	CHECK(IsNoChange(CPress::ForwardButton(CLauncher::SetupForFillInEditing(3, 6), false)));
	CHECK(IsChange(CPress::ForwardButton(CLauncher::SetupForLandingEditing(3, 6), true), CPress::kSetup, 0, CLauncher::SetupForIntroEditing(3, 6)));
	CHECK(IsChange(CPress::ForwardButton(CLauncher::SetupForIntroEditing(3, 6), true), CPress::kSetup, 0, CLauncher::SetupForOutroEditing(3, 6)));
	CHECK(IsNoChange(CPress::ForwardButton(CLauncher::SetupForIntroEditing(3, 6), false)));
	CHECK(IsNoChange(CPress::ForwardButton(CLauncher::SetupForOutroEditing(3, 6), true)));
}

void TestFillInButtonFollowsTheButton() {
	CHECK(IsChange(CPress::FillInButton(true), CPress::kFillIn, 0, 1));
	CHECK(IsChange(CPress::FillInButton(false), CPress::kFillIn, 0, 0));
}

void TestLaunchButtonDoesNothingInFillInEditing() {
	const int editing = CLauncher::SetupForFillInEditing(3, 6);
	CHECK(IsNoChange(CPress::LaunchButton(editing, 7, 1, false, CPress::Edited(true))));
	CHECK(IsNoChange(CPress::LaunchButton(editing, 0, 2, false, CPress::Edited(true))));
}

CPress::TClipValues SomeClipValues() {
	CPress::TClipValues values;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		values.fPatterns[output] = output;
		// With quarter steps, which are copied too.
		values.fUnipolar[output] = (6 - output) * kStep + output % 4;
		values.fBipolar[output] = output * kStep + (output + 1) % 4;
	}
	return values;
}

void TestFillInEditingDoesNothingElsewhere() {
	CHECK(IsChanges(CPress::FillInEditingLaunchButton(kLaunchMode, 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsChanges(CPress::FillInEditingLaunchButton(kClipPicking, 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsChanges(CPress::FillInEditingLaunchButton(CLauncher::SetupForClipEditing(3, 6), 7, 1, CPress::Edited(false), SomeClipValues()), 0));
}

void TestFillInEditingToggleSetsUpANewFillIn() {
	const int editing = CLauncher::SetupForFillInEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);

	// A new fill-in is a copy of its clip's values, with every transition
	// off and one-bar pattern on, in white.
	const CPress::TChanges set = CPress::FillInEditingLaunchButton(editing, 7, 1, MixedModes(false), SomeClipValues());
	CHECK(IsChanges(set, 1 + CLauncher::kOutputCount));
	CHECK(IsSwitchChange(set.fChanges[0], CPress::kFillInSwitches, kOneBarPatternSwitch, picked, 1));
	CHECK(IsSwitchChange(set.fChanges[0], CPress::kFillInSwitches, kPresentSwitch, picked, 1));
	CHECK(IsSwitchChange(set.fChanges[0], CPress::kFillInSwitches, kColourSwitch, picked, CLauncher::kColourWhite));
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		const CPress::TChange* changes = set.fChanges + 1 + output;
		CHECK(IsSettingChange(changes[0], CPress::kFillInOutput, kPatternSetting, picked, output, output));
		CHECK(IsSettingChange(changes[0], CPress::kFillInOutput, kUnipolarSetting, picked, output, SomeClipValues().fUnipolar[output]));
		CHECK(IsSettingChange(changes[0], CPress::kFillInOutput, kBipolarSetting, picked, output, SomeClipValues().fBipolar[output]));
		CHECK(IsSettingChange(changes[0], CPress::kFillInOutput, kTransitionSetting, picked, output, CLauncher::kTransitionOff));
	}

	// A clip's output with no pattern is copied as it is.
	CPress::TClipValues silent = SomeClipValues();
	silent.fPatterns[1] = CLauncher::kNoPattern;
	const CPress::TChanges copied = CPress::FillInEditingLaunchButton(editing, 7, 1, MixedModes(false), silent);
	CHECK(IsSettingChange(copied.fChanges[2], CPress::kFillInOutput, kPatternSetting, picked, 1, CLauncher::kNoPattern));

	const CPress::TChanges clear = CPress::FillInEditingLaunchButton(editing, 7, 1, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(clear, 1));
	CHECK(IsSwitchChange(clear.fChanges[0], CPress::kFillInSwitches, kPresentSwitch, picked, 0));
}

void TestFillInEditingColourAndCVRows() {
	const int editing = CLauncher::SetupForFillInEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	for (int column = 0; column < 7; ++column) {
		const CPress::TChanges first = CPress::FillInEditingLaunchButton(editing, column, 1, MixedModes(true), SomeClipValues());
		CHECK(IsChanges(first, 1) && IsSwitchChange(first.fChanges[0], CPress::kFillInSwitches, kColourSwitch, picked, column));
		const CPress::TChanges second = CPress::FillInEditingLaunchButton(editing, column, 2, MixedModes(true), SomeClipValues());
		CHECK(IsChanges(second, 1) && IsSwitchChange(second.fChanges[0], CPress::kFillInSwitches, kColourSwitch, picked, 7 + column));
		const CPress::TChanges unipolar = CPress::FillInEditingLaunchButton(editing, column, 4, MixedModes(true), SomeClipValues());
		CHECK(IsChanges(unipolar, 1) && IsSettingChange(unipolar.fChanges[0], CPress::kFillInOutput, kUnipolarSetting, picked, 1, CLauncher::PressedValue(0, column)));
		const CPress::TChanges bipolar = CPress::FillInEditingLaunchButton(editing, column, 5, MixedModes(true), SomeClipValues());
		CHECK(IsChanges(bipolar, 1) && IsSettingChange(bipolar.fChanges[0], CPress::kFillInOutput, kBipolarSetting, picked, 2, CLauncher::PressedValue(CLauncher::kBipolarZeroValue, column)));
	}
	// The fill-in's first pattern is the one chosen; clicking it leaves none.
	for (int column = 0; column < 8; ++column) {
		const CPress::TChanges pattern = CPress::FillInEditingLaunchButton(editing, column, 3, MixedModes(true), SomeClipValues());
		CHECK(IsChanges(pattern, 1) && IsSettingChange(pattern.fChanges[0], CPress::kFillInOutput, kPatternSetting, picked, 0, column == 0 ? CLauncher::kNoPattern : column));
	}
	const CPress::TChanges transition = CPress::FillInEditingLaunchButton(editing, 7, 5, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(transition, 1) && IsSettingChange(transition.fChanges[0], CPress::kFillInOutput, kTransitionSetting, picked, 2, CLauncher::kTransitionC));
	// The last track of the second colour row is the one-bar pattern switch.
	const CPress::TChanges oneBar = CPress::FillInEditingLaunchButton(editing, 7, 2, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(oneBar, 1) && IsSwitchChange(oneBar.fChanges[0], CPress::kFillInSwitches, kOneBarPatternSwitch, picked, 1));
}

void TestFillInEditingWithoutFillInHasNoColourOrCVControls() {
	const int editing = CLauncher::SetupForFillInEditing(3, 6);
	for (int row = 1; row <= 8; ++row) {
		CHECK(IsChanges(CPress::FillInEditingLaunchButton(editing, 2, row, MixedModes(false), SomeClipValues()), 0));
	}
}

void TestLandingEditingDoesNothingElsewhere() {
	CHECK(IsChanges(CPress::LandingEditingLaunchButton(kClipPicking, 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsChanges(CPress::LandingEditingLaunchButton(CLauncher::SetupForFillInEditing(3, 6), 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsChanges(CPress::FillInEditingLaunchButton(CLauncher::SetupForLandingEditing(3, 6), 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsNoChange(CPress::LaunchButton(CLauncher::SetupForLandingEditing(3, 6), 7, 1, false, CPress::Edited(true))));
}

void TestLandingEditingToggleSetsUpANewLanding() {
	const int editing = CLauncher::SetupForLandingEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);

	// A new landing is a copy of its clip's values, with every transition
	// off and one-bar pattern on, in white, like a new fill-in.
	const CPress::TChanges set = CPress::LandingEditingLaunchButton(editing, 7, 1, MixedModes(false), SomeClipValues());
	CHECK(IsChanges(set, 1 + CLauncher::kOutputCount));
	CHECK(IsSwitchChange(set.fChanges[0], CPress::kLandingSwitches, kOneBarPatternSwitch, picked, 1));
	CHECK(IsSwitchChange(set.fChanges[0], CPress::kLandingSwitches, kPresentSwitch, picked, 1));
	CHECK(IsSwitchChange(set.fChanges[0], CPress::kLandingSwitches, kColourSwitch, picked, CLauncher::kColourWhite));
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		const CPress::TChange* changes = set.fChanges + 1 + output;
		CHECK(IsSettingChange(changes[0], CPress::kLandingOutput, kPatternSetting, picked, output, output));
		CHECK(IsSettingChange(changes[0], CPress::kLandingOutput, kUnipolarSetting, picked, output, SomeClipValues().fUnipolar[output]));
		CHECK(IsSettingChange(changes[0], CPress::kLandingOutput, kBipolarSetting, picked, output, SomeClipValues().fBipolar[output]));
		CHECK(IsSettingChange(changes[0], CPress::kLandingOutput, kTransitionSetting, picked, output, CLauncher::kTransitionOff));
	}

	const CPress::TChanges clear = CPress::LandingEditingLaunchButton(editing, 7, 1, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(clear, 1));
	CHECK(IsSwitchChange(clear.fChanges[0], CPress::kLandingSwitches, kPresentSwitch, picked, 0));
}

void TestLandingEditingColourAndCVRows() {
	const int editing = CLauncher::SetupForLandingEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	const CPress::TChanges colour = CPress::LandingEditingLaunchButton(editing, 2, 2, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(colour, 1) && IsSwitchChange(colour.fChanges[0], CPress::kLandingSwitches, kColourSwitch, picked, 9));
	const CPress::TChanges pattern = CPress::LandingEditingLaunchButton(editing, 5, 3, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(pattern, 1) && IsSettingChange(pattern.fChanges[0], CPress::kLandingOutput, kPatternSetting, picked, 0, 5));
	const CPress::TChanges unipolar = CPress::LandingEditingLaunchButton(editing, 4, 4, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(unipolar, 1) && IsSettingChange(unipolar.fChanges[0], CPress::kLandingOutput, kUnipolarSetting, picked, 1, 4 * kStep));
	const CPress::TChanges bipolar = CPress::LandingEditingLaunchButton(editing, 0, 5, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(bipolar, 1) && IsSettingChange(bipolar.fChanges[0], CPress::kLandingOutput, kBipolarSetting, picked, 2, 0));
	const CPress::TChanges transition = CPress::LandingEditingLaunchButton(editing, 7, 6, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(transition, 1) && IsSettingChange(transition.fChanges[0], CPress::kLandingOutput, kTransitionSetting, picked, 3, CLauncher::kTransitionOff));
	// Without a landing there is nothing but the toggle.
	CHECK(IsChanges(CPress::LandingEditingLaunchButton(editing, 2, 2, MixedModes(false), SomeClipValues()), 0));
}

void TestOneBarPatternSwitchGoesOnAndOff() {
	const int editing = CLauncher::SetupForLandingEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	CPress::TEdited landing = MixedModes(true);
	const CPress::TChanges on = CPress::LandingEditingLaunchButton(editing, 7, 2, landing, SomeClipValues());
	CHECK(IsChanges(on, 1) && IsSwitchChange(on.fChanges[0], CPress::kLandingSwitches, kOneBarPatternSwitch, picked, 1));
	landing.fOneBarPattern = true;
	const CPress::TChanges off = CPress::LandingEditingLaunchButton(editing, 7, 2, landing, SomeClipValues());
	CHECK(IsChanges(off, 1) && IsSwitchChange(off.fChanges[0], CPress::kLandingSwitches, kOneBarPatternSwitch, picked, 0));
	// Not there without a landing.
	CHECK(IsChanges(CPress::LandingEditingLaunchButton(editing, 7, 2, MixedModes(false), SomeClipValues()), 0));
	// In fill-in editing it is the fill-in's.
	const int fillInEditing = CLauncher::SetupForFillInEditing(3, 6);
	const CPress::TChanges fillIn = CPress::FillInEditingLaunchButton(fillInEditing, 7, 2, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(fillIn, 1) && IsSwitchChange(fillIn.fChanges[0], CPress::kFillInSwitches, kOneBarPatternSwitch, picked, 1));
	CHECK(IsChanges(CPress::FillInEditingLaunchButton(fillInEditing, 7, 2, MixedModes(false), SomeClipValues()), 0));
}

void TestSceneButtonDoesNothingInFillInEditing() {
	const bool holdsClip[CLauncher::kTrackCount] = { true, true, true, true, true, true, true, true };
	CHECK(CPress::SceneButton(CLauncher::SetupForFillInEditing(0, 1), 3, holdsClip, kColours, 0).fCount == 0);
	CHECK(CPress::SceneButton(CLauncher::SetupForLandingEditing(0, 1), 3, holdsClip, kColours, 0).fCount == 0);
}

void TestFunctionButtonInStopFunctionSelectsStop() {
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionStop, 4, true, true, false), CPress::kSelection, 4, CLauncher::kSelectionStop));
	CHECK(IsNoChange(CPress::FunctionButton(CLauncher::kFunctionStop, 4, true, false, false)));
}

void TestFunctionButtonIsHeldDownAsMuteOrSoloButton() {
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionMute, 2, true, true, false), CPress::kMute, 2, 1));
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionMute, 2, true, false, false), CPress::kMute, 2, 0));
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionSolo, 7, true, true, false), CPress::kSolo, 7, 1));
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionSolo, 7, true, false, false), CPress::kSolo, 7, 0));
}

void TestFunctionButtonOfATrackWithoutClipsDoesNothing() {
	CHECK(IsNoChange(CPress::FunctionButton(CLauncher::kFunctionStop, 4, false, true, false)));
	CHECK(IsNoChange(CPress::FunctionButton(CLauncher::kFunctionMute, 4, false, true, false)));
	CHECK(IsNoChange(CPress::FunctionButton(CLauncher::kFunctionSolo, 4, false, true, false)));
	// A button that is held down can still be let go of.
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionMute, 4, false, false, false), CPress::kMute, 4, 0));
	CHECK(IsNoChange(CPress::FunctionButton(CLauncher::kFunctionMute, 8, true, true, false)));
}

void TestFunctionSelectButtonChoosesItsFunction() {
	CHECK(IsChange(CPress::FunctionSelectButton(CLauncher::kFunctionStop, CLauncher::kFunctionMute), CPress::kFunction, 0, CLauncher::kFunctionMute));
	CHECK(IsChange(CPress::FunctionSelectButton(CLauncher::kFunctionStop, CLauncher::kFunctionSolo), CPress::kFunction, 0, CLauncher::kFunctionSolo));
	CHECK(IsChange(CPress::FunctionSelectButton(CLauncher::kFunctionMute, CLauncher::kFunctionStop), CPress::kFunction, 0, CLauncher::kFunctionStop));
	CHECK(IsChange(CPress::FunctionSelectButton(CLauncher::kFunctionLive, CLauncher::kFunctionStop), CPress::kFunction, 0, CLauncher::kFunctionStop));
	CHECK(IsNoChange(CPress::FunctionSelectButton(CLauncher::kFunctionStop, CLauncher::kFunctionLive)));
	CHECK(IsNoChange(CPress::FunctionSelectButton(CLauncher::kFunctionStop, -1)));
}

void TestFunctionSelectButtonOfTheChosenFunctionChoosesLive() {
	CHECK(IsChange(CPress::FunctionSelectButton(CLauncher::kFunctionStop, CLauncher::kFunctionStop), CPress::kFunction, 0, CLauncher::kFunctionLive));
	CHECK(IsChange(CPress::FunctionSelectButton(CLauncher::kFunctionMute, CLauncher::kFunctionMute), CPress::kFunction, 0, CLauncher::kFunctionLive));
	CHECK(IsChange(CPress::FunctionSelectButton(CLauncher::kFunctionSolo, CLauncher::kFunctionSolo), CPress::kFunction, 0, CLauncher::kFunctionLive));
}

void TestLiveButtonSwitchesItsTrackLive() {
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionLive, 3, true, true, false), CPress::kLive, 3, 1));
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionLive, 3, true, true, true), CPress::kLive, 3, 0));
	// Also on a track without clips.
	CHECK(IsChange(CPress::FunctionButton(CLauncher::kFunctionLive, 3, false, true, false), CPress::kLive, 3, 1));
	// Letting go does nothing.
	CHECK(IsNoChange(CPress::FunctionButton(CLauncher::kFunctionLive, 3, true, false, true)));
	CHECK(IsNoChange(CPress::FunctionButton(CLauncher::kFunctionLive, 8, true, true, false)));
}

void TestIntroAndOutroEditing() {
	const int picked = CLauncher::ButtonIndex(3, 6);
	const int intro = CLauncher::SetupForIntroEditing(3, 6);
	const int outro = CLauncher::SetupForOutroEditing(3, 6);
	// Nothing changes outside its own step.
	CHECK(IsChanges(CPress::IntroEditingLaunchButton(outro, 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsChanges(CPress::OutroEditingLaunchButton(intro, 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsChanges(CPress::LandingEditingLaunchButton(intro, 7, 1, CPress::Edited(false), SomeClipValues()), 0));
	CHECK(IsNoChange(CPress::LaunchButton(intro, 7, 1, false, CPress::Edited(true))));
	CHECK(IsNoChange(CPress::LaunchButton(outro, 7, 1, false, CPress::Edited(true))));

	// A new intro or outro is a copy of its clip's values, with every
	// transition off and one-bar pattern off, in white.
	const CPress::TChanges setIntro = CPress::IntroEditingLaunchButton(intro, 7, 1, MixedModes(false), SomeClipValues());
	CHECK(IsChanges(setIntro, 1 + CLauncher::kOutputCount));
	CHECK(IsSwitchChange(setIntro.fChanges[0], CPress::kIntroSwitches, kPresentSwitch, picked, 1));
	CHECK(IsSwitchChange(setIntro.fChanges[0], CPress::kIntroSwitches, kColourSwitch, picked, CLauncher::kColourWhite));
	CHECK(IsSettingChange(setIntro.fChanges[1], CPress::kIntroOutput, kPatternSetting, picked, 0, 0));
	CHECK(IsSettingChange(setIntro.fChanges[1], CPress::kIntroOutput, kTransitionSetting, picked, 0, CLauncher::kTransitionOff));
	CHECK(IsSwitchChange(setIntro.fChanges[0], CPress::kIntroSwitches, kOneBarPatternSwitch, picked, 1));
	const CPress::TChanges setOutro = CPress::OutroEditingLaunchButton(outro, 7, 1, MixedModes(false), SomeClipValues());
	CHECK(IsChanges(setOutro, 1 + CLauncher::kOutputCount));
	CHECK(IsSwitchChange(setOutro.fChanges[0], CPress::kOutroSwitches, kPresentSwitch, picked, 1));
	CHECK(IsSwitchChange(setOutro.fChanges[0], CPress::kOutroSwitches, kOneBarPatternSwitch, picked, 1));
	const CPress::TChanges clearOutro = CPress::OutroEditingLaunchButton(outro, 7, 1, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(clearOutro, 1) && IsSwitchChange(clearOutro.fChanges[0], CPress::kOutroSwitches, kPresentSwitch, picked, 0));

	// Colours, CV rows and the one-bar pattern switch.
	const CPress::TChanges colour = CPress::IntroEditingLaunchButton(intro, 2, 2, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(colour, 1) && IsSwitchChange(colour.fChanges[0], CPress::kIntroSwitches, kColourSwitch, picked, 9));
	const CPress::TChanges unipolar = CPress::OutroEditingLaunchButton(outro, 4, 4, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(unipolar, 1) && IsSettingChange(unipolar.fChanges[0], CPress::kOutroOutput, kUnipolarSetting, picked, 1, 4 * kStep));
	const CPress::TChanges transition = CPress::IntroEditingLaunchButton(intro, 7, 6, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(transition, 1) && IsSettingChange(transition.fChanges[0], CPress::kIntroOutput, kTransitionSetting, picked, 3, CLauncher::kTransitionOff));
	const CPress::TChanges oneBar = CPress::OutroEditingLaunchButton(outro, 7, 2, MixedModes(true), SomeClipValues());
	CHECK(IsChanges(oneBar, 1) && IsSwitchChange(oneBar.fChanges[0], CPress::kOutroSwitches, kOneBarPatternSwitch, picked, 1));
	CHECK(IsChanges(CPress::IntroEditingLaunchButton(intro, 2, 2, MixedModes(false), SomeClipValues()), 0));
}

// A press changes one setting of a CV output and hands on the other three,
// since all four are one property.
void TestEditingKeepsTheOtherSettingsOfTheOutput() {
	const int editing = CLauncher::SetupForClipEditing(3, 6);
	const int picked = CLauncher::ButtonIndex(3, 6);
	CPress::TEdited edited = MixedModes(true);
	edited.fPatterns[1] = 5;
	edited.fUnipolar[1] = 2 * kStep;
	edited.fBipolar[1] = 6 * kStep;
	edited.fTransitions[1] = CLauncher::kTransitionB;
	// Output B is unipolar: column 4 sets the unipolar value 3.
	const CPress::TChange unipolar = CPress::LaunchButton(editing, 3, 4, false, edited);
	CHECK(IsSettingChange(unipolar, CPress::kClipOutput, kUnipolarSetting, picked, 1, 3 * kStep));
	CHECK(SettingOf(unipolar.fValue, kPatternSetting) == 5);
	CHECK(SettingOf(unipolar.fValue, kBipolarSetting) == 6 * kStep);
	CHECK(SettingOf(unipolar.fValue, kTransitionSetting) == CLauncher::kTransitionB);
	// The transition button moves the transition on and keeps the values.
	const CPress::TChange transition = CPress::LaunchButton(editing, 7, 4, false, edited);
	CHECK(IsSettingChange(transition, CPress::kClipOutput, kTransitionSetting, picked, 1, CLauncher::kTransitionC));
	CHECK(SettingOf(transition.fValue, kUnipolarSetting) == 2 * kStep);
	CHECK(SettingOf(transition.fValue, kPatternSetting) == 5);
}

// A press changes one switch and hands on the others, since they are one
// property: SET/CLEAR keeps the colour, a colour keeps one-bar pattern, and
// clearing keeps the colour of the clip.
void TestSwitchesKeepEachOther() {
	const int picked = CLauncher::ButtonIndex(3, 6);
	CPress::TEdited clip = CPress::Edited(true);
	clip.fColour = 9;
	const CPress::TChange cleared = CPress::LaunchButton(CLauncher::SetupForClipEditing(3, 6), 7, 1, false, clip);
	CHECK(IsSwitchChange(cleared, CPress::kClipSwitches, kPresentSwitch, picked, 0));
	CHECK(SwitchOf(cleared.fValue, kColourSwitch) == 9);

	CPress::TEdited landing = CPress::Edited(true);
	landing.fColour = 9;
	landing.fOneBarPattern = true;
	const int editing = CLauncher::SetupForLandingEditing(3, 6);
	const CPress::TChanges colour = CPress::LandingEditingLaunchButton(editing, 2, 1, landing, SomeClipValues());
	CHECK(IsChanges(colour, 1) && IsSwitchChange(colour.fChanges[0], CPress::kLandingSwitches, kColourSwitch, picked, 2));
	CHECK(SwitchOf(colour.fChanges[0].fValue, kOneBarPatternSwitch) == 1 && SwitchOf(colour.fChanges[0].fValue, kPresentSwitch) == 1);
	const CPress::TChanges oneBar = CPress::LandingEditingLaunchButton(editing, 7, 2, landing, SomeClipValues());
	CHECK(IsChanges(oneBar, 1) && IsSwitchChange(oneBar.fChanges[0], CPress::kLandingSwitches, kOneBarPatternSwitch, picked, 0));
	CHECK(SwitchOf(oneBar.fChanges[0].fValue, kColourSwitch) == 9);
	const CPress::TChanges off = CPress::LandingEditingLaunchButton(editing, 7, 1, landing, SomeClipValues());
	CHECK(IsChanges(off, 1) && IsSwitchChange(off.fChanges[0], CPress::kLandingSwitches, kPresentSwitch, picked, 0));
	CHECK(SwitchOf(off.fChanges[0].fValue, kColourSwitch) == 9 && SwitchOf(off.fChanges[0].fValue, kOneBarPatternSwitch) == 1);

	const CPress::TChanges clearOne = CPress::ClearModeLaunchButton(CLauncher::kSetupClearMode, 3, 6, true, 11, CLauncher::kCVModePattern, 0, 0);
	CHECK(SwitchOf(clearOne.fChanges[0].fValue, kColourSwitch) == 11 && SwitchOf(clearOne.fChanges[0].fValue, kPresentSwitch) == 0);
	const bool holdsClip[CLauncher::kTrackCount] = { false, true, false, false, false, false, false, false };
	const CPress::TChanges clearScene = CPress::SceneButton(CLauncher::kSetupClearMode, 4, holdsClip, kColours, 0);
	CHECK(IsSwitchChange(clearScene.fChanges[0], CPress::kClipSwitches, kColourSwitch, CLauncher::ButtonIndex(1, 4), kColours[1]));
}

// A fill-in, landing, intro or outro switched off and on again keeps its
// settings, like a clip; only the first time does it start as a copy of its
// clip.
void TestSwitchingAnOverlayOnAgainKeepsItsSettings() {
	const int picked = CLauncher::ButtonIndex(3, 6);
	const int editing = CLauncher::SetupForFillInEditing(3, 6);
	CPress::TEdited fillIn = CPress::Edited(true);
	fillIn.fColour = 9;
	fillIn.fOneBarPattern = true;
	fillIn.fSetUp = true;
	// Off: everything stays, and it has been set up.
	const CPress::TChanges off = CPress::FillInEditingLaunchButton(editing, 7, 1, fillIn, SomeClipValues());
	CHECK(IsChanges(off, 1) && IsSwitchChange(off.fChanges[0], CPress::kFillInSwitches, kPresentSwitch, picked, 0));
	const CLauncher::TSwitches offSwitches = CLauncher::UnpackSwitches(off.fChanges[0].fValue);
	CHECK(offSwitches.fColour == 9 && offSwitches.fOneBarPattern && offSwitches.fSetUp);
	// On again: only the switch, nothing copied.
	fillIn.fPresent = false;
	const CPress::TChanges on = CPress::FillInEditingLaunchButton(editing, 7, 1, fillIn, SomeClipValues());
	CHECK(IsChanges(on, 1) && IsSwitchChange(on.fChanges[0], CPress::kFillInSwitches, kPresentSwitch, picked, 1));
	const CLauncher::TSwitches onSwitches = CLauncher::UnpackSwitches(on.fChanges[0].fValue);
	CHECK(onSwitches.fColour == 9 && onSwitches.fOneBarPattern && onSwitches.fSetUp);
	// The first time it is a copy, in white, with one-bar pattern on, and set
	// up from then on.
	fillIn.fSetUp = false;
	fillIn.fOneBarPattern = false;
	const CPress::TChanges first = CPress::FillInEditingLaunchButton(editing, 7, 1, fillIn, SomeClipValues());
	CHECK(IsChanges(first, 1 + CLauncher::kOutputCount));
	const CLauncher::TSwitches firstSwitches = CLauncher::UnpackSwitches(first.fChanges[0].fValue);
	CHECK(firstSwitches.fPresent && firstSwitches.fColour == CLauncher::kColourWhite && firstSwitches.fOneBarPattern && firstSwitches.fSetUp);
	// Editing keeps the flag, and so does a duplicate.
	fillIn.fPresent = true;
	fillIn.fSetUp = true;
	const CPress::TChanges colour = CPress::FillInEditingLaunchButton(editing, 2, 1, fillIn, SomeClipValues());
	CHECK(CLauncher::UnpackSwitches(colour.fChanges[0].fValue).fSetUp);
}

// With the shift key or a Shift button held, the clear button and the
// duplicate button enter their modes with patterns (docs/adr/0023).
void TestClearAndDuplicateWithPatterns() {
	const int clearWith = CLauncher::kSetupClearModeWithPatterns;
	const int sourceWith = CLauncher::kSetupSourcePickingWithPatterns;
	CHECK(IsChange(CPress::ClearButton(kLaunchMode, true), CPress::kSetup, 0, clearWith));
	CHECK(IsChange(CPress::ClearButton(clearWith, true), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::ClearButton(clearWith), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::DuplicateButton(kLaunchMode, true), CPress::kSetup, 0, sourceWith));
	CHECK(IsChange(CPress::DuplicateButton(sourceWith), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsChange(CPress::BackButton(clearWith), CPress::kSetup, 0, kLaunchMode));
	CHECK(IsNoChange(CPress::SetupButton(sourceWith)));
	const CPress::TChanges undo = CPress::ClearButtonDoubleClick(clearWith, 0);
	CHECK(undo.fCount == 2 && IsChange(undo.fChanges[1], CPress::kDuplicate, 0, CLauncher::UndoOf(0)));

	// Clearing a clip with a Rec'n'Run pattern: the clear with patterns.
	const CPress::TChanges cleared = CPress::ClearModeLaunchButton(clearWith, 3, 6, true, 4, CLauncher::kCVModePattern, 2, 0);
	CHECK(cleared.fCount == 3);
	CHECK(IsChange(cleared.fChanges[1], CPress::kDuplicate, 0, CLauncher::ClearOfButton(3, 6, 0, true)));
	CHECK(IsChange(cleared.fChanges[2], CPress::kSetup, 0, kLaunchMode));
	CHECK(CPress::ClearModeLaunchButton(clearWith, 3, 6, true, 4, CLauncher::kCVModeRecNRun, CLauncher::kNoPattern, 0).fCount == 3);
	// Without one: refused, with an alert, and clear mode stays.
	const int refusedClear = CLauncher::RefusedClearPatternOf(0);
	const CPress::TChanges unipolar = CPress::ClearModeLaunchButton(clearWith, 3, 6, true, 4, CLauncher::kCVModeUnipolar, 2, 0);
	CHECK(unipolar.fCount == 1 && IsChange(unipolar.fChanges[0], CPress::kDuplicate, 0, refusedClear));
	const CPress::TChanges noPattern = CPress::ClearModeLaunchButton(clearWith, 3, 6, true, 4, CLauncher::kCVModePattern, CLauncher::kNoPattern, 0);
	CHECK(noPattern.fCount == 1 && IsChange(noPattern.fChanges[0], CPress::kDuplicate, 0, refusedClear));
	// Without patterns, the same clip is cleared.
	CHECK(CPress::ClearModeLaunchButton(kClearMode, 3, 6, true, 4, CLauncher::kCVModeUnipolar, 2, 0).fCount == 3);
	// A scene: every clip, with the clear with patterns.
	const bool holdsClip[CLauncher::kTrackCount] = { true, false, false, false, false, false, false, false };
	const CPress::TChanges scene = CPress::SceneButton(clearWith, 4, holdsClip, kColours, 0);
	CHECK(scene.fCount == 3 && IsChange(scene.fChanges[1], CPress::kDuplicate, 0, CLauncher::ClearOfScene(4, 0, true)));

	// Source picking with patterns refuses a clip without a Rec'n'Run
	// pattern, and picks one with.
	CPress::TButton source = SomeButton(3);
	source.fClip.fPresent = true;
	source.fClip.fPatterns[0] = 2;
	const CPress::TChanges picked = CPress::DuplicateModeLaunchButton(sourceWith, 3, 6, true, source, CLauncher::kCVModePattern, 0);
	CHECK(picked.fCount == 1 && IsChange(picked.fChanges[0], CPress::kSetup, 0, CLauncher::SetupForClipDestinationPicking(3, 6, true)));
	const CPress::TChanges refusedPick = CPress::DuplicateModeLaunchButton(sourceWith, 3, 6, true, source, CLauncher::kCVModeBipolar, 0);
	CHECK(refusedPick.fCount == 1 && IsChange(refusedPick.fChanges[0], CPress::kDuplicate, 0, CLauncher::RefusedDuplicatePatternOf(0)));
	// Destination picking with patterns keeps a pattern track's duplicates
	// to its track, and gives the copy the pattern of its own row.
	const int destination = CLauncher::SetupForClipDestinationPicking(3, 6, true);
	CHECK(CPress::DuplicateModeLaunchButton(destination, 4, 2, false, source, CLauncher::kCVModePattern, 0).fCount == 0);
	const CPress::TChanges copied = CPress::DuplicateModeLaunchButton(destination, 3, 2, false, source, CLauncher::kCVModePattern, 0);
	CHECK(copied.fCount == CPress::kButtonSettingCount + 2);
	CHECK(IsChange(copied.fChanges[copied.fCount - 2], CPress::kDuplicate, 0, CLauncher::DuplicateOfButton(3, 6, 2, 0, true)));
	bool sawPattern = false;
	for (int i = 0; i < copied.fCount; ++i) {
		if (copied.fChanges[i].fProperty == CPress::kClipOutput && copied.fChanges[i].fOutput == 0) {
			CHECK(CLauncher::UnpackOutputSettings(copied.fChanges[i].fValue).fPattern == 1);
			sawPattern = true;
		}
		if (copied.fChanges[i].fProperty == CPress::kFillInOutput && copied.fChanges[i].fOutput == 0) {
			CHECK(CLauncher::UnpackOutputSettings(copied.fChanges[i].fValue).fPattern == source.fFillIn.fPatterns[0]);
		}
	}
	CHECK(sawPattern);
	// A Rec'n'Run track's copy keeps the source's settings, as without.
	const CPress::TChanges recNRun = CPress::DuplicateModeLaunchButton(destination, 3, 2, false, source, CLauncher::kCVModeRecNRun, 0);
	for (int i = 0; i < recNRun.fCount; ++i) {
		if (recNRun.fChanges[i].fProperty == CPress::kClipOutput && recNRun.fChanges[i].fOutput == 0) {
			CHECK(CLauncher::UnpackOutputSettings(recNRun.fChanges[i].fValue).fPattern == 2);
		}
	}
	CHECK(CPress::CopiesRowPattern(true, CLauncher::kCVModePattern, source));
	CHECK(!CPress::CopiesRowPattern(false, CLauncher::kCVModePattern, source));
	CHECK(!CPress::CopiesRowPattern(true, CLauncher::kCVModeRecNRun, source));
	// Scenes with patterns.
	CHECK(IsChange(CPress::DuplicateModeSceneButton(sourceWith, 3, true), CPress::kSetup, 0, CLauncher::SetupForSceneDestinationPicking(3, true)));
	CHECK(IsChange(CPress::SceneDuplicate(CLauncher::SetupForSceneDestinationPicking(3, true), 5, 0), CPress::kDuplicate, 0, CLauncher::DuplicateOfScene(3, 5, 0, true)));
}

int main() {
	TestClearAndDuplicateWithPatterns();
	TestLaunchModeSelectsTheClip();
	TestRecordButton();
	TestRecordModeLaunchButton();
	TestLaunchModeEmptyLaunchButtonSelectsStop();
	TestStopButtonSelectsStopInEveryMode();
	TestSetupButtonSwitchesBetweenLaunchModeAndClipPicking();
	TestClipPickingOpensThePressedLaunchButton();
	TestClipEditingToggleSwitchesThePickedClip();
	TestBackButtonGoesBackOneStep();
	TestHoldingTheBackButtonReturnsToClipPicking();
	TestAHoldLastsAtLeastTheHoldTime();
	TestClipEditingColourRows();
	TestClipEditingPatternMode();
	TestClipEditingRecNRunModeChangesNothing();
	TestClipEditingUnipolarAndBipolarValues();
	TestAPressOfTheLitButtonRaisesTheValue();
	TestClipEditingTransitionButtonGoesRound();
	TestClipEditingUnusedLaunchButtonsDoNothing();
	TestClipEditingWithoutClipHasNoColourOrCVControls();
	TestLaunchHoldsTheRelaunchPressInLaunchModeOnly();
	TestAShowPressShowsAClipInLaunchModeOnly();
	TestSceneButtonSelectsItsRowOnEveryTrack();
	TestSceneButtonStopsTracksWithAnEmptyLaunchButton();
	TestSceneButtonOfAnEmptySceneStopsEveryTrack();
	TestSceneButtonDoesNothingInClipEditing();
	TestSceneButtonInClipPickingChoosesItsLengthAndLeavesSetupMode();
	TestClearButtonSwitchesBetweenLaunchModeAndClearMode();
	TestDoubleClickOnTheClearButtonUndoes();
	TestDoubleClickOnTheQuantiseButtonBakes();
	TestBackButtonLeavesClearMode();
	TestClearModeEmptiesThePressedLaunchButtonAndReturns();
	TestClearModeLeavesAnEmptyLaunchButtonEmpty();
	TestClearModeLaunchButtonDoesNothingElsewhere();
	TestSceneButtonInClearModeEmptiesItsSceneAndReturns();
	TestQuantiseButtonSwitchesBetweenLaunchModeAndQuantiseMode();
	TestQuantiseButtonSwitchesBetweenClipPickingAndQuantiseSetup();
	TestQuantiseSetupLaunchButtonsChangeTheQuantisation();
	TestQuantiseModeQuantisesThePressedLaunchButtonAndReturns();
	TestSceneButtonInQuantiseModeQuantisesItsSceneAndReturns();
	TestDuplicateButtonSwitchesBetweenLaunchModeAndDuplicateMode();
	TestBackButtonLeavesDuplicateMode();
	TestSourcePickingPicksALaunchButtonWithAClip();
	TestClipDestinationPickingCopiesEverythingAndReturns();
	TestClipDestinationPickingIgnoresTheSource();
	TestDuplicateModeLaunchButtonDoesNothingElsewhere();
	TestSourcePickingPicksASceneWithAClip();
	TestSceneDestinationPickingReturnsToLaunchMode();
	TestCopyButtonCopiesEverything();
	TestDuplicateModeSceneButtonDoesNothingElsewhere();
	TestClipDestinationPickingStaysOnARecNRunTrack();
	TestSceneDuplicateWritesTheDuplicateProperty();

	TestSetupButtonLeavesFillInEditing();
	TestForwardButtonGoesForwardOneStepWithAClip();
	TestFillInButtonFollowsTheButton();
	TestLaunchButtonDoesNothingInFillInEditing();
	TestFillInEditingDoesNothingElsewhere();
	TestFillInEditingToggleSetsUpANewFillIn();
	TestFillInEditingColourAndCVRows();
	TestFillInEditingWithoutFillInHasNoColourOrCVControls();
	TestSceneButtonDoesNothingInFillInEditing();
	TestLandingEditingDoesNothingElsewhere();
	TestLandingEditingToggleSetsUpANewLanding();
	TestLandingEditingColourAndCVRows();
	TestOneBarPatternSwitchGoesOnAndOff();

	TestFunctionButtonInStopFunctionSelectsStop();
	TestFunctionButtonIsHeldDownAsMuteOrSoloButton();
	TestFunctionButtonOfATrackWithoutClipsDoesNothing();
	TestFunctionSelectButtonChoosesItsFunction();
	TestFunctionSelectButtonOfTheChosenFunctionChoosesLive();
	TestLiveButtonSwitchesItsTrackLive();
	TestIntroAndOutroEditing();
	TestEditingKeepsTheOtherSettingsOfTheOutput();
	TestSwitchesKeepEachOther();
	TestSwitchingAnOverlayOnAgainKeepsItsSettings();

	return ReportChecks("Press");
}
