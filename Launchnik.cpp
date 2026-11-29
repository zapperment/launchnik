#include <cstring>
#include "Launchnik.h"

#include "Tags.h"

namespace {

const TJBox_Float64 kBatchSize = 64.0;

// Not a value any property can have, so the first batch writes everything.
const TJBox_Int32 kNothingWritten = -1;

// The tags of the launch buttons' properties are a base plus 10 for each track
// plus the row; a base of its own for each kind of property.
const TJBox_Tag kClipSwitchesBase = 3000;
const TJBox_Tag kFillInSwitchesBase = 6000;
const TJBox_Tag kLandingSwitchesBase = 7000;
const TJBox_Tag kIntroSwitchesBase = 24000;
const TJBox_Tag kOutroSwitchesBase = 27000;
const TJBox_Tag kClipTagSpan = 1000;

const TJBox_Tag kOutputSettingBases[] = {
	kClipOutputBase, kFillInOutputBase, kLandingOutputBase, kIntroOutputBase, kOutroOutputBase,
};

bool IsOutputSettingTag(TJBox_Tag iTag) {
	for (TJBox_Tag base : kOutputSettingBases) {
		if (iTag >= base && iTag < base + kOutputSettingTagSpan) {
			return true;
		}
	}
	return false;
}

// The names of the CV outputs in motherboard_def.lua, by track and output.
const char* const kCVOutputPaths[CLauncher::kTrackCount][CLauncher::kOutputCount] = {
	{ "/cv_outputs/track1_a", "/cv_outputs/track1_b", "/cv_outputs/track1_c", "/cv_outputs/track1_d", "/cv_outputs/track1_e", "/cv_outputs/track1_f" },
	{ "/cv_outputs/track2_a", "/cv_outputs/track2_b", "/cv_outputs/track2_c", "/cv_outputs/track2_d", "/cv_outputs/track2_e", "/cv_outputs/track2_f" },
	{ "/cv_outputs/track3_a", "/cv_outputs/track3_b", "/cv_outputs/track3_c", "/cv_outputs/track3_d", "/cv_outputs/track3_e", "/cv_outputs/track3_f" },
	{ "/cv_outputs/track4_a", "/cv_outputs/track4_b", "/cv_outputs/track4_c", "/cv_outputs/track4_d", "/cv_outputs/track4_e", "/cv_outputs/track4_f" },
	{ "/cv_outputs/track5_a", "/cv_outputs/track5_b", "/cv_outputs/track5_c", "/cv_outputs/track5_d", "/cv_outputs/track5_e", "/cv_outputs/track5_f" },
	{ "/cv_outputs/track6_a", "/cv_outputs/track6_b", "/cv_outputs/track6_c", "/cv_outputs/track6_d", "/cv_outputs/track6_e", "/cv_outputs/track6_f" },
	{ "/cv_outputs/track7_a", "/cv_outputs/track7_b", "/cv_outputs/track7_c", "/cv_outputs/track7_d", "/cv_outputs/track7_e", "/cv_outputs/track7_f" },
	{ "/cv_outputs/track8_a", "/cv_outputs/track8_b", "/cv_outputs/track8_c", "/cv_outputs/track8_d", "/cv_outputs/track8_e", "/cv_outputs/track8_f" },
};

// The live outputs of each track in motherboard_def.lua: gate, note, control.
const char* const kLiveOutputPaths[CLauncher::kTrackCount][3] = {
	{ "/cv_outputs/track1_live_gate", "/cv_outputs/track1_live_note", "/cv_outputs/track1_live_control" },
	{ "/cv_outputs/track2_live_gate", "/cv_outputs/track2_live_note", "/cv_outputs/track2_live_control" },
	{ "/cv_outputs/track3_live_gate", "/cv_outputs/track3_live_note", "/cv_outputs/track3_live_control" },
	{ "/cv_outputs/track4_live_gate", "/cv_outputs/track4_live_note", "/cv_outputs/track4_live_control" },
	{ "/cv_outputs/track5_live_gate", "/cv_outputs/track5_live_note", "/cv_outputs/track5_live_control" },
	{ "/cv_outputs/track6_live_gate", "/cv_outputs/track6_live_note", "/cv_outputs/track6_live_control" },
	{ "/cv_outputs/track7_live_gate", "/cv_outputs/track7_live_note", "/cv_outputs/track7_live_control" },
	{ "/cv_outputs/track8_live_gate", "/cv_outputs/track8_live_note", "/cv_outputs/track8_live_control" },
};

} // namespace

