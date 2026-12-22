#include "Panel.h"

#include "Launcher.h"
#include "Press.h"
#include "Tags.h"

namespace {

// Layout of the grid display, in its own pixels; matches GUI2D/device_2D.lua.
const TJBox_Float32 kTrackPitch = 283.0f;
const TJBox_Float32 kRowPitch = 250.0f;
const TJBox_Float32 kButtonWidth = 205.0f;
const TJBox_Float32 kButtonHeight = 135.0f;

// The names of the tracks' selections in motherboard_def.lua.
const char* const kSelectionKeys[CLauncher::kTrackCount] = {
	"track1_selection", "track2_selection", "track3_selection", "track4_selection",
	"track5_selection", "track6_selection", "track7_selection", "track8_selection",
};

// The names of the tracks' mute and solo presses in motherboard_def.lua.
const char* const kMuteKeys[CLauncher::kTrackCount] = {
	"track1_mute", "track2_mute", "track3_mute", "track4_mute",
	"track5_mute", "track6_mute", "track7_mute", "track8_mute",
};
const char* const kSoloKeys[CLauncher::kTrackCount] = {
	"track1_solo", "track2_solo", "track3_solo", "track4_solo",
	"track5_solo", "track6_solo", "track7_solo", "track8_solo",
};
const char* const kLiveKeys[CLauncher::kTrackCount] = {
	"track1_live", "track2_live", "track3_live", "track4_live",
	"track5_live", "track6_live", "track7_live", "track8_live",
};

// What the keyboard strip stands for, in the order of its values in
// hdgui_2D.lua: whether each track is live, then the keyboard's controls and
// switches and its foot switch.
const char* const kKeyboardKeys[] = {
	"track1_live", "track2_live", "track3_live", "track4_live",
	"track5_live", "track6_live", "track7_live", "track8_live",
	"keyboard_control1", "keyboard_control2", "keyboard_control3", "keyboard_control4",
	"keyboard_control5", "keyboard_control6", "keyboard_control7", "keyboard_control8",
	"keyboard_switch1", "keyboard_switch2", "keyboard_switch3", "keyboard_switch4",
	"keyboard_switch5", "keyboard_switch6", "keyboard_switch7", "keyboard_switch8",
	"keyboard_foot_switch",
};
const int kKeyboardKeyCount = 25;
const TJBox_Float32 kKeyboardBoxSize = 10.0f;

// The size of the fill-in button's display.
const TJBox_Float32 kFillInWidth = 130.0f;
const TJBox_Float32 kFillInHeight = 135.0f;

// The size of a function button; the display of the function buttons is as
// wide as the eight of them, a track apart.
const TJBox_Float32 kFunctionButtonWidth = 70.0f;
const TJBox_Float32 kFunctionButtonHeight = 75.0f;

// Finds the launch button under a point of the grid display. Returns false for
// a point in the gaps between launch buttons.
bool FindLaunchButton(const TJBox_Point& iPoint, int& oTrack, int& oRow) {
	if (iPoint.fX < 0.0f || iPoint.fY < 0.0f) {
		return false;
	}
	const int column = static_cast<int>(iPoint.fX / kTrackPitch);
	const int line = static_cast<int>(iPoint.fY / kRowPitch);
	if (column >= CLauncher::kTrackCount || line >= CLauncher::kRowCount) {
		return false;
	}
	if (iPoint.fX - column * kTrackPitch >= kButtonWidth || iPoint.fY - line * kRowPitch >= kButtonHeight) {
		return false;
	}
	oTrack = column;
	oRow = line + 1;
	return true;
}

// Finds the scene button under a point of the scene buttons' display. Returns
// false for a point in the gaps between scene buttons.
bool FindSceneButton(const TJBox_Point& iPoint, int& oScene) {
	if (iPoint.fX < 0.0f || iPoint.fY < 0.0f) {
		return false;
	}
	const int line = static_cast<int>(iPoint.fY / kRowPitch);
	if (line >= CLauncher::kRowCount || iPoint.fY - line * kRowPitch >= kButtonHeight) {
		return false;
	}
	oScene = line + 1;
	return true;
}

// Finds the function button under a point of the function buttons' display.
// Returns false for a point in the gaps between function buttons.
bool FindFunctionButton(const TJBox_Point& iPoint, int& oTrack) {
	if (iPoint.fX < 0.0f || iPoint.fY < 0.0f || iPoint.fY >= kFunctionButtonHeight) {
		return false;
	}
	const int column = static_cast<int>(iPoint.fX / kTrackPitch);
	if (column >= CLauncher::kTrackCount || iPoint.fX - column * kTrackPitch >= kFunctionButtonWidth) {
		return false;
	}
	oTrack = column;
	return true;
}

// Whether a launch button holds a clip, fill-in, landing, intro or outro, its
// colour and one-bar pattern, from the property with this tag.
CLauncher::TSwitches LoadSwitches(TJBox_ObjectRef iCustomProps, TJBox_Tag iTag) {
	return CLauncher::UnpackSwitches(static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(iCustomProps, iTag))));
}

bool HoldsClip(TJBox_ObjectRef iCustomProps, int iButtonIndex) {
	const int track = iButtonIndex / CLauncher::kRowCount;
	const int row = iButtonIndex % CLauncher::kRowCount + 1;
	return LoadSwitches(iCustomProps, ClipSwitchesTag(track, row)).fPresent;
}

int ClipColour(TJBox_ObjectRef iCustomProps, int iButtonIndex) {
	const int track = iButtonIndex / CLauncher::kRowCount;
	const int row = iButtonIndex % CLauncher::kRowCount + 1;
	return LoadSwitches(iCustomProps, ClipSwitchesTag(track, row)).fColour;
}

