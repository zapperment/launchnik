#include "Press.h"

#include "Launcher.h"

namespace {

CPress::TChange MakeChange(CPress::EProperty iProperty, int iIndex, int iValue, int iOutput = 0) {
	CPress::TChange change;
	change.fProperty = iProperty;
	change.fIndex = iIndex;
	change.fOutput = iOutput;
	change.fValue = iValue;
	return change;
}

const CPress::TChange kNoChange = { CPress::kNothing, 0, 0, 0 };

// The properties of one kind of settings: a clip's, a fill-in's, a
// landing's, an intro's or an outro's.
struct TSettingsProperties {
	CPress::EProperty fSwitches;
	CPress::EProperty fOutput;
	// False for a clip, which has no one-bar pattern switch.
	bool fHasOneBarPattern;
};

const TSettingsProperties kClipProperties = { CPress::kClipSwitches, CPress::kClipOutput, false };
const TSettingsProperties kFillInProperties = { CPress::kFillInSwitches, CPress::kFillInOutput, true };
const TSettingsProperties kLandingProperties = { CPress::kLandingSwitches, CPress::kLandingOutput, true };
const TSettingsProperties kIntroProperties = { CPress::kIntroSwitches, CPress::kIntroOutput, true };
const TSettingsProperties kOutroProperties = { CPress::kOutroSwitches, CPress::kOutroOutput, true };

// Whether there is a clip, fill-in, landing, intro or outro, its colour, its
// one-bar pattern and whether it has been set up before as one number.
int Switches(bool iPresent, int iColour, bool iOneBarPattern, bool iSetUp) {
	CLauncher::TSwitches switches;
	switches.fPresent = iPresent;
	switches.fColour = iColour;
	switches.fOneBarPattern = iOneBarPattern;
	switches.fSetUp = iSetUp;
	return CLauncher::PackSwitches(switches);
}

// The settings of a CV output as one number.
int Pack(int iPattern, int iUnipolar, int iBipolar, int iTransition) {
	CLauncher::TOutputSettings settings;
	settings.fPattern = iPattern;
	settings.fUnipolar = iUnipolar;
	settings.fBipolar = iBipolar;
	settings.fTransition = iTransition;
	return CLauncher::PackOutputSettings(settings);
}

// What a press changes among the colours and the CV outputs of the settings
// being edited, the clip's, the fill-in's, the landing's, the intro's or the
// outro's, which must be there.
CPress::TChange EditSetting(const TSettingsProperties& iProperties, int iPicked, int iTrack, int iRow, const CPress::TEdited& iEdited) {
	const bool isColourRow = iRow == CLauncher::kEditingFirstColourRow || iRow == CLauncher::kEditingFirstColourRow + 1;
	if (isColourRow && iTrack < CLauncher::kEditingColoursPerRow) {
		const int colour = (iRow - CLauncher::kEditingFirstColourRow) * CLauncher::kEditingColoursPerRow + iTrack;
		return MakeChange(iProperties.fSwitches, iPicked, Switches(iEdited.fPresent, colour, iEdited.fOneBarPattern, iEdited.fSetUp));
	}
	if (iProperties.fHasOneBarPattern && iTrack == CLauncher::kEditingOneBarPatternTrack && iRow == CLauncher::kEditingOneBarPatternRow) {
		return MakeChange(iProperties.fSwitches, iPicked, Switches(iEdited.fPresent, iEdited.fColour, !iEdited.fOneBarPattern, iEdited.fSetUp));
	}
	const int output = iRow - CLauncher::kEditingFirstOutputRow;
	if (output < 0 || output >= CLauncher::kOutputCount || iTrack < 0 || iTrack >= CLauncher::kTrackCount) {
		return kNoChange;
	}
	// A press changes one of the output's settings and keeps the others.
	int pattern = iEdited.fPatterns[output];
	int unipolar = iEdited.fUnipolar[output];
	int bipolar = iEdited.fBipolar[output];
	int transition = iEdited.fTransitions[output];
	const int cvMode = iEdited.fCVModes[output];
	// In Rec'n'Run mode the pattern is the row's and cannot be changed.
	if (cvMode == CLauncher::kCVModeRecNRun) {
		return kNoChange;
	}
	// Clicking the pattern chosen leaves the output with no pattern.
	if (cvMode == CLauncher::kCVModePattern) {
		pattern = pattern == iTrack ? CLauncher::kNoPattern : iTrack;
	}
	// The transition button goes round from off through A to D.
	else if (iTrack == CLauncher::kEditingTransitionTrack) {
		transition = (transition + 1) % CLauncher::kTransitionCount;
	}
	// The button of another step sets that step; the button of the value's
	// own step raises it by a quarter step.
	else if (cvMode == CLauncher::kCVModeUnipolar) {
		unipolar = CLauncher::PressedValue(unipolar, iTrack);
	}
	else {
		bipolar = CLauncher::PressedValue(bipolar, iTrack);
	}
	return MakeChange(iProperties.fOutput, iPicked, Pack(pattern, unipolar, bipolar, transition), output);
}

// A press of a launch button in fill-in editing, landing editing, intro
// editing or outro editing, where the grid stands for the fill-in, the
// landing, the intro or the outro as it stands for the clip in clip editing.
CPress::TChanges EditOverlay(const TSettingsProperties& iProperties, int iSetup, int iTrack, int iRow, const CPress::TEdited& iEdited, const CPress::TClipValues& iClip) {
	CPress::TChanges changes;
	changes.fCount = 0;
	const int picked = CLauncher::PickedButton(iSetup);
	if (iTrack == CLauncher::kEditingToggleTrack && iRow == CLauncher::kEditingToggleRow) {
		// Switched off and on again, it keeps its settings, like a clip.
		if (iEdited.fPresent || iEdited.fSetUp) {
			changes.fChanges[changes.fCount++] = MakeChange(iProperties.fSwitches, picked, Switches(!iEdited.fPresent, iEdited.fColour, iEdited.fOneBarPattern, true));
			return changes;
		}
		// The first time, a fill-in, landing, intro or outro starts as a copy
		// of its clip's values, with every transition off and one-bar pattern
		// on, in white: a one-bar pattern is what it is mostly wanted for.
		changes.fChanges[changes.fCount++] = MakeChange(iProperties.fSwitches, picked, Switches(true, CLauncher::kColourWhite, true, true));
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			const int settings = Pack(iClip.fPatterns[output], iClip.fUnipolar[output], iClip.fBipolar[output], CLauncher::kTransitionOff);
			changes.fChanges[changes.fCount++] = MakeChange(iProperties.fOutput, picked, settings, output);
		}
		return changes;
	}
	// The colour and CV controls are not there without a fill-in, landing,
	// intro or outro.
	if (!iEdited.fPresent) {
		return changes;
	}
	const CPress::TChange change = EditSetting(iProperties, picked, iTrack, iRow, iEdited);
	if (change.fProperty != CPress::kNothing) {
		changes.fChanges[changes.fCount++] = change;
	}
	return changes;
}

