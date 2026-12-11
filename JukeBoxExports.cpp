#include <cstring> 
#include "Jukebox.h"
#include "Launchnik.h" 
#include "BigDisplayPanel.h"
#include "NamesPanel.h"
#include "LabelsPanel.h"
#include "Panel.h"

void* JBox_Export_CreateNativeObject(const char iOperation[], const TJBox_Value iParams[], TJBox_UInt32 iCount) {
  if(std::strcmp(iOperation, "Instance") == 0){ 
		// iParams[0] is the sample rate, passed by init_instance in realtime_controller.lua
		TJBox_Float32 sampleRate = static_cast<TJBox_Float32>(JBox_GetNumber(iParams[0]));
		return new CLaunchnik(sampleRate);
	}
  return nullptr;
}

void JBox_Export_RenderRealtime(void* privateState, const TJBox_PropertyDiff iPropertyDiffs[], TJBox_UInt32 iDiffCount) {

	if(privateState == nullptr){ 
		return;
	}

	CLaunchnik * pi = reinterpret_cast<CLaunchnik*>(privateState); //(2)
	pi->RenderBatch(iPropertyDiffs, iDiffCount); //(3)
}


// All displays but the big display, the displays of the names and those of
// the labels are transparent and only take clicks; what lies underneath them
// is drawn by lamps.
void JBox_Export_Draw(const TJBox_DisplayArgs* iArgs) {
	if (iArgs->fDisplayInfo.fID == kDisplayID_BigDisplay) {
		DrawBigDisplay(*iArgs);
	}
	else if (iArgs->fDisplayInfo.fID == kDisplayID_FrontNames) {
		DrawFrontNames(*iArgs);
	}
	else if (iArgs->fDisplayInfo.fID == kDisplayID_BackNames) {
		DrawBackNames(*iArgs);
	}
	else if (iArgs->fDisplayInfo.fID == kDisplayID_OutputLabels) {
		DrawOutputLabels(*iArgs);
	}
	else if (iArgs->fDisplayInfo.fID == kDisplayID_LaunchLabels) {
		DrawLaunchLabels(*iArgs);
	}
	else if (iArgs->fDisplayInfo.fID == kDisplayID_SetupLabels) {
		DrawSetupLabels(*iArgs);
	}
}

void JBox_Export_Gesture(TJBox_GestureArgs* iArgs) {
	// These are only for reading.
	if (iArgs->fDisplayInfo.fID == kDisplayID_BigDisplay
		|| iArgs->fDisplayInfo.fID == kDisplayID_OutputLabels
		|| iArgs->fDisplayInfo.fID == kDisplayID_LaunchLabels
		|| iArgs->fDisplayInfo.fID == kDisplayID_SetupLabels) {
		return;
	}
	if (iArgs->fDisplayInfo.fID == kDisplayID_FrontNames) {
		HandleFrontNamesGesture(*iArgs);
		return;
	}
	if (iArgs->fDisplayInfo.fID == kDisplayID_BackNames) {
		HandleBackNamesGesture(*iArgs);
		return;
	}
	HandlePanelGesture(*iArgs);
	// A click on any button closes the name field (see docs/adr/0015).
	if (iArgs->fCall == kJBox_OnTap && iArgs->fConsumeFlag) {
		CloseNameField(*iArgs);
	}
}

void JBox_Export_DisplaySetup(const TJBox_DisplayArgs* iArgs) {
	SetUpPanelDisplay(*iArgs);
}

void JBox_Export_Notify(TJBox_NotifyArgs* /*iArgs*/) { }
