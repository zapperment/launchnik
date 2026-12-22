#pragma once

#include "Launcher.h"

// What pressing a button changes, free of any dependency on the Jukebox SDK.
// The front panel's click handler follows these rules; a codec for a control
// surface has to follow the same ones (see docs/adr/0002).
//
// Tracks are numbered from 0 and rows from 1, as in Launcher.h.

class CPress {
	public: enum EProperty {
		kNothing,
		// fIndex is the track, fValue the selection.
		kSelection,
		// fValue is the setup state.
		kSetup,
		// fValue is the length of the switch interval.
		kLength,
		// fIndex is the number of the launch button, see CLauncher::ButtonIndex.
		// For its switches fValue is whether it is there, its colour and
		// one-bar pattern as one number, see CLauncher::PackSwitches; for the
		// settings of a CV output, fOutput is the output and fValue all four of
		// them as one number, see CLauncher::PackOutputSettings.
		kClipSwitches,
		kClipOutput,
		kFillInSwitches,
		kFillInOutput,
		kLandingSwitches,
		kLandingOutput,
		kIntroSwitches,
		kIntroOutput,
		kOutroSwitches,
		kOutroOutput,
		// fValue is 1 while the fill-in button is held down, 0 once it is let go.
		kFillIn,
		// fValue is the function.
		kFunction,
		// fIndex is the track, fValue 1 while its mute or solo button is held
		// down, 0 once it is let go.
		kMute,
		kSolo,
		// fIndex is the track, fValue 1 if it is to be live, 0 if not.
		kLive,
		// fIndex is the track, fValue 1 while a launch on it is held down, 0
		// once it is let go.
		kRelaunch,
		// fValue is the number of the launch button, from 1, while a show press
		// is held down, 0 once it is let go.
		kShow,
		// fValue is 1 to switch record mode on, 0 to switch it off.
		kRecordMode,
		// fIndex is the track, fValue its record property: the record clip that
		// a pick arms (see CLauncher::SetRecordPick).
		kRecord,
		// fValue is the duplicate property, which every duplicate writes (see
		// CLauncher::SetDuplicate).
		kDuplicate,
		// fValue is the default quantisation and the quantise setting as one
		// number (see CLauncher::PackQuantisation).
		kQuantisation
	};

	// One property and its new value. A press of a launch button outside
	// fill-in editing, landing editing, intro editing, outro editing, clear
	// mode and duplicate mode, a
	// function button, a function select button, the setup button, the clear
	// button, the duplicate button, the back button, the forward button or the
	// fill-in button never changes more than one.
	public: struct TChange {
		EProperty fProperty;
		int fIndex;
		int fOutput;
		int fValue;
	};

	// How many properties a launch button holds: of its clip, its fill-in,
	// its landing, its intro and its outro, the switches and the settings of
	// every CV output.
	public: static const int kButtonSettingCount = 5 * (1 + CLauncher::kOutputCount);

	// What a press of a scene button changes: the selection and the relaunch
	// press of every track, the length and the setup state, what every track
	// holds in its scene and the setup state, or nothing at all (see
	// docs/adr/0004).
	// What a press of a launch button in fill-in editing, landing editing,
	// intro editing or outro editing changes: up to every setting of the
	// fill-in, the landing, the intro or the outro; in
	// destination picking, every setting of the destination and the setup
	// state.
	public: static const int kMaxChangeCount = kButtonSettingCount + 2;
	static_assert(kMaxChangeCount >= 2 * CLauncher::kTrackCount, "a scene press changes two properties of every track");
	static_assert(kMaxChangeCount >= 1 + CLauncher::kOutputCount, "a press in fill-in editing sets up a whole fill-in");
	public: struct TChanges {
		int fCount;
		TChange fChanges[kMaxChangeCount];
	};