// Appends what makes one kind of settings of a launch button exactly like
// those of another.
void AppendCopy(CPress::TChanges& ioChanges, const TSettingsProperties& iProperties, const CPress::TSettings& iSource, int iDestination) {
	const bool oneBarPattern = iProperties.fHasOneBarPattern && iSource.fOneBarPattern;
	const bool setUp = iProperties.fHasOneBarPattern && iSource.fSetUp;
	ioChanges.fChanges[ioChanges.fCount++] = MakeChange(iProperties.fSwitches, iDestination, Switches(iSource.fPresent, iSource.fColour, oneBarPattern, setUp));
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		const int settings = Pack(iSource.fPatterns[output], iSource.fUnipolar[output], iSource.fBipolar[output], iSource.fTransitions[output]);
		ioChanges.fChanges[ioChanges.fCount++] = MakeChange(iProperties.fOutput, iDestination, settings, output);
	}
}

} // namespace

CPress::TEdited CPress::Edited(bool iPresent) {
	TEdited edited;
	edited.fPresent = iPresent;
	edited.fColour = CLauncher::kColourWhite;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		edited.fCVModes[output] = CLauncher::DefaultCVMode(output);
		edited.fPatterns[output] = 0;
		edited.fUnipolar[output] = 0;
		edited.fBipolar[output] = CLauncher::kBipolarZeroValue;
		edited.fTransitions[output] = CLauncher::kTransitionOff;
	}
	edited.fOneBarPattern = false;
	edited.fSetUp = false;
	return edited;
}