CLaunchnik::CLaunchnik(TJBox_Float32 iSampleRate)
	:
	fNoteStates(JBox_GetMotherboardObjectRef("/note_states")),
	fCustomProps(JBox_GetMotherboardObjectRef("/custom_properties")),
	fTransport(JBox_GetMotherboardObjectRef("/transport")),
	fSampleRate(iSampleRate),
	fIsFirstBatch(true),
	fWrittenSetupLightFrame(kNothingWritten),
	fWrittenSetupCaptionFrame(kNothingWritten),
	fWrittenLogoFrame(kNothingWritten),
	fWrittenLaunchLabelsFrame(kNothingWritten),
	fWrittenBackButtonFrame(kNothingWritten),
	fWrittenBackLabelFrame(kNothingWritten),
	fWrittenFillInLight(kNothingWritten),
	fWrittenFillInLightFrame(kNothingWritten),
	fWrittenFillInLabelFrame(kNothingWritten),
	fWrittenClearLightFrame(kNothingWritten),
	fWrittenClearCaptionFrame(kNothingWritten),
	fWrittenDuplicateLightFrame(kNothingWritten),
	fWrittenDuplicateCaptionFrame(kNothingWritten),
	fWrittenForwardLight(kNothingWritten),
	fWrittenForwardLightFrame(kNothingWritten),
	fWrittenForwardLabelFrame(kNothingWritten),
	fWrittenTransitionDiagramsFrame(kNothingWritten),
	fWrittenShownClip(kNothingWritten),
	fBigDisplay(JBox_MakePropertyRef(fCustomProps, "big_display")),
	fHasWrittenBigDisplay(false),
	fBatchesSinceBigDisplay(0),
	fEmptyNamesRef(JBox_MakePropertyRef(fCustomProps, "empty_names")),
	fHasWrittenEmptyNames(false),
	fBatchesSinceEmptyNames(0)
{
	for (int name = 0; name < CNameDefaults::kNameCount; ++name) {
		fEmptyNames[name] = CNameDefaults::kEmpty;
	}
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		fWrittenOutputLabelsFrames[output] = kNothingWritten;
	}
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			fCVOutputs[track][output] = JBox_GetMotherboardObjectRef(kCVOutputPaths[track][output]);
			// Not a value any CV output can have, so the first batch writes them.
			fWrittenCVValues[track][output] = -2.0;
			fWrittenCVModes[track][output] = kNothingWritten;
		}
		for (int kind = 0; kind < 3; ++kind) {
			fLiveOutputs[track][kind] = JBox_GetMotherboardObjectRef(kLiveOutputPaths[track][kind]);
		}
		fWrittenFunctionLights[track] = kNothingWritten;
		fWrittenFunctionLightFrames[track] = kNothingWritten;
		for (int row = 0; row < CLauncher::kRowCount; ++row) {
			fWrittenLights[track][row] = kNothingWritten;
			fWrittenLightFrames[track][row] = kNothingWritten;
		}
	}
	for (int scene = 0; scene < CLauncher::kRowCount; ++scene) {
		fWrittenSceneLights[scene] = kNothingWritten;
		fWrittenSceneLightFrames[scene] = kNothingWritten;
		fWrittenSceneLabelFrames[scene] = kNothingWritten;
	}
	for (int function = 0; function < CLauncher::kFunctionSelectCount; ++function) {
		fWrittenFunctionSelectLightFrames[function] = kNothingWritten;
		fWrittenFunctionSelectCaptionFrames[function] = kNothingWritten;
	}
}