	// What a press in clip editing, fill-in editing, landing editing, intro
	// editing or outro editing needs to know of the settings being edited:
	// whether there are any (the picked launch button holds a clip, or in
	// fill-in editing a fill-in, and so on), the CV modes of the picked launch
	// button's track, and the settings of every CV output, which a press
	// changes one of, keeping the others, and of which it moves the
	// transition on to the next; of a fill-in, a landing, an intro or an
	// outro also whether one-bar pattern is on, which a press switches.
	public: struct TEdited {
		bool fPresent;
		// Kept by a press that changes another switch.
		int fColour;
		int fCVModes[CLauncher::kOutputCount];
		int fPatterns[CLauncher::kOutputCount];
		int fUnipolar[CLauncher::kOutputCount];
		int fBipolar[CLauncher::kOutputCount];
		int fTransitions[CLauncher::kOutputCount];
		bool fOneBarPattern;
		// Whether a fill-in, landing, intro or outro has been set up before:
		// switched on again, it keeps its settings.
		bool fSetUp;
	};
	// Settings in white with a new device's CV modes, pattern 1, unipolar and
	// bipolar 0, every transition off, one-bar pattern off and never set up.
	public: static TEdited Edited(bool iPresent);

	// A clip's values, which a fill-in, landing, intro or outro that has never
	// been set up starts as a copy of.
	public: struct TClipValues {
		int fPatterns[CLauncher::kOutputCount];
		int fUnipolar[CLauncher::kOutputCount];
		int fBipolar[CLauncher::kOutputCount];
	};

	// Everything a launch button holds, which a duplicate copies: the
	// settings of its clip, its fill-in, its landing, its intro and its
	// outro, whether or not they are there. Only the clip's one-bar pattern
	// and whether it has been set up mean nothing.
	public: struct TSettings {
		bool fPresent;
		int fColour;
		int fPatterns[CLauncher::kOutputCount];
		int fUnipolar[CLauncher::kOutputCount];
		int fBipolar[CLauncher::kOutputCount];
		int fTransitions[CLauncher::kOutputCount];
		bool fOneBarPattern;
		bool fSetUp;
	};
	public: struct TButton {
		TSettings fClip;
		TSettings fFillIn;
		TSettings fLanding;
		TSettings fIntro;
		TSettings fOutro;
	};