CPress::TChange CPress::LaunchButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, const TEdited& iPicked) {
	if (iSetup == CLauncher::kSetupLaunchMode) {
		// An empty launch button stands in for the stop button.
		return MakeChange(kSelection, iTrack, iPressedHoldsClip ? iRow : CLauncher::kSelectionStop);
	}
	if (iSetup == CLauncher::kSetupClipPicking) {
		return MakeChange(kSetup, 0, CLauncher::SetupForClipEditing(iTrack, iRow));
	}
	if (!CLauncher::IsClipEditing(iSetup)) {
		return kNoChange;
	}

	const int picked = CLauncher::PickedButton(iSetup);
	if (iTrack == CLauncher::kEditingToggleTrack && iRow == CLauncher::kEditingToggleRow) {
		return MakeChange(kClipSwitches, picked, Switches(!iPicked.fPresent, iPicked.fColour, false, false));
	}
	// The colour and CV controls are not there without a clip.
	if (!iPicked.fPresent) {
		return kNoChange;
	}
	return EditSetting(kClipProperties, picked, iTrack, iRow, iPicked);
}

CPress::TChanges CPress::FillInEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iFillIn, const TClipValues& iClip) {
	if (!CLauncher::IsFillInEditing(iSetup)) {
		TChanges changes;
		changes.fCount = 0;
		return changes;
	}
	return EditOverlay(kFillInProperties, iSetup, iTrack, iRow, iFillIn, iClip);
}

CPress::TChanges CPress::LandingEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iLanding, const TClipValues& iClip) {
	if (!CLauncher::IsLandingEditing(iSetup)) {
		TChanges changes;
		changes.fCount = 0;
		return changes;
	}
	return EditOverlay(kLandingProperties, iSetup, iTrack, iRow, iLanding, iClip);
}

CPress::TChanges CPress::IntroEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iIntro, const TClipValues& iClip) {
	if (!CLauncher::IsIntroEditing(iSetup)) {
		TChanges changes;
		changes.fCount = 0;
		return changes;
	}
	return EditOverlay(kIntroProperties, iSetup, iTrack, iRow, iIntro, iClip);
}

CPress::TChanges CPress::OutroEditingLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iOutro, const TClipValues& iClip) {
	if (!CLauncher::IsOutroEditing(iSetup)) {
		TChanges changes;
		changes.fCount = 0;
		return changes;
	}
	return EditOverlay(kOutroProperties, iSetup, iTrack, iRow, iOutro, iClip);
}

CPress::TChanges CPress::ClearModeLaunchButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, int iPressedColour, int iCVMode, int iPattern, int iCurrentDuplicate) {
	TChanges changes;
	changes.fCount = 0;
	if (!CLauncher::IsClearMode(iSetup)) {
		return changes;
	}
	const bool withPatterns = CLauncher::WithPatterns(iSetup);
	if (iPressedHoldsClip && withPatterns && CLauncher::RecNRunPattern(iCVMode, iRow, iPattern) == 0) {
		changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::RefusedClearPatternOf(iCurrentDuplicate));
		return changes;
	}
	if (iPressedHoldsClip) {
		changes.fChanges[changes.fCount++] = MakeChange(kClipSwitches, CLauncher::ButtonIndex(iTrack, iRow), Switches(false, iPressedColour, false, false));
		changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::ClearOfButton(iTrack, iRow, iCurrentDuplicate, withPatterns));
	}
	changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	return changes;
}

CPress::TChanges CPress::RecordModeLaunchButton(int iSetup, int iTrack, int iRow, const TEdited& iPressed, bool iTrackIsLive, int iCurrentPick) {
	TChanges changes;
	changes.fCount = 0;
	if (iSetup != CLauncher::kSetupRecordMode || !iTrackIsLive) {
		return changes;
	}
	const int button = CLauncher::ButtonIndex(iTrack, iRow);
	if (!iPressed.fPresent) {
		changes.fChanges[changes.fCount++] = MakeChange(kClipSwitches, button, Switches(true, iPressed.fColour, false, false));
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			if (iPressed.fCVModes[output] == CLauncher::kCVModePattern) {
				const int settings = Pack(iRow - 1, iPressed.fUnipolar[output], iPressed.fBipolar[output], iPressed.fTransitions[output]);
				changes.fChanges[changes.fCount++] = MakeChange(kClipOutput, button, settings, output);
			}
		}
	}
	changes.fChanges[changes.fCount++] = MakeChange(kSelection, iTrack, iRow);
	changes.fChanges[changes.fCount++] = MakeChange(kRecord, 0, CLauncher::RecordPick(button, iCurrentPick));
	changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	return changes;
}