bool TrackHoldsClips(TJBox_ObjectRef iCustomProps, int iTrack) {
	for (int row = 1; row <= CLauncher::kRowCount; ++row) {
		if (HoldsClip(iCustomProps, CLauncher::ButtonIndex(iTrack, row))) {
			return true;
		}
	}
	return false;
}

int LoadNumber(TJBox_ObjectRef iCustomProps, TJBox_Tag iTag) {
	return static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(iCustomProps, iTag)));
}

// The settings of a CV output of one kind: a clip's, a fill-in's, a
// landing's, an intro's or an outro's, as iBase says.
CLauncher::TOutputSettings LoadOutputSettings(TJBox_ObjectRef iCustomProps, TJBox_Tag iBase, int iTrack, int iRow, int iOutput) {
	return CLauncher::UnpackOutputSettings(LoadNumber(iCustomProps, OutputSettingTag(iBase, iTrack, iRow, iOutput)));
}

// What a press in clip editing, fill-in editing, landing editing, intro
// editing or outro editing needs to know of the settings being edited, the
// clip's, its fill-in's, its landing's, its intro's or its outro's.
CPress::TEdited LoadEdited(TJBox_ObjectRef iCustomProps, int iButtonIndex, int iSetup) {
	const int track = iButtonIndex / CLauncher::kRowCount;
	const int row = iButtonIndex % CLauncher::kRowCount + 1;
	CPress::TEdited edited = CPress::Edited(false);
	TJBox_Tag outputBase = kClipOutputBase;
	TJBox_Tag switchesTag = ClipSwitchesTag(track, row);
	if (CLauncher::IsFillInEditing(iSetup)) {
		outputBase = kFillInOutputBase;
		switchesTag = FillInSwitchesTag(track, row);
	}
	else if (CLauncher::IsLandingEditing(iSetup)) {
		outputBase = kLandingOutputBase;
		switchesTag = LandingSwitchesTag(track, row);
	}
	else if (CLauncher::IsIntroEditing(iSetup)) {
		outputBase = kIntroOutputBase;
		switchesTag = IntroSwitchesTag(track, row);
	}
	else if (CLauncher::IsOutroEditing(iSetup)) {
		outputBase = kOutroOutputBase;
		switchesTag = OutroSwitchesTag(track, row);
	}
	const CLauncher::TSwitches switches = LoadSwitches(iCustomProps, switchesTag);
	edited.fPresent = switches.fPresent;
	edited.fColour = switches.fColour;
	edited.fOneBarPattern = switches.fOneBarPattern;
	edited.fSetUp = switches.fSetUp;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		edited.fCVModes[output] = LoadNumber(iCustomProps, CVModeTag(track, output));
		const CLauncher::TOutputSettings settings = LoadOutputSettings(iCustomProps, outputBase, track, row, output);
		edited.fPatterns[output] = settings.fPattern;
		edited.fUnipolar[output] = settings.fUnipolar;
		edited.fBipolar[output] = settings.fBipolar;
		edited.fTransitions[output] = settings.fTransition;
	}
	return edited;
}

CPress::TClipValues LoadClipValues(TJBox_ObjectRef iCustomProps, int iButtonIndex) {
	const int track = iButtonIndex / CLauncher::kRowCount;
	const int row = iButtonIndex % CLauncher::kRowCount + 1;
	CPress::TClipValues values;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		const CLauncher::TOutputSettings settings = LoadOutputSettings(iCustomProps, kClipOutputBase, track, row, output);
		values.fPatterns[output] = settings.fPattern;
		values.fUnipolar[output] = settings.fUnipolar;
		values.fBipolar[output] = settings.fBipolar;
	}
	return values;
}

// One kind of settings of a launch button, whose properties have these tags.
CPress::TSettings LoadSettings(TJBox_ObjectRef iCustomProps, int iTrack, int iRow, TJBox_Tag iSwitchesTag, TJBox_Tag iOutputBase) {
	CPress::TSettings settings;
	const CLauncher::TSwitches switches = LoadSwitches(iCustomProps, iSwitchesTag);
	settings.fPresent = switches.fPresent;
	settings.fColour = switches.fColour;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		const CLauncher::TOutputSettings outputSettings = LoadOutputSettings(iCustomProps, iOutputBase, iTrack, iRow, output);
		settings.fPatterns[output] = outputSettings.fPattern;
		settings.fUnipolar[output] = outputSettings.fUnipolar;
		settings.fBipolar[output] = outputSettings.fBipolar;
		settings.fTransitions[output] = outputSettings.fTransition;
	}
	settings.fOneBarPattern = switches.fOneBarPattern;
	settings.fSetUp = switches.fSetUp;
	return settings;
}

// Everything a launch button holds, which a duplicate copies.
CPress::TButton LoadButton(TJBox_ObjectRef iCustomProps, int iButtonIndex) {
	const int track = iButtonIndex / CLauncher::kRowCount;
	const int row = iButtonIndex % CLauncher::kRowCount + 1;
	CPress::TButton button;
	button.fClip = LoadSettings(iCustomProps, track, row, ClipSwitchesTag(track, row), kClipOutputBase);
	button.fFillIn = LoadSettings(iCustomProps, track, row, FillInSwitchesTag(track, row), kFillInOutputBase);
	button.fLanding = LoadSettings(iCustomProps, track, row, LandingSwitchesTag(track, row), kLandingOutputBase);
	button.fIntro = LoadSettings(iCustomProps, track, row, IntroSwitchesTag(track, row), kIntroOutputBase);
	button.fOutro = LoadSettings(iCustomProps, track, row, OutroSwitchesTag(track, row), kOutroOutputBase);
	return button;
}

// The kinds of settings a launch button holds, in the order of
// kOutputSettingKeys.
enum ESettingsKind { kClipKind, kFillInKind, kLandingKind, kIntroKind, kOutroKind };