	// iPressedHoldsClip says whether the pressed launch button holds a clip.
	// iPicked describes the clip being edited and only matters in clip
	// editing. In fill-in editing, landing editing, intro editing, outro
	// editing and clear mode a press changes nothing here; see
	// FillInEditingLaunchButton(), LandingEditingLaunchButton(),
	// IntroEditingLaunchButton(), OutroEditingLaunchButton() and
	// ClearModeLaunchButton().
	public: static TChange LaunchButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, const TEdited& iPicked);
	// A press of a launch button in fill-in editing. iFillIn describes the
	// fill-in being edited, iClip the values of its clip. SET/CLEAR switches
	// the fill-in off and on, keeping its settings; one that has never been
	// set up starts as a copy of its clip's values, with every transition off
	// and one-bar pattern on, in white. Outside fill-in editing a press
	// changes nothing here.
	public: static TChanges FillInEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iFillIn, const TClipValues& iClip);
	// The same in landing editing, for the landing, in intro editing, for the
	// intro, and in outro editing, for the outro.
	public: static TChanges LandingEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iLanding, const TClipValues& iClip);
	public: static TChanges IntroEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iIntro, const TClipValues& iClip);
	public: static TChanges OutroEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iOutro, const TClipValues& iClip);
	// A press of a launch button in clear mode empties it, if it holds a
	// clip, as SET/CLEAR does in clip editing, keeping its colour,
	// iPressedColour, writes the duplicate property, which holds
	// iCurrentDuplicate, with the clear, so that a track in Rec'n'Run mode,
	// or with patterns in pattern mode, sends the clear message, and returns
	// to launch mode. With patterns, a clip without a Rec'n'Run pattern (see
	// CLauncher::RecNRunPattern(); its track's output A is in iCVMode and it
	// holds iPattern for it) is not cleared: the press writes the duplicate
	// property with a refused clear instead, so that the big display shows
	// an alert box, and stays in clear mode. Outside clear mode a press
	// changes nothing here.
	public: static TChanges ClearModeLaunchButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, int iPressedColour, int iCVMode, int iPattern, int iCurrentDuplicate);
	// A press of a launch button in launch mode that records, iRecords (see
	// CLauncher::Records()): record mode is on and its track is live. It
	// launches the clip, as LaunchButton() and RelaunchButton() do together,
	// turns an empty launch button on first, with a new clip in its colour, as
	// SET/CLEAR does, and picks it as the track's record clip, writing its
	// record property, which holds iCurrentPick. iPressed is the clip of the
	// launch button pressed. A new clip plays the pattern of its row on each
	// CV output in pattern mode, so that what is recorded into it goes to a
	// pattern of its own; its other settings are kept. The relaunch press is
	// let go of as usual. Outside launch mode, and if it does not record, a
	// press changes nothing here.
	public: static TChanges RecordLaunchButton(int iSetup, bool iRecords, int iTrack, int iRow, const TEdited& iPressed, int iCurrentPick);
	// A press of a launch button in duplicate mode. In source picking it picks
	// the launch button as the source, if it holds a clip; iSource and
	// iSourceCVMode are then the pressed launch button and its track's
	// output A. With patterns, a clip without a Rec'n'Run pattern is not
	// picked: the press writes the duplicate property with a refused
	// duplicate instead, so that the big display shows an alert box. In
	// destination picking for a launch button it makes the pressed one
	// exactly like the source, iSource, writes the duplicate property, which
	// holds iCurrentDuplicate, and returns to launch mode; a press of the
	// source itself does nothing, nor does a press on another track while
	// output A of the source's track, iSourceCVMode, is in Rec'n'Run mode, or
	// with patterns in pattern mode. With patterns in pattern mode, the copy
	// plays the pattern of its own row on output A (see CopiesRowPattern()).
	// With a scene as the source, and outside duplicate mode, a press changes
	// nothing here.
	public: static TChanges DuplicateModeLaunchButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, const TButton& iSource, int iSourceCVMode, int iCurrentDuplicate);
	// A press of a scene button in duplicate mode. In source picking it picks
	// the scene as the source, if it holds a clip. In destination picking for
	// a scene it returns to launch mode, and the caller makes every launch
	// button of the pressed scene exactly like the one of the same track in
	// the source scene, empty ones included, with CopyButton(), before that
	// change; a press of the source itself does nothing. With a launch button
	// as the source, and outside duplicate mode, a press changes nothing here.
	// A whole scene's changes are too many to return at once.
	public: static TChange DuplicateModeSceneButton(int iSetup, int iScene, bool iSceneHoldsClip);
	// The duplicate property that the same press writes, while it holds
	// iCurrentDuplicate, if it copies a scene; otherwise no change.
	public: static TChange SceneDuplicate(int iSetup, int iScene, int iCurrentDuplicate);
	// What makes a launch button, iDestination, exactly like iSource; with
	// iRowPattern, its clip plays the pattern of its own row on output A.
	public: static TChanges CopyButton(const TButton& iSource, int iDestination, bool iRowPattern = false);
	// Whether a duplicate, with patterns if iWithPatterns, gives the copy of
	// iSource, whose track's output A is in iSourceCVMode, the pattern of its
	// own row on output A, the one Rec'n'Run copies the source's pattern
	// onto: with patterns in pattern mode, if the source holds a clip with a
	// pattern.
	public: static bool CopiesRowPattern(bool iWithPatterns, int iSourceCVMode, const TButton& iSource);
	// A press of a launch button in quantise mode, if it can be quantised
	// (see CLauncher::CanQuantise(): its track is live, iTrackIsLive, it
	// holds a clip, and the clip has a Rec'n'Run pattern), writes the
	// duplicate property, which holds iCurrentDuplicate, with the quantise,
	// so that its track sends the quantise message, and returns to launch
	// mode. A clip of a live track without a Rec'n'Run pattern writes the
	// duplicate property with a refused quantise instead, so that the big
	// display shows an alert box. Any other launch button does nothing, and
	// outside quantise mode a press changes nothing here.
	public: static TChanges QuantiseModeLaunchButton(int iSetup, int iTrack, int iRow, bool iTrackIsLive, bool iPressedHoldsClip, int iCVMode, int iPattern, int iCurrentDuplicate);
	// The same for a scene button, if a launch button of its scene can be
	// quantised, iSceneCanQuantise: every such launch button of the scene is
	// quantised at once. If none can, but one of a live track holds a clip,
	// iSceneHoldsLiveClip, the press writes a refused quantise.
	public: static TChanges QuantiseModeSceneButton(int iSetup, int iScene, bool iSceneCanQuantise, bool iSceneHoldsLiveClip, int iCurrentDuplicate);
	// A press of a launch button in quantise setup changes the default
	// quantisation or the quantise setting, which hold iCurrentQuantisation,
	// as CLauncher::PressQuantiseSetup() says; a press that changes nothing,
	// and outside quantise setup any press, changes nothing here.
	public: static TChange QuantiseSetupLaunchButton(int iSetup, int iTrack, int iRow, int iCurrentQuantisation);

	// Holding down a launch button and letting it go, or a scene button for
	// each track: in launch mode a press holds the track's relaunch press down
	// as well as choosing the selection (see LaunchButton()); whether it
	// relaunches is up to the realtime code. Elsewhere a press changes nothing
	// here. Letting go is always passed on.
	public: static TChange RelaunchButton(int iSetup, int iTrack, bool iPressed);

	// A show press: a click on a launch button with the shift key held, or a
	// press of a pad with a control surface's Shift button held. In launch
	// mode, on a launch button that holds a clip, it makes that clip the
	// shown clip of the big display for the realtime code, and launches
	// nothing; anywhere else it changes nothing here. It is held down like a
	// relaunch press, so that a second show press of the same launch button
	// is a change again; letting go is always passed on.
	public: static TChange ShowButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, bool iPressed);

	public: static TChange StopButton(int iTrack);

	// Holding down a function button and letting it go. In stop function a
	// press chooses stop and letting go does nothing; in mute and solo function
	// the button is held down, as the mute or solo button of its track, for as
	// long as it is, and whether a press mutes or solos is up to the realtime
	// code. iTrackHasClips says whether the track holds any clip: without one,
	// a press does nothing. Letting go is always passed on, so that a button
	// that is held down can be let go of. In live function a press switches
	// the track between live and not live, iTrackIsLive saying which it is,
	// also without clips, and letting go does nothing.
	public: static TChange FunctionButton(int iFunction, int iTrack, bool iTrackHasClips, bool iPressed, bool iTrackIsLive);

	// A press of the function select button iButton (stop, mute or solo)
	// while iCurrentFunction is chosen: chooses its function, or live if
	// that function is chosen already.
	public: static TChange FunctionSelectButton(int iCurrentFunction, int iButton);

	// From launch mode to clip picking, and from any step of setup mode back
	// to launch mode. In clear mode, duplicate mode and quantise
	// mode it is dark and does nothing.
	public: static TChange SetupButton(int iSetup);
	// From launch mode to clear mode, with patterns if iWithPatterns (the
	// shift key or a control surface's Shift button held), and back.
	// Elsewhere it does nothing.
	public: static TChange ClearButton(int iSetup, bool iWithPatterns = false);
	// The second press of a double-click on the clear button: in clear mode,
	// entered by the first, back to launch mode and the duplicate property
	// that tells the realtime code to send the undo message, while it holds
	// iCurrentDuplicate (see docs/adr/0020); elsewhere what ClearButton()
	// does.
	public: static TChanges ClearButtonDoubleClick(int iSetup, int iCurrentDuplicate);
	// From launch mode to duplicate mode, with patterns if iWithPatterns, and
	// from either step of it back. Elsewhere it does nothing.
	public: static TChange DuplicateButton(int iSetup, bool iWithPatterns = false);
	// From launch mode to quantise mode and back, and from clip picking to
	// quantise setup and back, but only while a track is live,
	// iHasLiveTrack (quantise mode and quantise setup are always left). In
	// launch mode without such a track it writes the
	// duplicate property, which holds iCurrentDuplicate, with a refused
	// quantise, so that the big display shows an alert box (see
	// docs/adr/0021). Elsewhere it does nothing.
	public: static TChange QuantiseButton(int iSetup, bool iHasLiveTrack, int iCurrentDuplicate);
	// The second press of a double-click on the quantise button: in quantise
	// mode, entered by the first, back to launch mode and the duplicate
	// property that tells the realtime code to send the bake message, while
	// it holds iCurrentDuplicate (see docs/adr/0022); elsewhere what
	// QuantiseButton() does.
	public: static TChanges QuantiseButtonDoubleClick(int iSetup, bool iHasLiveTrack, int iCurrentDuplicate);
	// A press of the record button switches record mode, iRecordMode, on or
	// off, whatever the setup state, but does nothing while the length is
	// shorter than a bar, which CLauncher's record state, iRecordState, says.
	// Switching it on while no track is live, iHasLiveTrack, also writes the
	// duplicate property, which holds iCurrentDuplicate, with a refused
	// record, so that the big display shows an alert box.
	public: static TChanges RecordButton(bool iRecordMode, int iRecordState, bool iHasLiveTrack, int iCurrentDuplicate);

	// Goes back one step of setup mode: from outro editing to intro editing,
	// from intro editing to landing editing, from landing editing to fill-in
	// editing and from fill-in editing to clip editing of the same launch
	// button, from clip editing and quantise setup to clip picking, from clip
	// picking, from clear mode, from duplicate mode and from
	// quantise mode to launch mode. In launch mode it does nothing.
	public: static TChange BackButton(int iSetup);
	// Holding the back button, that is letting it go after keeping it down
	// for kHoldMilliseconds or more: from fill-in editing, landing editing,
	// intro editing and outro editing it goes straight back to clip picking,
	// so that the user can pick another launch button. Anywhere else it does
	// what BackButton does.
	public: static TChange HeldBackButton(int iSetup);
	public: static const int kHoldMilliseconds = 200;
	// The back button and the forward button act when they are let go, so
	// that a hold can be told from a click. The time of a press is kept in
	// milliseconds, wrapped round at kPressTimeSteps to fit a number property
	// (see motherboard_def.lua); a hold is measured across the wrap.
	public: static const int kPressTimeSteps = 4194304;
	public: static int PressTime(long long iSystemClockMicroseconds);
	public: static bool IsHold(int iPressTime, int iReleaseTime);
	// Goes forward one step of setup mode: from clip editing to fill-in
	// editing, from fill-in editing to landing editing, from landing editing
	// to intro editing and from intro editing to outro editing of the same
	// launch button, but only if it holds a clip. Anywhere else it does
	// nothing.
	public: static TChange ForwardButton(int iSetup, bool iPickedHoldsClip);
	// Holding down the fill-in button and letting it go; whether a press
	// triggers a fill-in is up to the realtime code.
	public: static TChange FillInButton(bool iPressed);

	// In launch mode, a scene button means what the eight launch buttons of
	// its scene mean, track by track: the selections, then the relaunch
	// presses. In clip picking it chooses the length it
	// stands for and returns to launch mode. In clear mode it empties every
	// launch button of its scene that holds a clip, writes the duplicate
	// property, which holds iCurrentDuplicate, with the clear, if it holds
	// any, and returns to launch mode.
	// In clip editing it does nothing, and in duplicate mode nothing here; see
	// DuplicateModeSceneButton().
	// iHoldsClip says of each track whether its launch button in the scene
	// holds a clip, and iColours its clip's colour, which clearing keeps.
	public: static TChanges SceneButton(int iSetup, int iScene, const bool iHoldsClip[], const int iColours[], int iCurrentDuplicate);
};