CPress::TChanges CPress::DuplicateModeLaunchButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, const TButton& iSource, int iSourceCVMode, int iCurrentDuplicate) {
	TChanges changes;
	changes.fCount = 0;
	const bool withPatterns = CLauncher::WithPatterns(iSetup);
	if (CLauncher::IsSourcePicking(iSetup)) {
		if (iPressedHoldsClip && withPatterns && CLauncher::RecNRunPattern(iSourceCVMode, iRow, iSource.fClip.fPatterns[0]) == 0) {
			changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::RefusedDuplicatePatternOf(iCurrentDuplicate));
		}
		else if (iPressedHoldsClip) {
			changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::SetupForClipDestinationPicking(iTrack, iRow, withPatterns));
		}
		return changes;
	}
	const int source = CLauncher::SourceButton(iSetup);
	const int pressed = CLauncher::ButtonIndex(iTrack, iRow);
	if (source < 0 || pressed == source || !CLauncher::CanDuplicateOnto(source, iSourceCVMode, iTrack, withPatterns)) {
		return changes;
	}
	changes = CopyButton(iSource, pressed, CopiesRowPattern(withPatterns, iSourceCVMode, iSource));
	const int sourceRow = source % CLauncher::kRowCount + 1;
	changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::DuplicateOfButton(iTrack, sourceRow, iRow, iCurrentDuplicate, withPatterns));
	changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	return changes;
}

CPress::TChange CPress::DuplicateModeSceneButton(int iSetup, int iScene, bool iSceneHoldsClip) {
	if (CLauncher::IsSourcePicking(iSetup)) {
		return iSceneHoldsClip ? MakeChange(kSetup, 0, CLauncher::SetupForSceneDestinationPicking(iScene, CLauncher::WithPatterns(iSetup))) : kNoChange;
	}
	const int source = CLauncher::SourceScene(iSetup);
	if (source == 0 || iScene == source) {
		return kNoChange;
	}
	return MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
}

CPress::TChange CPress::SceneDuplicate(int iSetup, int iScene, int iCurrentDuplicate) {
	const int source = CLauncher::SourceScene(iSetup);
	if (source == 0 || iScene == source) {
		return kNoChange;
	}
	return MakeChange(kDuplicate, 0, CLauncher::DuplicateOfScene(source, iScene, iCurrentDuplicate, CLauncher::WithPatterns(iSetup)));
}

bool CPress::CopiesRowPattern(bool iWithPatterns, int iSourceCVMode, const TButton& iSource) {
	return iWithPatterns && iSourceCVMode == CLauncher::kCVModePattern && iSource.fClip.fPresent && iSource.fClip.fPatterns[0] >= 0;
}

CPress::TChanges CPress::QuantiseModeLaunchButton(int iSetup, int iTrack, int iRow, bool iTrackIsLive, bool iPressedHoldsClip, int iCVMode, int iPattern, int iCurrentDuplicate) {
	TChanges changes;
	changes.fCount = 0;
	if (iSetup != CLauncher::kSetupQuantiseMode || !iTrackIsLive || !iPressedHoldsClip) {
		return changes;
	}
	if (!CLauncher::CanQuantise(iTrackIsLive, iPressedHoldsClip, iCVMode, iRow, iPattern)) {
		changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::RefusedQuantisePatternOf(iCurrentDuplicate));
		return changes;
	}
	changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::QuantiseOfButton(iTrack, iRow, iCurrentDuplicate));
	changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	return changes;
}