// The names of the changes of a CV output's settings, by kind and by the
// setting changed: pattern, unipolar value, bipolar value, transition.
const char* const kOutputSettingKeys[5][4] = {
	{ "gesture_clip_pattern", "gesture_clip_unipolar", "gesture_clip_bipolar", "gesture_clip_transition" },
	{ "gesture_fill_in_pattern", "gesture_fill_in_unipolar", "gesture_fill_in_bipolar", "gesture_fill_in_transition" },
	{ "gesture_landing_pattern", "gesture_landing_unipolar", "gesture_landing_bipolar", "gesture_landing_transition" },
	{ "gesture_intro_pattern", "gesture_intro_unipolar", "gesture_intro_bipolar", "gesture_intro_transition" },
	{ "gesture_outro_pattern", "gesture_outro_unipolar", "gesture_outro_bipolar", "gesture_outro_transition" },
};

// Writes the settings of a CV output, all four in one property (see
// docs/adr/0008), and names the change after the setting it changes; a
// change of several at once, such as a duplicate, has its name from the
// caller.
void StoreOutputSettings(TJBox_ObjectRef iCustomProps, TJBox_Tag iBase, ESettingsKind iKind, int iTrack, int iRow, const CPress::TChange& iChange, TJBox_GestureArgs& ioArgs) {
	const CLauncher::TOutputSettings before = LoadOutputSettings(iCustomProps, iBase, iTrack, iRow, iChange.fOutput);
	const CLauncher::TOutputSettings after = CLauncher::UnpackOutputSettings(iChange.fValue);
	JBox_StoreMOMPropertyByTag(iCustomProps, OutputSettingTag(iBase, iTrack, iRow, iChange.fOutput), JBox_MakeNumber(iChange.fValue));
	int setting = 3;
	if (after.fPattern != before.fPattern) {
		setting = 0;
	}
	else if (after.fUnipolar != before.fUnipolar) {
		setting = 1;
	}
	else if (after.fBipolar != before.fBipolar) {
		setting = 2;
	}
	ioArgs.fGestureNameKey = kOutputSettingKeys[iKind][setting];
}

// The names of the changes of the switches, by kind and by the switch
// changed: whether there is one, the colour.
const char* const kSwitchKeys[5][2] = {
	{ "gesture_clip_present", "gesture_clip_colour" },
	{ "gesture_fill_in_present", "gesture_fill_in_colour" },
	{ "gesture_landing_present", "gesture_landing_colour" },
	{ "gesture_intro_present", "gesture_intro_colour" },
	{ "gesture_outro_present", "gesture_outro_colour" },
};

// Writes whether there is a clip, fill-in, landing, intro or outro, its
// colour and one-bar pattern, all in one property (see docs/adr/0008), and
// names the change after the switch it changes, like StoreOutputSettings().
void StoreSwitches(TJBox_ObjectRef iCustomProps, TJBox_Tag iTag, ESettingsKind iKind, const CPress::TChange& iChange, TJBox_GestureArgs& ioArgs) {
	const CLauncher::TSwitches before = LoadSwitches(iCustomProps, iTag);
	const CLauncher::TSwitches after = CLauncher::UnpackSwitches(iChange.fValue);
	JBox_StoreMOMPropertyByTag(iCustomProps, iTag, JBox_MakeNumber(iChange.fValue));
	if (after.fPresent != before.fPresent) {
		ioArgs.fGestureNameKey = kSwitchKeys[iKind][0];
	}
	else if (after.fColour != before.fColour) {
		ioArgs.fGestureNameKey = kSwitchKeys[iKind][1];
	}
	else {
		ioArgs.fGestureNameKey = "gesture_one_bar_pattern";
	}
}