void CLaunchnik::RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	if (fIsFirstBatch) {
		// A song that has just been opened starts with its saved selections active.
		LoadEverything();
		fLauncher.Open();
		fIsFirstBatch = false;
	}
	HandleChanges(iPropertyDiffs, iDiffCount);
	fLauncher.Advance(ReadTransport());
	fLive.Advance();
	WriteOutputs();
	WriteLiveOutputs();
}

void CLaunchnik::WriteLiveOutputs() {
	// Poly CV needs a value every batch, for its handshake and its events.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		JBox_StoreMOMPropertyAsNumber(fLiveOutputs[track][0], kJBox_CVOutputValue, fLive.GetGateValue(track));
		JBox_StoreMOMPropertyAsNumber(fLiveOutputs[track][1], kJBox_CVOutputValue, fLive.GetNoteValue(track));
		JBox_StoreMOMPropertyAsNumber(fLiveOutputs[track][2], kJBox_CVOutputValue, fLive.GetControlValue(track));
	}
}

void CLaunchnik::LoadEverything() {
	for (int name = 0; name < CNameDefaults::kNameCount; ++name) {
		const TJBox_Value value = JBox_LoadMOMPropertyByTag(fCustomProps, CNameDefaults::NameTag(name));
		fEmptyNames[name] = JBox_GetStringLength(value) == 0 ? CNameDefaults::kEmpty : CNameDefaults::kSet;
	}
	HandleChange(kCustomPropsTag_Setup, JBox_LoadMOMPropertyByTag(fCustomProps, kCustomPropsTag_Setup));
	HandleChange(kCustomPropsTag_Length, JBox_LoadMOMPropertyByTag(fCustomProps, kCustomPropsTag_Length));
	HandleChange(kCustomPropsTag_Function, JBox_LoadMOMPropertyByTag(fCustomProps, kCustomPropsTag_Function));
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		HandleChange(SelectionTag(track), JBox_LoadMOMPropertyByTag(fCustomProps, SelectionTag(track)));
		HandleChange(LiveTag(track), JBox_LoadMOMPropertyByTag(fCustomProps, LiveTag(track)));
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			HandleChange(CVModeTag(track, output), JBox_LoadMOMPropertyByTag(fCustomProps, CVModeTag(track, output)));
		}
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			const TJBox_Tag tags[] = {
				ClipSwitchesTag(track, row), FillInSwitchesTag(track, row), LandingSwitchesTag(track, row),
				IntroSwitchesTag(track, row), OutroSwitchesTag(track, row),
			};
			for (TJBox_Tag tag : tags) {
				HandleChange(tag, JBox_LoadMOMPropertyByTag(fCustomProps, tag));
			}
			for (TJBox_Tag base : kOutputSettingBases) {
				for (int output = 0; output < CLauncher::kOutputCount; ++output) {
					const TJBox_Tag tag = OutputSettingTag(base, track, row, output);
					HandleChange(tag, JBox_LoadMOMPropertyByTag(fCustomProps, tag));
				}
			}
		}
	}
}