CPress::TChanges CPress::QuantiseModeSceneButton(int iSetup, int iScene, bool iSceneCanQuantise, bool iSceneHoldsLiveClip, int iCurrentDuplicate) {
	TChanges changes;
	changes.fCount = 0;
	if (iSetup != CLauncher::kSetupQuantiseMode) {
		return changes;
	}
	if (!iSceneCanQuantise) {
		if (iSceneHoldsLiveClip) {
			changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::RefusedQuantisePatternOf(iCurrentDuplicate));
		}
		return changes;
	}
	changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::QuantiseOfScene(iScene, iCurrentDuplicate));
	changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	return changes;
}

CPress::TChange CPress::QuantiseSetupLaunchButton(int iSetup, int iTrack, int iRow, int iCurrentQuantisation) {
	if (iSetup != CLauncher::kSetupQuantiseSetup) {
		return kNoChange;
	}
	const CLauncher::TQuantisation current = CLauncher::UnpackQuantisation(iCurrentQuantisation);
	const int pressed = CLauncher::PackQuantisation(CLauncher::PressQuantiseSetup(current, iTrack, iRow));
	return pressed == CLauncher::PackQuantisation(current) ? kNoChange : MakeChange(kQuantisation, 0, pressed);
}

CPress::TChanges CPress::CopyButton(const TButton& iSource, int iDestination, bool iRowPattern) {
	TChanges changes;
	changes.fCount = 0;
	TSettings clip = iSource.fClip;
	if (iRowPattern) {
		clip.fPatterns[0] = iDestination % CLauncher::kRowCount;
	}
	AppendCopy(changes, kClipProperties, clip, iDestination);
	AppendCopy(changes, kFillInProperties, iSource.fFillIn, iDestination);
	AppendCopy(changes, kLandingProperties, iSource.fLanding, iDestination);
	AppendCopy(changes, kIntroProperties, iSource.fIntro, iDestination);
	AppendCopy(changes, kOutroProperties, iSource.fOutro, iDestination);
	return changes;
}

CPress::TChange CPress::RelaunchButton(int iSetup, int iTrack, bool iPressed) {
	if (iTrack < 0 || iTrack >= CLauncher::kTrackCount || (iPressed && iSetup != CLauncher::kSetupLaunchMode)) {
		return kNoChange;
	}
	return MakeChange(kRelaunch, iTrack, iPressed ? 1 : 0);
}

CPress::TChange CPress::ShowButton(int iSetup, int iTrack, int iRow, bool iPressedHoldsClip, bool iPressed) {
	if (!iPressed) {
		return MakeChange(kShow, 0, 0);
	}
	if (iSetup != CLauncher::kSetupLaunchMode || !iPressedHoldsClip || iTrack < 0 || iTrack >= CLauncher::kTrackCount || iRow < 1 || iRow > CLauncher::kRowCount) {
		return kNoChange;
	}
	return MakeChange(kShow, 0, CLauncher::ButtonIndex(iTrack, iRow) + 1);
}

CPress::TChange CPress::StopButton(int iTrack) {
	return MakeChange(kSelection, iTrack, CLauncher::kSelectionStop);
}

CPress::TChange CPress::FunctionButton(int iFunction, int iTrack, bool iTrackHasClips, bool iPressed, bool iTrackIsLive) {
	if (iTrack < 0 || iTrack >= CLauncher::kTrackCount) {
		return kNoChange;
	}
	if (iFunction == CLauncher::kFunctionLive) {
		return iPressed ? MakeChange(kLive, iTrack, iTrackIsLive ? 0 : 1) : kNoChange;
	}
	if (iPressed && !iTrackHasClips) {
		return kNoChange;
	}
	if (iFunction == CLauncher::kFunctionMute) {
		return MakeChange(kMute, iTrack, iPressed ? 1 : 0);
	}
	if (iFunction == CLauncher::kFunctionSolo) {
		return MakeChange(kSolo, iTrack, iPressed ? 1 : 0);
	}
	return iPressed ? StopButton(iTrack) : kNoChange;
}

CPress::TChange CPress::FunctionSelectButton(int iCurrentFunction, int iButton) {
	if (iButton < 0 || iButton >= CLauncher::kFunctionSelectCount) {
		return kNoChange;
	}
	return MakeChange(kFunction, 0, iButton == iCurrentFunction ? CLauncher::kFunctionLive : iButton);
}