// Writes the one property a press changes. The names of the changes are keys
// of texts.lua; a name that is not a key makes the host refuse the change.
void Apply(const CPress::TChange& iChange, TJBox_ObjectRef iCustomProps, TJBox_GestureArgs& iArgs) {
	const int track = iChange.fIndex / CLauncher::kRowCount;
	const int row = iChange.fIndex % CLauncher::kRowCount + 1;

	switch (iChange.fProperty) {
		case CPress::kSelection:
			JBox_StoreMOMPropertyByTag(iCustomProps, SelectionTag(iChange.fIndex), JBox_MakeNumber(iChange.fValue));
			iArgs.fGestureNameKey = "gesture_selection";
			break;
		case CPress::kSetup:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_Setup, JBox_MakeNumber(iChange.fValue));
			iArgs.fGestureNameKey = "gesture_setup";
			break;
		case CPress::kLength:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_Length, JBox_MakeNumber(iChange.fValue));
			iArgs.fGestureNameKey = "gesture_length";
			break;
		case CPress::kClipSwitches:
			StoreSwitches(iCustomProps, ClipSwitchesTag(track, row), kClipKind, iChange, iArgs);
			break;
		case CPress::kClipOutput:
			StoreOutputSettings(iCustomProps, kClipOutputBase, kClipKind, track, row, iChange, iArgs);
			break;
		case CPress::kFillInSwitches:
			StoreSwitches(iCustomProps, FillInSwitchesTag(track, row), kFillInKind, iChange, iArgs);
			break;
		case CPress::kFillInOutput:
			StoreOutputSettings(iCustomProps, kFillInOutputBase, kFillInKind, track, row, iChange, iArgs);
			break;
		case CPress::kLandingSwitches:
			StoreSwitches(iCustomProps, LandingSwitchesTag(track, row), kLandingKind, iChange, iArgs);
			break;
		case CPress::kLandingOutput:
			StoreOutputSettings(iCustomProps, kLandingOutputBase, kLandingKind, track, row, iChange, iArgs);
			break;
		case CPress::kIntroSwitches:
			StoreSwitches(iCustomProps, IntroSwitchesTag(track, row), kIntroKind, iChange, iArgs);
			break;
		case CPress::kIntroOutput:
			StoreOutputSettings(iCustomProps, kIntroOutputBase, kIntroKind, track, row, iChange, iArgs);
			break;
		case CPress::kOutroSwitches:
			StoreSwitches(iCustomProps, OutroSwitchesTag(track, row), kOutroKind, iChange, iArgs);
			break;
		case CPress::kOutroOutput:
			StoreOutputSettings(iCustomProps, kOutroOutputBase, kOutroKind, track, row, iChange, iArgs);
			break;
		case CPress::kFillIn:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_FillIn, JBox_MakeBoolean(iChange.fValue != 0));
			iArgs.fGestureNameKey = "gesture_fill_in";
			break;
		case CPress::kFunction:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_Function, JBox_MakeNumber(iChange.fValue));
			iArgs.fGestureNameKey = "gesture_function";
			break;
		case CPress::kMute:
			JBox_StoreMOMPropertyByTag(iCustomProps, MuteTag(iChange.fIndex), JBox_MakeBoolean(iChange.fValue != 0));
			iArgs.fGestureNameKey = "gesture_mute";
			break;
		case CPress::kSolo:
			JBox_StoreMOMPropertyByTag(iCustomProps, SoloTag(iChange.fIndex), JBox_MakeBoolean(iChange.fValue != 0));
			iArgs.fGestureNameKey = "gesture_solo";
			break;
		case CPress::kLive:
			JBox_StoreMOMPropertyByTag(iCustomProps, LiveTag(iChange.fIndex), JBox_MakeBoolean(iChange.fValue != 0));
			iArgs.fGestureNameKey = "gesture_live";
			break;
		case CPress::kRelaunch:
			JBox_StoreMOMPropertyByTag(iCustomProps, RelaunchTag(iChange.fIndex), JBox_MakeBoolean(iChange.fValue != 0));
			iArgs.fGestureNameKey = "gesture_relaunch";
			break;
		case CPress::kShow:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_Show, JBox_MakeNumber(iChange.fValue));
			iArgs.fGestureNameKey = "gesture_show";
			break;
		case CPress::kRecordMode:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_RecordMode, JBox_MakeBoolean(iChange.fValue != 0));
			iArgs.fGestureNameKey = "gesture_record_mode";
			break;
		case CPress::kRecord:
			JBox_StoreMOMPropertyByTag(iCustomProps, RecordTag(iChange.fIndex), JBox_MakeNumber(iChange.fValue));
			iArgs.fGestureNameKey = "gesture_record_clip";
			break;
		case CPress::kDuplicate:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_Duplicate, JBox_MakeNumber(iChange.fValue));
			break;
		case CPress::kQuantisation:
			JBox_StoreMOMPropertyByTag(iCustomProps, kCustomPropsTag_Quantisation, JBox_MakeNumber(iChange.fValue));
			iArgs.fGestureNameKey = "gesture_quantisation";
			break;
		case CPress::kNothing:
			break;
	}
}

bool HasLiveTrack(TJBox_ObjectRef iCustomProps) {
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		if (JBox_GetBoolean(JBox_LoadMOMPropertyByTag(iCustomProps, LiveTag(track)))) {
			return true;
		}
	}
	return false;
}

// Whether launching a clip on a track records into it.
bool Records(TJBox_ObjectRef iCustomProps, int iTrack) {
	const bool recordMode = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(iCustomProps, kCustomPropsTag_RecordMode));
	const bool live = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(iCustomProps, LiveTag(iTrack)));
	return CLauncher::Records(recordMode, LoadNumber(iCustomProps, kCustomPropsTag_Length), live);
}

// Launches a clip and picks it as its track's record clip.
void LaunchRecordClip(TJBox_ObjectRef iCustomProps, int iSetup, int iTrack, int iRow, TJBox_GestureArgs& iArgs) {
	const CPress::TEdited pressed = LoadEdited(iCustomProps, CLauncher::ButtonIndex(iTrack, iRow), iSetup);
	const CPress::TChanges changes = CPress::RecordLaunchButton(iSetup, true, iTrack, iRow, pressed, LoadNumber(iCustomProps, RecordTag(iTrack)));
	for (int i = 0; i < changes.fCount; ++i) {
		Apply(changes.fChanges[i], iCustomProps, iArgs);
	}
}

// The fill-in button is held down from the tap until it is let go, so that
// automation records both.
void HandleFillInGesture(TJBox_GestureArgs& iArgs) {
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	if (iArgs.fCall == kJBox_OnTap && iArgs.fTap == kJBox_TapRegular) {
		iArgs.fConsumeFlag = true;
		Apply(CPress::FillInButton(true), customProps, iArgs);
	}
	// Only let go of a button that is held, not after a context menu.
	else if (iArgs.fCall == kJBox_OnRelease || iArgs.fCall == kJBox_OnCancel) {
		if (JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_FillIn))) {
			Apply(CPress::FillInButton(false), customProps, iArgs);
		}
	}
}

// In mute and solo function a function button is held down from the tap until
// it is let go, so that automation records both, like the fill-in button. In
// stop function the tap chooses stop, in live function it switches the track
// live or not.
void HandleFunctionButtonsGesture(TJBox_GestureArgs& iArgs) {
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	const int function = static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_Function)));
	if (iArgs.fCall == kJBox_OnTap && iArgs.fTap == kJBox_TapRegular) {
		int track = 0;
		if (!FindFunctionButton(iArgs.fStartState.fPoint, track)) {
			return;
		}
		iArgs.fConsumeFlag = true;
		const bool isLive = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, LiveTag(track)));
		Apply(CPress::FunctionButton(function, track, TrackHoldsClips(customProps, track), true, isLive), customProps, iArgs);
	}
	// Let go of whichever mute or solo button is held, whatever the function
	// is by now, but not after a context menu.
	else if (iArgs.fCall == kJBox_OnRelease || iArgs.fCall == kJBox_OnCancel) {
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			if (JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, MuteTag(track)))) {
				Apply(CPress::FunctionButton(CLauncher::kFunctionMute, track, true, false, false), customProps, iArgs);
			}
			if (JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, SoloTag(track)))) {
				Apply(CPress::FunctionButton(CLauncher::kFunctionSolo, track, true, false, false), customProps, iArgs);
			}
		}
	}
}