void CLaunchnik::HandleChanges(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {
	for (TJBox_UInt32 i = 0; i < iDiffCount; ++i) {
		const TJBox_PropertyDiff& diff = iPropertyDiffs[i];
		if (diff.fObjectRef == fNoteStates) {
			// The tag is the note number, the value its velocity, 0 once it ends.
			fLive.SetNote(static_cast<int>(diff.fPropertyTag), static_cast<int>(JBox_GetNumber(diff.fCurrentValue)));
			continue;
		}
		if (diff.fObjectRef != fCustomProps) {
			continue;
		}
		const int name = CNameDefaults::NameNumberOfTag(static_cast<int>(diff.fPropertyTag));
		if (name >= 0) {
			fEmptyNames[name] = JBox_GetStringLength(diff.fCurrentValue) == 0 ? CNameDefaults::kEmpty : CNameDefaults::kSet;
			continue;
		}
		if (!HandleKeyboardChange(diff.fPropertyTag, diff.fCurrentValue)) {
			HandleChange(diff.fPropertyTag, diff.fCurrentValue);
		}
	}
}

bool CLaunchnik::HandleKeyboardChange(TJBox_Tag iTag, const TJBox_Value& iValue) {
	if (iTag == kCustomPropsTag_KeyboardPitchBend) {
		fLive.SetPitchBend(JBox_GetNumber(iValue));
		return true;
	}
	if (iTag == kCustomPropsTag_KeyboardModWheel) {
		fLive.SetModWheel(JBox_GetNumber(iValue));
		return true;
	}
	if (iTag == kCustomPropsTag_KeyboardAftertouch) {
		fLive.SetAftertouch(JBox_GetNumber(iValue));
		return true;
	}
	if (iTag >= KeyboardControlTag(0) && iTag <= KeyboardControlTag(CLive::kControlCount - 1)) {
		fLive.SetControl(static_cast<int>(iTag - KeyboardControlTag(0)), static_cast<int>(JBox_GetNumber(iValue)));
		return true;
	}
	if (iTag >= KeyboardSwitchTag(0) && iTag <= KeyboardSwitchTag(CLive::kSwitchCount - 1)) {
		fLive.SetSwitch(static_cast<int>(iTag - KeyboardSwitchTag(0)), JBox_GetBoolean(iValue));
		return true;
	}
	return false;
}

void CLaunchnik::HandleChange(TJBox_Tag iTag, const TJBox_Value& iValue) {
	if (iTag == kCustomPropsTag_Setup) {
		const int setup = static_cast<int>(JBox_GetNumber(iValue));
		fLauncher.SetSetup(setup);
		return;
	}
	if (iTag == kCustomPropsTag_Length) {
		fLauncher.SetLength(static_cast<int>(JBox_GetNumber(iValue)));
		return;
	}
	if (iTag == kCustomPropsTag_FillIn) {
		fLauncher.SetFillInPressed(JBox_GetBoolean(iValue));
		return;
	}
	if (iTag == kCustomPropsTag_Show) {
		fLauncher.Show(static_cast<int>(JBox_GetNumber(iValue)) - 1);
		return;
	}
	if (iTag == kCustomPropsTag_Function) {
		fLauncher.SetFunction(static_cast<int>(JBox_GetNumber(iValue)));
		return;
	}
	if (iTag >= MuteTag(0) && iTag <= MuteTag(CLauncher::kTrackCount - 1)) {
		fLauncher.SetMutePressed(static_cast<int>(iTag - MuteTag(0)), JBox_GetBoolean(iValue));
		return;
	}
	if (iTag >= SoloTag(0) && iTag <= SoloTag(CLauncher::kTrackCount - 1)) {
		fLauncher.SetSoloPressed(static_cast<int>(iTag - SoloTag(0)), JBox_GetBoolean(iValue));
		return;
	}
	if (iTag >= LiveTag(0) && iTag <= LiveTag(CLauncher::kTrackCount - 1)) {
		const int track = static_cast<int>(iTag - LiveTag(0));
		fLauncher.SetLive(track, JBox_GetBoolean(iValue));
		fLive.SetLive(track, JBox_GetBoolean(iValue));
		return;
	}
	if (iTag >= RelaunchTag(0) && iTag <= RelaunchTag(CLauncher::kTrackCount - 1)) {
		fLauncher.SetRelaunchPressed(static_cast<int>(iTag - RelaunchTag(0)), JBox_GetBoolean(iValue));
		return;
	}
	if (iTag >= SelectionTag(0) && iTag <= SelectionTag(CLauncher::kTrackCount - 1)) {
		const int track = static_cast<int>(iTag - SelectionTag(0));
		fLauncher.SetSelection(track, static_cast<int>(JBox_GetNumber(iValue)));
		return;
	}
	if (iTag >= CVModeTag(0, 0) && iTag <= CVModeTag(CLauncher::kTrackCount - 1, CLauncher::kOutputCount - 1)) {
		const int track = static_cast<int>((iTag - CVModeTag(0, 0)) / 10);
		const int output = static_cast<int>((iTag - CVModeTag(0, 0)) % 10);
		fLauncher.SetCVMode(track, output, static_cast<int>(JBox_GetNumber(iValue)));
		return;
	}
	if (IsOutputSettingTag(iTag)) {
		HandleOutputSettingChange(iTag, static_cast<int>(JBox_GetNumber(iValue)));
		return;
	}
	const TJBox_Tag base = iTag - (iTag % kClipTagSpan);
	const bool isSwitchesTag = base == kClipSwitchesBase || base == kFillInSwitchesBase || base == kLandingSwitchesBase || base == kIntroSwitchesBase || base == kOutroSwitchesBase;
	if (!isSwitchesTag) {
		return;
	}
	const int track = static_cast<int>((iTag - base) / 10) - 1;
	const int row = static_cast<int>((iTag - base) % 10);
	// The colour first, so that a launch button that is emptied keeps it.
	const CLauncher::TSwitches switches = CLauncher::UnpackSwitches(static_cast<int>(JBox_GetNumber(iValue)));
	switch (base) {
		case kClipSwitchesBase:
			fLauncher.SetClipColour(track, row, switches.fColour);
			fLauncher.SetClipPresent(track, row, switches.fPresent);
			break;
		case kFillInSwitchesBase:
			fLauncher.SetFillInColour(track, row, switches.fColour);
			fLauncher.SetFillInOneBarPattern(track, row, switches.fOneBarPattern);
			fLauncher.SetFillInPresent(track, row, switches.fPresent);
			break;
		case kLandingSwitchesBase:
			fLauncher.SetLandingColour(track, row, switches.fColour);
			fLauncher.SetLandingOneBarPattern(track, row, switches.fOneBarPattern);
			fLauncher.SetLandingPresent(track, row, switches.fPresent);
			break;
		case kIntroSwitchesBase:
			fLauncher.SetIntroColour(track, row, switches.fColour);
			fLauncher.SetIntroOneBarPattern(track, row, switches.fOneBarPattern);
			fLauncher.SetIntroPresent(track, row, switches.fPresent);
			break;
		default:
			fLauncher.SetOutroColour(track, row, switches.fColour);
			fLauncher.SetOutroOneBarPattern(track, row, switches.fOneBarPattern);
			fLauncher.SetOutroPresent(track, row, switches.fPresent);
			break;
	}
}

void CLaunchnik::HandleOutputSettingChange(TJBox_Tag iTag, int iValue) {
	const TJBox_Tag base = iTag - (iTag % kOutputSettingTagSpan);
	const int offset = static_cast<int>(iTag - base);
	const int track = offset / 100 - 1;
	const int row = (offset / 10) % 10;
	const int output = offset % 10 - 1;
	const CLauncher::TOutputSettings settings = CLauncher::UnpackOutputSettings(iValue);
	switch (base) {
		case kClipOutputBase:
			fLauncher.SetClipPattern(track, row, output, settings.fPattern);
			fLauncher.SetClipUnipolar(track, row, output, settings.fUnipolar);
			fLauncher.SetClipBipolar(track, row, output, settings.fBipolar);
			fLauncher.SetClipTransition(track, row, output, settings.fTransition);
			break;
		case kFillInOutputBase:
			fLauncher.SetFillInPattern(track, row, output, settings.fPattern);
			fLauncher.SetFillInUnipolar(track, row, output, settings.fUnipolar);
			fLauncher.SetFillInBipolar(track, row, output, settings.fBipolar);
			fLauncher.SetFillInTransition(track, row, output, settings.fTransition);
			break;
		case kLandingOutputBase:
			fLauncher.SetLandingPattern(track, row, output, settings.fPattern);
			fLauncher.SetLandingUnipolar(track, row, output, settings.fUnipolar);
			fLauncher.SetLandingBipolar(track, row, output, settings.fBipolar);
			fLauncher.SetLandingTransition(track, row, output, settings.fTransition);
			break;
		case kIntroOutputBase:
			fLauncher.SetIntroPattern(track, row, output, settings.fPattern);
			fLauncher.SetIntroUnipolar(track, row, output, settings.fUnipolar);
			fLauncher.SetIntroBipolar(track, row, output, settings.fBipolar);
			fLauncher.SetIntroTransition(track, row, output, settings.fTransition);
			break;
		case kOutroOutputBase:
			fLauncher.SetOutroPattern(track, row, output, settings.fPattern);
			fLauncher.SetOutroUnipolar(track, row, output, settings.fUnipolar);
			fLauncher.SetOutroBipolar(track, row, output, settings.fBipolar);
			fLauncher.SetOutroTransition(track, row, output, settings.fTransition);
			break;
		default: break;
	}
}

CLauncher::TTransport CLaunchnik::ReadTransport() const {
	const TJBox_Float64 tempo = JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTempo);

	CLauncher::TTransport transport;
	transport.fPlaying = JBox_GetBoolean(JBox_LoadMOMPropertyByTag(fTransport, kJBox_TransportPlaying));
	transport.fPlayPos = JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportPlayPos);
	transport.fBatchLength = (kBatchSize / fSampleRate) * (tempo / 60.0) * CLauncher::kPPQPerCrotchet;
	transport.fTimeSignatureNumerator = static_cast<int>(JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTimeSignatureNumerator));
	transport.fTimeSignatureDenominator = static_cast<int>(JBox_LoadMOMPropertyAsNumber(fTransport, kJBox_TransportTimeSignatureDenominator));
	return transport;
}