CPress::TChanges CPress::SceneButton(int iSetup, int iScene, const bool iHoldsClip[], const int iColours[], int iCurrentDuplicate) {
	TChanges changes;
	changes.fCount = 0;
	if (iSetup == CLauncher::kSetupClipPicking) {
		changes.fChanges[changes.fCount++] = MakeChange(kLength, 0, CLauncher::LengthForScene(iScene));
		changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
		return changes;
	}
	if (CLauncher::IsClearMode(iSetup)) {
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			if (iHoldsClip[track]) {
				changes.fChanges[changes.fCount++] = MakeChange(kClipSwitches, CLauncher::ButtonIndex(track, iScene), Switches(false, iColours[track], false, false));
			}
		}
		if (changes.fCount > 0) {
			changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::ClearOfScene(iScene, iCurrentDuplicate, CLauncher::WithPatterns(iSetup)));
		}
		changes.fChanges[changes.fCount++] = MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
		return changes;
	}
	if (iSetup != CLauncher::kSetupLaunchMode) {
		return changes;
	}
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		changes.fChanges[changes.fCount++] = LaunchButton(iSetup, track, iScene, iHoldsClip[track], Edited(false));
	}
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		changes.fChanges[changes.fCount++] = RelaunchButton(iSetup, track, true);
	}
	return changes;
}

CPress::TChange CPress::SetupButton(int iSetup) {
	if (CLauncher::IsClearMode(iSetup) || CLauncher::IsDuplicateMode(iSetup) || iSetup == CLauncher::kSetupRecordMode || iSetup == CLauncher::kSetupQuantiseMode) {
		return kNoChange;
	}
	const bool inSetupMode = iSetup != CLauncher::kSetupLaunchMode;
	return MakeChange(kSetup, 0, inSetupMode ? CLauncher::kSetupLaunchMode : CLauncher::kSetupClipPicking);
}

CPress::TChange CPress::ClearButton(int iSetup, bool iWithPatterns) {
	if (iSetup == CLauncher::kSetupLaunchMode) {
		return MakeChange(kSetup, 0, iWithPatterns ? CLauncher::kSetupClearModeWithPatterns : CLauncher::kSetupClearMode);
	}
	if (CLauncher::IsClearMode(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	}
	return kNoChange;
}

CPress::TChanges CPress::ClearButtonDoubleClick(int iSetup, int iCurrentDuplicate) {
	TChanges changes;
	changes.fCount = 0;
	const TChange press = ClearButton(iSetup);
	if (press.fProperty != kNothing) {
		changes.fChanges[changes.fCount++] = press;
	}
	if (CLauncher::IsClearMode(iSetup)) {
		changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::UndoOf(iCurrentDuplicate));
	}
	return changes;
}