// Lets go of every relaunch press that a launch button or a scene button
// holds down, once the mouse button is let go, but not after a context menu.
void ReleaseRelaunches(TJBox_GestureArgs& iArgs) {
	if (iArgs.fCall != kJBox_OnRelease && iArgs.fCall != kJBox_OnCancel) {
		return;
	}
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		if (JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, RelaunchTag(track)))) {
			Apply(CPress::RelaunchButton(CLauncher::kSetupLaunchMode, track, false), customProps, iArgs);
		}
	}
	// A show press is let go of in the same way.
	if (JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_Show)) != 0) {
		Apply(CPress::ShowButton(CLauncher::kSetupLaunchMode, 0, 1, false, false), customProps, iArgs);
	}
}

TJBox_PropertyBox MakeBox(TJBox_PropertyRef iProperty, TJBox_Coord iLeft, TJBox_Coord iTop, TJBox_Coord iWidth, TJBox_Coord iHeight) {
	TJBox_PropertyBox box;
	box.fPropertyIndex = 0;
	box.fPropertyRef = iProperty;
	box.fRect.fLeft = iLeft;
	box.fRect.fTop = iTop;
	box.fRect.fRight = iLeft + iWidth;
	box.fRect.fBottom = iTop + iHeight;
	box.fFlags = 0;
	return box;
}

} // namespace

// The back button and the forward button act when they are let go, so that
// a hold of the back button can be told from a click. The tap only takes the
// gesture and notes when it began; a cancel does nothing.
void HandleBackAndForwardGesture(TJBox_GestureArgs& iArgs) {
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	const bool isBack = iArgs.fDisplayInfo.fID == kDisplayID_BackButton;
	if (iArgs.fCall == kJBox_OnTap && iArgs.fTap == kJBox_TapRegular) {
		iArgs.fConsumeFlag = true;
		if (isBack) {
			JBox_StoreMOMPropertyByTag(customProps, kCustomPropsTag_BackPressedAt, JBox_MakeNumber(CPress::PressTime(iArgs.fTimeStamp.fSystemClockUS)));
		}
		return;
	}
	if (iArgs.fCall != kJBox_OnRelease) {
		return;
	}
	const int setup = static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_Setup)));
	if (isBack) {
		const int pressedAt = static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_BackPressedAt)));
		const bool held = CPress::IsHold(pressedAt, CPress::PressTime(iArgs.fTimeStamp.fSystemClockUS));
		Apply(held ? CPress::HeldBackButton(setup) : CPress::BackButton(setup), customProps, iArgs);
		return;
	}
	const int picked = CLauncher::PickedButton(setup);
	const bool pickedHoldsClip = picked >= 0 && HoldsClip(customProps, picked);
	Apply(CPress::ForwardButton(setup, pickedHoldsClip), customProps, iArgs);
}

// Gives every name that stands for its default (see docs/adr/0007) a single
// underscore instead; names the user typed are left as they are.
void UnderscoreDefaultName(TJBox_ObjectRef iCustomProps, TJBox_Tag iTag) {
	if (JBox_GetStringLength(JBox_LoadMOMPropertyByTag(iCustomProps, iTag)) == 0) {
		const TJBox_UInt8 underscore[] = { '_' };
		JBox_StoreMOMPropertyStringTag(iCustomProps, iTag, 1, underscore);
	}
}

// A double-click on the logo underscores every default name at once, one
// step of the undo history; a single click does nothing.
void HandleLogoGesture(TJBox_GestureArgs& iArgs) {
	if (iArgs.fCall != kJBox_OnTap || iArgs.fTap != kJBox_TapRegular || !iArgs.fTapDouble) {
		return;
	}
	iArgs.fConsumeFlag = true;
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		UnderscoreDefaultName(customProps, TrackNameTag(track));
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			UnderscoreDefaultName(customProps, ClipNameTag(track, row));
		}
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			UnderscoreDefaultName(customProps, OutputNameTag(track, output));
		}
	}
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		UnderscoreDefaultName(customProps, SceneNameTag(scene));
	}
	iArgs.fGestureNameKey = "gesture_underscore_names";
}