void CLaunchnik::Write(TJBox_Tag iTag, TJBox_Int32 iValue, TJBox_Int32& ioWritten) {
	if (iValue != ioWritten) {
		ioWritten = iValue;
		JBox_StoreMOMPropertyByTag(fCustomProps, iTag, JBox_MakeNumber(iValue));
	}
}

void CLaunchnik::WriteBigDisplay() {
	// A little longer than the 25 milliseconds the host asks for.
	const int minimumBatches = static_cast<int>(0.03 * fSampleRate / kBatchSize) + 1;
	if (fBatchesSinceBigDisplay < minimumBatches) {
		++fBatchesSinceBigDisplay;
		if (fHasWrittenBigDisplay) {
			return;
		}
	}
	CBigDisplay::TState state;
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		state.fTables[output] = fLauncher.GetValueTable(output);
		fLauncher.GetOutputGraph(output, state.fGraphs[output]);
	}
	unsigned char bytes[CBigDisplay::kStateSize];
	CBigDisplay::Encode(state, bytes);
	if (fHasWrittenBigDisplay && std::memcmp(bytes, fWrittenBigDisplay, CBigDisplay::kStateSize) == 0) {
		return;
	}
	std::memcpy(fWrittenBigDisplay, bytes, CBigDisplay::kStateSize);
	fHasWrittenBigDisplay = true;
	fBatchesSinceBigDisplay = 0;
	JBox_SetRTStringData(fBigDisplay, CBigDisplay::kStateSize, bytes);
}

