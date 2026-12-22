#pragma once

#include "Jukebox.h"
#include "BigDisplay.h"
#include "Labels.h"
#include "Launcher.h"
#include "Live.h"
#include "Names.h"

// Connects the rules in CLauncher to the host: feeds it selections, clips, CV
// modes, the setup state, the function, mute and solo presses and the
// transport, and writes states, lights, lamps, labels and CV back, and how
// often names have changed. Passes on
// what the keyboard plays to CLive, which drives the live outputs.
class CLaunchnik {
	public: explicit CLaunchnik(TJBox_Float32 iSampleRate);

	public: void RenderBatch(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);

	private: void LoadEverything();
	private: void HandleChanges(const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount);
	private: void HandleChange(TJBox_Tag iTag, const TJBox_Value& iValue);
	// A change of what the keyboard plays; false if iTag is not one.
	private: bool HandleKeyboardChange(TJBox_Tag iTag, const TJBox_Value& iValue);
	private: void WriteLiveOutputs();
	// A change of a setting of a clip's, a fill-in's or a landing's CV output.
	private: void HandleOutputSettingChange(TJBox_Tag iTag, int iValue);
	private: CLauncher::TTransport ReadTransport() const;
	private: void WriteOutputs();
	// Tells the big display what to show, unless it knows already; the host
	// takes a new string only every 25 milliseconds.
	private: void WriteBigDisplay();
	// Tells the display of the setup labels and captions the colour of each
	// word, unless it knows already, likewise every 25 milliseconds at most.
	private: void WriteSetupLabels();
	// Whether a realtime string may be written in this batch: always before
	// its first write, otherwise only once a little more than the 25
	// milliseconds the host asks for between writes have passed since the
	// last. ioBatchesSince counts the batches since; set it to 0 on writing.
	private: bool MayWriteString(int& ioBatchesSince, bool iHasWritten) const;
	// Stores a number unless it is what was last stored.
	private: void Write(TJBox_Tag iTag, TJBox_Int32 iValue, TJBox_Int32& ioWritten);

	private: CLauncher fLauncher;
	private: CLive fLive;
	private: TJBox_ObjectRef fNoteStates;
	private: TJBox_ObjectRef fLiveOutputs[CLauncher::kTrackCount][3];
	private: TJBox_ObjectRef fCustomProps;
	private: TJBox_ObjectRef fTransport;
	private: TJBox_ObjectRef fCVOutputs[CLauncher::kTrackCount][CLauncher::kOutputCount];
	private: TJBox_Float32 fSampleRate;
	private: bool fIsFirstBatch;

	// What was last written to the host, to avoid storing unchanged values.
	private: TJBox_Int32 fWrittenSetupLightFrame;
	private: TJBox_Int32 fWrittenLogoFrame;
	private: TJBox_Int32 fWrittenLaunchLabelsFrame;
	private: TJBox_Int32 fWrittenBackButtonFrame;
	private: TJBox_Int32 fWrittenFillInLight;
	private: TJBox_Int32 fWrittenFillInLightFrame;
	private: TJBox_Int32 fWrittenSideButtonsFrame;
	private: TJBox_Int32 fWrittenRecordState;
	private: TJBox_Int32 fWrittenRecordLightFrame;
	private: TJBox_Int32 fWrittenForwardLight;
	private: TJBox_Int32 fWrittenForwardLightFrame;
	private: TJBox_Int32 fWrittenTransitionDiagramsFrame;
	private: TJBox_Int32 fWrittenShownClip;
	private: TJBox_PropertyRef fBigDisplay;
	private: unsigned char fWrittenBigDisplay[CBigDisplay::kStateSize];
	private: bool fHasWrittenBigDisplay;
	private: int fBatchesSinceBigDisplay;
	// The colour of each word of the setup labels and captions, as last
	// written (see CLabels::EncodeSetup).
	private: TJBox_PropertyRef fSetupLabels;
	private: char fWrittenSetupLabels[CLabels::kSetupWordCount];
	private: bool fHasWrittenSetupLabels;
	private: int fBatchesSinceSetupLabels;
	// How often names have changed, modulo 256, and whether any has changed
	// in this batch, for the displays of the names.
	private: TJBox_Int32 fNameChanges;
	private: bool fHasNameChanged;
	private: TJBox_Int32 fWrittenNameChanges;
	private: TJBox_Int32 fWrittenOutputLabelsFrames[CLauncher::kOutputCount];
	private: TJBox_Int32 fWrittenFunctionLights[CLauncher::kTrackCount];
	private: TJBox_Int32 fWrittenFunctionLightFrames[CLauncher::kTrackCount];
	private: TJBox_Int32 fWrittenFunctionSelectLightFrames[CLauncher::kFunctionSelectCount];
	private: TJBox_Int32 fWrittenLights[CLauncher::kTrackCount][CLauncher::kRowCount];
	private: TJBox_Int32 fWrittenLightFrames[CLauncher::kTrackCount][CLauncher::kRowCount];
	private: TJBox_Int32 fWrittenSceneLights[CLauncher::kRowCount];
	private: TJBox_Int32 fWrittenSceneLightFrames[CLauncher::kRowCount];
	private: TJBox_Float64 fWrittenCVValues[CLauncher::kTrackCount][CLauncher::kOutputCount];
	private: TJBox_Int32 fWrittenCVModes[CLauncher::kTrackCount][CLauncher::kOutputCount];
};