void HandlePanelGesture(TJBox_GestureArgs& iArgs) {
	if (iArgs.fDisplayInfo.fID == kDisplayID_Keyboard) {
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_Logo || iArgs.fDisplayInfo.fID == kDisplayID_FoldedLogo) {
		HandleLogoGesture(iArgs);
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_BackButton || iArgs.fDisplayInfo.fID == kDisplayID_ForwardButton) {
		HandleBackAndForwardGesture(iArgs);
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_FillInButton) {
		HandleFillInGesture(iArgs);
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_FunctionButtons) {
		HandleFunctionButtonsGesture(iArgs);
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_Grid || iArgs.fDisplayInfo.fID == kDisplayID_SceneButtons) {
		ReleaseRelaunches(iArgs);
	}
	if (iArgs.fCall != kJBox_OnTap || iArgs.fTap != kJBox_TapRegular) {
		return;
	}
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");
	const int setup = static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_Setup)));

	const int functionSelect = static_cast<int>(iArgs.fDisplayInfo.fID) - static_cast<int>(kDisplayID_FirstFunctionSelectButton);
	if (functionSelect >= 0 && functionSelect < CLauncher::kFunctionSelectCount) {
		iArgs.fConsumeFlag = true;
		const int function = static_cast<int>(JBox_GetNumber(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_Function)));
		Apply(CPress::FunctionSelectButton(function, functionSelect), customProps, iArgs);
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_SetupButton) {
		iArgs.fConsumeFlag = true;
		Apply(CPress::SetupButton(setup), customProps, iArgs);
		return;
	}
	// The second click of a double-click, which the host tells, leaves the
	// clear mode the first entered and sends the undo message, in one step
	// of the undo history (docs/adr/0020).
	if (iArgs.fDisplayInfo.fID == kDisplayID_ClearButton) {
		iArgs.fConsumeFlag = true;
		if (iArgs.fTapDouble && CLauncher::IsClearMode(setup)) {
			const CPress::TChanges changes = CPress::ClearButtonDoubleClick(setup, LoadNumber(customProps, kCustomPropsTag_Duplicate));
			for (int i = 0; i < changes.fCount; ++i) {
				Apply(changes.fChanges[i], customProps, iArgs);
			}
			iArgs.fGestureNameKey = "gesture_undo_recording";
			return;
		}
		// With the shift key held, clear mode with patterns (docs/adr/0023).
		Apply(CPress::ClearButton(setup, iArgs.fCurrentState.fModifierKeys.fShift), customProps, iArgs);
		iArgs.fGestureNameKey = "gesture_clear_mode";
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_RecordButton) {
		iArgs.fConsumeFlag = true;
		const bool recordMode = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, kCustomPropsTag_RecordMode));
		const CPress::TChanges changes = CPress::RecordButton(recordMode, LoadNumber(customProps, kCustomPropsTag_RecordState), HasLiveTrack(customProps), LoadNumber(customProps, kCustomPropsTag_Duplicate));
		for (int i = 0; i < changes.fCount; ++i) {
			Apply(changes.fChanges[i], customProps, iArgs);
		}
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_DuplicateButton) {
		iArgs.fConsumeFlag = true;
		Apply(CPress::DuplicateButton(setup, iArgs.fCurrentState.fModifierKeys.fShift), customProps, iArgs);
		iArgs.fGestureNameKey = "gesture_duplicate_mode";
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_QuantiseButton) {
		iArgs.fConsumeFlag = true;
		const bool hasLiveTrack = HasLiveTrack(customProps);
		// The second click of a double-click leaves the quantise mode the
		// first entered and sends the bake message, in one step of the undo
		// history (docs/adr/0022).
		if (iArgs.fTapDouble && setup == CLauncher::kSetupQuantiseMode) {
			const CPress::TChanges changes = CPress::QuantiseButtonDoubleClick(setup, hasLiveTrack, LoadNumber(customProps, kCustomPropsTag_Duplicate));
			for (int i = 0; i < changes.fCount; ++i) {
				Apply(changes.fChanges[i], customProps, iArgs);
			}
			iArgs.fGestureNameKey = "gesture_bake_recording";
			return;
		}
		const CPress::TChange change = CPress::QuantiseButton(setup, hasLiveTrack, LoadNumber(customProps, kCustomPropsTag_Duplicate));
		Apply(change, customProps, iArgs);
		iArgs.fGestureNameKey = change.fProperty == CPress::kDuplicate ? "gesture_show_alert" : "gesture_quantise_mode";
		return;
	}
	// In launch mode a click with the shift key held launches nothing: on a
	// launch button that holds a clip it is a show press, and on any other
	// launch button and on a scene button it does nothing.
	const bool shiftInLaunchMode = setup == CLauncher::kSetupLaunchMode && iArgs.fCurrentState.fModifierKeys.fShift;
	if (iArgs.fDisplayInfo.fID == kDisplayID_SceneButtons) {
		if (shiftInLaunchMode) {
			iArgs.fConsumeFlag = true;
			return;
		}
		int scene = 0;
		if (!FindSceneButton(iArgs.fStartState.fPoint, scene)) {
			return;
		}
		iArgs.fConsumeFlag = true;

		bool holdsClip[CLauncher::kTrackCount];
		int colours[CLauncher::kTrackCount];
		bool sceneHoldsClip = false;
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			holdsClip[track] = HoldsClip(customProps, CLauncher::ButtonIndex(track, scene));
			colours[track] = ClipColour(customProps, CLauncher::ButtonIndex(track, scene));
			sceneHoldsClip = sceneHoldsClip || holdsClip[track];
		}
		// Duplicating a scene and returning to launch mode are one step of the
		// undo history. The scene is copied track by track, then the setup
		// state changes.
		if (CLauncher::IsDuplicateMode(setup)) {
			const CPress::TChange change = CPress::DuplicateModeSceneButton(setup, scene, sceneHoldsClip);
			const int source = CLauncher::SourceScene(setup);
			if (change.fProperty != CPress::kNothing && source > 0) {
				for (int track = 0; track < CLauncher::kTrackCount; ++track) {
					const CPress::TButton button = LoadButton(customProps, CLauncher::ButtonIndex(track, source));
					const bool rowPattern = CPress::CopiesRowPattern(CLauncher::WithPatterns(setup), LoadNumber(customProps, CVModeTag(track, 0)), button);
					const CPress::TChanges copy = CPress::CopyButton(button, CLauncher::ButtonIndex(track, scene), rowPattern);
					for (int i = 0; i < copy.fCount; ++i) {
						Apply(copy.fChanges[i], customProps, iArgs);
					}
				}
				const int currentDuplicate = LoadNumber(customProps, kCustomPropsTag_Duplicate);
				Apply(CPress::SceneDuplicate(setup, scene, currentDuplicate), customProps, iArgs);
			}
			Apply(change, customProps, iArgs);
			if (change.fProperty != CPress::kNothing && source > 0) {
				iArgs.fGestureNameKey = "gesture_duplicate_scene";
			}
			return;
		}
		// Quantising a scene and returning to launch mode are one step of the
		// undo history.
		if (setup == CLauncher::kSetupQuantiseMode) {
			bool sceneCanQuantise = false;
			bool sceneHoldsLiveClip = false;
			for (int track = 0; track < CLauncher::kTrackCount; ++track) {
				const bool live = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, LiveTag(track)));
				const int pattern = LoadOutputSettings(customProps, kClipOutputBase, track, scene, 0).fPattern;
				sceneCanQuantise = sceneCanQuantise || CLauncher::CanQuantise(live, holdsClip[track], LoadNumber(customProps, CVModeTag(track, 0)), scene, pattern);
				sceneHoldsLiveClip = sceneHoldsLiveClip || (live && holdsClip[track]);
			}
			const CPress::TChanges changes = CPress::QuantiseModeSceneButton(setup, scene, sceneCanQuantise, sceneHoldsLiveClip, LoadNumber(customProps, kCustomPropsTag_Duplicate));
			for (int i = 0; i < changes.fCount; ++i) {
				Apply(changes.fChanges[i], customProps, iArgs);
			}
			if (changes.fCount > 1) {
				iArgs.fGestureNameKey = "gesture_quantise_scene";
			}
			else if (changes.fCount == 1) {
				iArgs.fGestureNameKey = "gesture_show_alert";
			}
			return;
		}
		const CPress::TChanges changes = CPress::SceneButton(setup, scene, holdsClip, colours, LoadNumber(customProps, kCustomPropsTag_Duplicate));
		for (int i = 0; i < changes.fCount; ++i) {
			if (changes.fChanges[i].fProperty != CPress::kNothing) {
				// In record mode the live tracks record into the scene instead.
				const CPress::TChange& change = changes.fChanges[i];
				const bool launches = setup == CLauncher::kSetupLaunchMode;
				if (launches && Records(customProps, change.fIndex)) {
					if (change.fProperty == CPress::kSelection) {
						LaunchRecordClip(customProps, setup, change.fIndex, scene, iArgs);
					}
					continue;
				}
				Apply(change, customProps, iArgs);
			}
		}
		// All the changes of a press are one step of the undo history, named
		// after what the press was for.
		if (CLauncher::IsClearMode(setup)) {
			iArgs.fGestureNameKey = "gesture_clear_scene";
		}
		else if (changes.fCount > 0) {
			iArgs.fGestureNameKey = changes.fChanges[0].fProperty == CPress::kLength ? "gesture_length" : "gesture_scene";
		}
		return;
	}
	if (iArgs.fDisplayInfo.fID != kDisplayID_Grid) {
		return;
	}

	int track = 0;
	int row = 0;
	if (!FindLaunchButton(iArgs.fStartState.fPoint, track, row)) {
		return;
	}
	iArgs.fConsumeFlag = true;

	if (shiftInLaunchMode) {
		Apply(CPress::ShowButton(setup, track, row, HoldsClip(customProps, CLauncher::ButtonIndex(track, row)), true), customProps, iArgs);
		return;
	}

	// Clearing a launch button and returning to launch mode are one step of
	// the undo history.
	if (CLauncher::IsClearMode(setup)) {
		const int pressed = CLauncher::ButtonIndex(track, row);
		const int pattern = LoadOutputSettings(customProps, kClipOutputBase, track, row, 0).fPattern;
		const CPress::TChanges changes = CPress::ClearModeLaunchButton(setup, track, row, HoldsClip(customProps, pressed), ClipColour(customProps, pressed), LoadNumber(customProps, CVModeTag(track, 0)), pattern, LoadNumber(customProps, kCustomPropsTag_Duplicate));
		for (int i = 0; i < changes.fCount; ++i) {
			Apply(changes.fChanges[i], customProps, iArgs);
		}
		iArgs.fGestureNameKey = changes.fCount == 1 && changes.fChanges[0].fProperty == CPress::kDuplicate ? "gesture_show_alert" : "gesture_clear_clip";
		return;
	}

	if (setup == CLauncher::kSetupQuantiseSetup) {
		Apply(CPress::QuantiseSetupLaunchButton(setup, track, row, LoadNumber(customProps, kCustomPropsTag_Quantisation)), customProps, iArgs);
		return;
	}

	// Quantising a launch button and returning to launch mode are one step of
	// the undo history.
	if (setup == CLauncher::kSetupQuantiseMode) {
		const bool live = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(customProps, LiveTag(track)));
		const int pattern = LoadOutputSettings(customProps, kClipOutputBase, track, row, 0).fPattern;
		const CPress::TChanges changes = CPress::QuantiseModeLaunchButton(setup, track, row, live, HoldsClip(customProps, CLauncher::ButtonIndex(track, row)), LoadNumber(customProps, CVModeTag(track, 0)), pattern, LoadNumber(customProps, kCustomPropsTag_Duplicate));
		for (int i = 0; i < changes.fCount; ++i) {
			Apply(changes.fChanges[i], customProps, iArgs);
		}
		if (changes.fCount > 1) {
			iArgs.fGestureNameKey = "gesture_quantise_clip";
		}
		else if (changes.fCount == 1) {
			iArgs.fGestureNameKey = "gesture_show_alert";
		}
		return;
	}

	// In record mode, launching a clip on a live track, turning it on if it is
	// empty and picking it as the record clip are one step of the undo history.
	if (setup == CLauncher::kSetupLaunchMode && Records(customProps, track)) {
		LaunchRecordClip(customProps, setup, track, row, iArgs);
		iArgs.fGestureNameKey = "gesture_record_clip";
		return;
	}

	// Duplicating a launch button and returning to launch mode are one step
	// of the undo history.
	if (CLauncher::IsDuplicateMode(setup)) {
		const int source = CLauncher::SourceButton(setup);
		const int pressed = CLauncher::ButtonIndex(track, row);
		const CPress::TButton sourceButton = LoadButton(customProps, source >= 0 ? source : pressed);
		const int sourceCVMode = LoadNumber(customProps, CVModeTag((source >= 0 ? source : pressed) / CLauncher::kRowCount, 0));
		const int currentDuplicate = LoadNumber(customProps, kCustomPropsTag_Duplicate);
		const CPress::TChanges changes = CPress::DuplicateModeLaunchButton(setup, track, row, HoldsClip(customProps, pressed), sourceButton, sourceCVMode, currentDuplicate);
		for (int i = 0; i < changes.fCount; ++i) {
			Apply(changes.fChanges[i], customProps, iArgs);
		}
		if (changes.fCount > 1) {
			iArgs.fGestureNameKey = "gesture_duplicate_clip";
		}
		else if (changes.fCount == 1 && changes.fChanges[0].fProperty == CPress::kDuplicate) {
			iArgs.fGestureNameKey = "gesture_show_alert";
		}
		return;
	}

	const int picked = CLauncher::PickedButton(setup);
	if (picked >= 0 && !CLauncher::IsClipEditing(setup)) {
		const CPress::TEdited edited = LoadEdited(customProps, picked, setup);
		const CPress::TClipValues clip = LoadClipValues(customProps, picked);
		CPress::TChanges changes;
		const char* presentKey;
		if (CLauncher::IsFillInEditing(setup)) {
			changes = CPress::FillInEditingLaunchButton(setup, track, row, edited, clip);
			presentKey = "gesture_fill_in_present";
		}
		else if (CLauncher::IsLandingEditing(setup)) {
			changes = CPress::LandingEditingLaunchButton(setup, track, row, edited, clip);
			presentKey = "gesture_landing_present";
		}
		else if (CLauncher::IsIntroEditing(setup)) {
			changes = CPress::IntroEditingLaunchButton(setup, track, row, edited, clip);
			presentKey = "gesture_intro_present";
		}
		else {
			changes = CPress::OutroEditingLaunchButton(setup, track, row, edited, clip);
			presentKey = "gesture_outro_present";
		}
		for (int i = 0; i < changes.fCount; ++i) {
			Apply(changes.fChanges[i], customProps, iArgs);
		}
		// Setting up a new fill-in, landing, intro or outro is one step of the
		// undo history, named after switching it on.
		if (changes.fCount > 1) {
			iArgs.fGestureNameKey = presentKey;
		}
		return;
	}
	const bool pressedHoldsClip = HoldsClip(customProps, CLauncher::ButtonIndex(track, row));
	const CPress::TEdited pickedClip = picked >= 0 ? LoadEdited(customProps, picked, setup) : CPress::Edited(false);
	// In launch mode the press holds the track's relaunch press down as well,
	// after the selection, which the realtime code compares it with; the undo
	// history names it after the selection.
	Apply(CPress::LaunchButton(setup, track, row, pressedHoldsClip, pickedClip), customProps, iArgs);
	const char* gestureNameKey = iArgs.fGestureNameKey;
	Apply(CPress::RelaunchButton(setup, track, true), customProps, iArgs);
	iArgs.fGestureNameKey = gestureNameKey;
}