void CLaunchnik::WriteEmptyNames() {
	const int minimumBatches = static_cast<int>(0.03 * fSampleRate / kBatchSize) + 1;
	if (fBatchesSinceEmptyNames < minimumBatches) {
		++fBatchesSinceEmptyNames;
		if (fHasWrittenEmptyNames) {
			return;
		}
	}
	if (fHasWrittenEmptyNames && std::memcmp(fEmptyNames, fWrittenEmptyNames, CNameDefaults::kNameCount) == 0) {
		return;
	}
	std::memcpy(fWrittenEmptyNames, fEmptyNames, CNameDefaults::kNameCount);
	fHasWrittenEmptyNames = true;
	fBatchesSinceEmptyNames = 0;
	JBox_SetRTStringData(fEmptyNamesRef, CNameDefaults::kNameCount, reinterpret_cast<const TJBox_UInt8*>(fEmptyNames));
}

void CLaunchnik::WriteOutputs() {
	WriteBigDisplay();
	WriteEmptyNames();
	Write(kCustomPropsTag_SetupLightFrame, fLauncher.GetSetupLightFrame(), fWrittenSetupLightFrame);
	Write(kCustomPropsTag_SetupCaptionFrame, fLauncher.GetSetupCaptionFrame(), fWrittenSetupCaptionFrame);

	const TJBox_Int32 logoFrame = fLauncher.GetLogoFrame();
	if (logoFrame != fWrittenLogoFrame) {
		fWrittenLogoFrame = logoFrame;
		JBox_StoreMOMPropertyByTag(fCustomProps, kCustomPropsTag_LogoFrame, JBox_MakeNumber(logoFrame));
	}

	const TJBox_Int32 launchLabelsFrame = fLauncher.GetLaunchLabelsFrame();
	if (launchLabelsFrame != fWrittenLaunchLabelsFrame) {
		fWrittenLaunchLabelsFrame = launchLabelsFrame;
		JBox_StoreMOMPropertyByTag(fCustomProps, kCustomPropsTag_LaunchLabelsFrame, JBox_MakeNumber(launchLabelsFrame));
	}

	const TJBox_Int32 backButtonFrame = fLauncher.GetBackButtonFrame();
	if (backButtonFrame != fWrittenBackButtonFrame) {
		fWrittenBackButtonFrame = backButtonFrame;
		JBox_StoreMOMPropertyByTag(fCustomProps, kCustomPropsTag_BackButtonFrame, JBox_MakeNumber(backButtonFrame));
	}

	const TJBox_Int32 backLabelFrame = fLauncher.GetBackLabelFrame();
	if (backLabelFrame != fWrittenBackLabelFrame) {
		fWrittenBackLabelFrame = backLabelFrame;
		JBox_StoreMOMPropertyByTag(fCustomProps, kCustomPropsTag_BackLabelFrame, JBox_MakeNumber(backLabelFrame));
	}

	Write(kCustomPropsTag_FillInLight, fLauncher.GetFillInLightValue(), fWrittenFillInLight);
	Write(kCustomPropsTag_FillInLightFrame, fLauncher.GetFillInLightFrame(), fWrittenFillInLightFrame);
	Write(kCustomPropsTag_FillInLabelFrame, fLauncher.GetFillInLabelFrame(), fWrittenFillInLabelFrame);
	Write(kCustomPropsTag_ClearLightFrame, fLauncher.GetClearLightFrame(), fWrittenClearLightFrame);
	Write(kCustomPropsTag_ClearCaptionFrame, fLauncher.GetClearCaptionFrame(), fWrittenClearCaptionFrame);
	Write(kCustomPropsTag_DuplicateLightFrame, fLauncher.GetDuplicateLightFrame(), fWrittenDuplicateLightFrame);
	Write(kCustomPropsTag_DuplicateCaptionFrame, fLauncher.GetDuplicateCaptionFrame(), fWrittenDuplicateCaptionFrame);
	Write(kCustomPropsTag_ForwardLight, fLauncher.GetForwardLightValue(), fWrittenForwardLight);
	Write(kCustomPropsTag_ForwardLightFrame, fLauncher.GetForwardLightFrame(), fWrittenForwardLightFrame);
	Write(kCustomPropsTag_ForwardLabelFrame, fLauncher.GetForwardLabelFrame(), fWrittenForwardLabelFrame);
	Write(kCustomPropsTag_TransitionDiagramsFrame, fLauncher.GetTransitionDiagramsFrame(), fWrittenTransitionDiagramsFrame);
	// 0 for no shown clip, otherwise the button index plus one.
	Write(kCustomPropsTag_ShownClip, fLauncher.GetShownButton() + 1, fWrittenShownClip);
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		Write(OutputLabelsFrameTag(output), fLauncher.GetOutputLabelsFrame(output), fWrittenOutputLabelsFrames[output]);
	}

	for (int function = 0; function < CLauncher::kFunctionSelectCount; ++function) {
		Write(FunctionSelectLightFrameTag(function), fLauncher.GetFunctionSelectLightFrame(function), fWrittenFunctionSelectLightFrames[function]);
		Write(FunctionSelectCaptionFrameTag(function), fLauncher.GetFunctionSelectCaptionFrame(function), fWrittenFunctionSelectCaptionFrames[function]);
	}

	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		Write(FunctionLightTag(track), fLauncher.GetFunctionLightValue(track), fWrittenFunctionLights[track]);
		Write(FunctionLightFrameTag(track), fLauncher.GetFunctionLightFrame(track), fWrittenFunctionLightFrames[track]);

		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			const TJBox_Int32 light = fLauncher.GetLightValue(track, row);
			if (light != fWrittenLights[track][row - 1]) {
				fWrittenLights[track][row - 1] = light;
				JBox_StoreMOMPropertyByTag(fCustomProps, LightTag(track, row), JBox_MakeNumber(light));
			}

			const TJBox_Int32 frame = fLauncher.GetLightFrame(track, row);
			if (frame != fWrittenLightFrames[track][row - 1]) {
				fWrittenLightFrames[track][row - 1] = frame;
				JBox_StoreMOMPropertyByTag(fCustomProps, LightFrameTag(track, row), JBox_MakeNumber(frame));
			}
		}

		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			Write(CVModeCopyTag(track, output), fLauncher.GetCVMode(track, output), fWrittenCVModes[track][output]);
			const TJBox_Float64 cvValue = fLauncher.GetCVValue(track, output);
			if (cvValue != fWrittenCVValues[track][output]) {
				fWrittenCVValues[track][output] = cvValue;
				JBox_StoreMOMPropertyAsNumber(fCVOutputs[track][output], kJBox_CVOutputValue, cvValue);
			}
		}
	}

	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		const TJBox_Int32 light = fLauncher.GetSceneLightValue(scene);
		if (light != fWrittenSceneLights[scene - 1]) {
			fWrittenSceneLights[scene - 1] = light;
			JBox_StoreMOMPropertyByTag(fCustomProps, SceneLightTag(scene), JBox_MakeNumber(light));
		}

		const TJBox_Int32 frame = fLauncher.GetSceneLightFrame(scene);
		if (frame != fWrittenSceneLightFrames[scene - 1]) {
			fWrittenSceneLightFrames[scene - 1] = frame;
			JBox_StoreMOMPropertyByTag(fCustomProps, SceneLightFrameTag(scene), JBox_MakeNumber(frame));
		}

		const TJBox_Int32 labelFrame = fLauncher.GetSceneLabelFrame(scene);
		if (labelFrame != fWrittenSceneLabelFrames[scene - 1]) {
			fWrittenSceneLabelFrames[scene - 1] = labelFrame;
			JBox_StoreMOMPropertyByTag(fCustomProps, SceneLabelFrameTag(scene), JBox_MakeNumber(labelFrame));
		}
	}
}