CPress::TChange CPress::DuplicateButton(int iSetup, bool iWithPatterns) {
	if (iSetup == CLauncher::kSetupLaunchMode) {
		return MakeChange(kSetup, 0, iWithPatterns ? CLauncher::kSetupSourcePickingWithPatterns : CLauncher::kSetupSourcePicking);
	}
	if (CLauncher::IsDuplicateMode(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	}
	return kNoChange;
}

CPress::TChange CPress::QuantiseButton(int iSetup, bool iHasLiveTrack, int iCurrentDuplicate) {
	if (iSetup == CLauncher::kSetupQuantiseMode) {
		return MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	}
	if (iSetup == CLauncher::kSetupQuantiseSetup) {
		return MakeChange(kSetup, 0, CLauncher::kSetupClipPicking);
	}
	if (!iHasLiveTrack) {
		return iSetup == CLauncher::kSetupLaunchMode ? MakeChange(kDuplicate, 0, CLauncher::RefusedQuantiseOf(iCurrentDuplicate)) : kNoChange;
	}
	if (iSetup == CLauncher::kSetupLaunchMode) {
		return MakeChange(kSetup, 0, CLauncher::kSetupQuantiseMode);
	}
	if (iSetup == CLauncher::kSetupClipPicking) {
		return MakeChange(kSetup, 0, CLauncher::kSetupQuantiseSetup);
	}
	return kNoChange;
}

CPress::TChanges CPress::QuantiseButtonDoubleClick(int iSetup, bool iHasLiveTrack, int iCurrentDuplicate) {
	TChanges changes;
	changes.fCount = 0;
	const TChange press = QuantiseButton(iSetup, iHasLiveTrack, iCurrentDuplicate);
	if (press.fProperty != kNothing) {
		changes.fChanges[changes.fCount++] = press;
	}
	if (iSetup == CLauncher::kSetupQuantiseMode) {
		changes.fChanges[changes.fCount++] = MakeChange(kDuplicate, 0, CLauncher::BakeOf(iCurrentDuplicate));
	}
	return changes;
}

CPress::TChange CPress::RecordButton(int iSetup, int iRecordState, int iCurrentDuplicate) {
	switch (iRecordState) {
		case CLauncher::kRecordNoTrack:
			return iSetup == CLauncher::kSetupLaunchMode ? MakeChange(kDuplicate, 0, CLauncher::RefusedRecordOf(iCurrentDuplicate)) : kNoChange;
		case CLauncher::kRecordReady:
			return iSetup == CLauncher::kSetupLaunchMode ? MakeChange(kSetup, 0, CLauncher::kSetupRecordMode) : kNoChange;
		case CLauncher::kRecordPicking:
			return MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
		case CLauncher::kRecordArmed:
		case CLauncher::kRecordRecording:
			return MakeChange(kRecord, 0, 0);
		default:
			return kNoChange;
	}
}

CPress::TChange CPress::BackButton(int iSetup) {
	if (iSetup == CLauncher::kSetupLaunchMode) {
		return kNoChange;
	}
	if (CLauncher::IsClearMode(iSetup) || CLauncher::IsDuplicateMode(iSetup) || iSetup == CLauncher::kSetupRecordMode || iSetup == CLauncher::kSetupQuantiseMode) {
		return MakeChange(kSetup, 0, CLauncher::kSetupLaunchMode);
	}
	if (CLauncher::IsOutroEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstIntroEditing + CLauncher::PickedButton(iSetup));
	}
	if (CLauncher::IsIntroEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstLandingEditing + CLauncher::PickedButton(iSetup));
	}
	if (CLauncher::IsLandingEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstFillInEditing + CLauncher::PickedButton(iSetup));
	}
	if (CLauncher::IsFillInEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstClipEditing + CLauncher::PickedButton(iSetup));
	}
	const bool inClipPicking = iSetup == CLauncher::kSetupClipPicking;
	return MakeChange(kSetup, 0, inClipPicking ? CLauncher::kSetupLaunchMode : CLauncher::kSetupClipPicking);
}

CPress::TChange CPress::HeldBackButton(int iSetup) {
	if (CLauncher::IsFillInEditing(iSetup) || CLauncher::IsLandingEditing(iSetup) || CLauncher::IsIntroEditing(iSetup) || CLauncher::IsOutroEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupClipPicking);
	}
	return BackButton(iSetup);
}

int CPress::PressTime(long long iSystemClockMicroseconds) {
	const long long milliseconds = iSystemClockMicroseconds / 1000;
	return static_cast<int>(((milliseconds % kPressTimeSteps) + kPressTimeSteps) % kPressTimeSteps);
}

bool CPress::IsHold(int iPressTime, int iReleaseTime) {
	const int held = ((iReleaseTime - iPressTime) % kPressTimeSteps + kPressTimeSteps) % kPressTimeSteps;
	return held >= kHoldMilliseconds;
}

CPress::TChange CPress::ForwardButton(int iSetup, bool iPickedHoldsClip) {
	if (!iPickedHoldsClip) {
		return kNoChange;
	}
	if (CLauncher::IsClipEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstFillInEditing + CLauncher::PickedButton(iSetup));
	}
	if (CLauncher::IsFillInEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstLandingEditing + CLauncher::PickedButton(iSetup));
	}
	if (CLauncher::IsLandingEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstIntroEditing + CLauncher::PickedButton(iSetup));
	}
	if (CLauncher::IsIntroEditing(iSetup)) {
		return MakeChange(kSetup, 0, CLauncher::kSetupFirstOutroEditing + CLauncher::PickedButton(iSetup));
	}
	return kNoChange;
}

CPress::TChange CPress::FillInButton(bool iPressed) {
	return MakeChange(kFillIn, 0, iPressed ? 1 : 0);
}