void SetUpPanelDisplay(const TJBox_DisplayArgs& iArgs) {
	const TJBox_ObjectRef customProps = JBox_GetMotherboardObjectRef("/custom_properties");

	if (iArgs.fDisplayInfo.fID == kDisplayID_Grid) {
		TJBox_PropertyBox boxes[CLauncher::kButtonCount];
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			const TJBox_PropertyRef selection = JBox_MakePropertyRef(customProps, kSelectionKeys[track]);
			for (int row = 1; row <= CLauncher::kRowCount; ++row) {
				boxes[CLauncher::ButtonIndex(track, row)] = MakeBox(selection, track * kTrackPitch, (row - 1) * kRowPitch, kButtonWidth, kButtonHeight);
			}
		}
		TJBox_PropertyInfo info;
		info.fBoxes = boxes;
		info.fCount = CLauncher::kButtonCount;
		JBox_SetPropertyInfo(&info);
		return;
	}
	// A function button stands for what it changes in the selected function,
	// which is the display's only value: the selection in stop function, the
	// mute or solo press, or whether the track is live, in the others, so that
	// the context menu edits the automation of that.
	if (iArgs.fDisplayInfo.fID == kDisplayID_FunctionButtons) {
		const int function = static_cast<int>(JBox_GetNumber(iArgs.fParams[0]));
		const char* const* keys = function == CLauncher::kFunctionMute ? kMuteKeys
			: function == CLauncher::kFunctionSolo ? kSoloKeys
			: function == CLauncher::kFunctionLive ? kLiveKeys
			: kSelectionKeys;
		TJBox_PropertyBox boxes[CLauncher::kTrackCount];
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			const TJBox_PropertyRef property = JBox_MakePropertyRef(customProps, keys[track]);
			boxes[track] = MakeBox(property, track * kTrackPitch, 0.0f, kFunctionButtonWidth, kFunctionButtonHeight);
		}
		TJBox_PropertyInfo info;
		info.fBoxes = boxes;
		info.fCount = CLauncher::kTrackCount;
		JBox_SetPropertyInfo(&info);
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_Keyboard) {
		TJBox_PropertyBox boxes[kKeyboardKeyCount];
		for (int index = 0; index < kKeyboardKeyCount; ++index) {
			boxes[index] = MakeBox(JBox_MakePropertyRef(customProps, kKeyboardKeys[index]), index * kKeyboardBoxSize, 0.0f, kKeyboardBoxSize, kKeyboardBoxSize);
		}
		TJBox_PropertyInfo info;
		info.fBoxes = boxes;
		info.fCount = kKeyboardKeyCount;
		JBox_SetPropertyInfo(&info);
		return;
	}
	if (iArgs.fDisplayInfo.fID == kDisplayID_FillInButton) {
		const TJBox_PropertyBox box = MakeBox(JBox_MakePropertyRef(customProps, "fill_in"), 0.0f, 0.0f, kFillInWidth, kFillInHeight);
		TJBox_PropertyInfo info;
		info.fBoxes = &box;
		info.fCount = 1;
		JBox_SetPropertyInfo(&info);
	}
}
