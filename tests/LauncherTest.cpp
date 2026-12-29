// Command-line tests for the switching rules and the lights. Run with
// tests/run.sh.

#include "../Launcher.h"

#include "Check.h"

#include <cmath>

namespace {

// A step of a unipolar or bipolar value, which is counted in quarter steps.
const int kStep = CLauncher::kQuarterStepCount;

const double kBatch = 20.0; // about one batch at 120 BPM and 44.1 kHz
const long long kBar = CLauncher::kPPQPerCrotchet * 4;
const long long kInterval = kBar * 4;

CLauncher::TTransport Playing(double iPlayPos, int iNumerator = 4, int iDenominator = 4) {
	CLauncher::TTransport transport;
	transport.fPlaying = true;
	transport.fPlayPos = iPlayPos;
	transport.fBatchLength = kBatch;
	transport.fTimeSignatureNumerator = iNumerator;
	transport.fTimeSignatureDenominator = iDenominator;
	return transport;
}

CLauncher::TTransport Stopped(double iPlayPos = 0.0) {
	CLauncher::TTransport transport = Playing(iPlayPos);
	transport.fPlaying = false;
	return transport;
}

// Puts a clip on every launch button, each playing the pattern of its row, so
// that the grid behaves as it did before clips could be set up.
void FillGrid(CLauncher& iLauncher) {
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			iLauncher.SetClipPresent(track, row, true);
		}
	}
}

// Makes a track emit a selection at once, as if the song had been saved with it.
void OpenWith(CLauncher& iLauncher, int iTrack, int iSelection) {
	iLauncher.SetSelection(iTrack, iSelection);
	iLauncher.Open();
}

bool IsLight(const CLauncher::TLight& iLight, CLauncher::EBrightness iBrightness, int iColour) {
	return iLight.fBrightness == iBrightness && iLight.fColour == iColour;
}

bool IsUnlit(const CLauncher::TLight& iLight) {
	return iLight.fBrightness == CLauncher::kUnlit;
}

// Plays batch by batch from iFrom up to (but not including) iTo.
void PlayThrough(CLauncher& iLauncher, double iFrom, double iTo) {
	for (double position = iFrom; position < iTo; position += kBatch) {
		iLauncher.Advance(Playing(position));
	}
}

void TestInitialState() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionStop);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.GetButtonState(track, CLauncher::kSelectionStop) == CLauncher::kActive);
		// With no clips to stop, the stop button is unlit.
		CHECK(launcher.GetStopLight(track) == CLauncher::kUnlit);
		CHECK(launcher.GetFunctionLightFrame(track) == 0);
		CHECK(launcher.GetCVValue(track, 0) == 0.0);
		// A new device has only empty launch buttons.
		for (int row = 1; row <= 8; ++row) {
			CHECK(launcher.GetButtonState(track, row) == CLauncher::kOff);
			CHECK(IsUnlit(launcher.GetLight(track, row)));
			CHECK(launcher.GetLightValue(track, row) == 0);
			CHECK(launcher.GetLightFrame(track, row) == 0);
		}
	}
}

void TestClickWhileStoppedTakesEffectAtOnce() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Stopped());
	launcher.SetSelection(2, 5);
	launcher.Advance(Stopped());
	CHECK(launcher.GetButtonState(2, 5) == CLauncher::kActive);
	CHECK(launcher.GetButtonState(2, CLauncher::kSelectionStop) == CLauncher::kOff);
	CHECK(launcher.GetCVValue(2, 0) == 5.0 / 8.0);
	// Other tracks are untouched.
	CHECK(launcher.GetButtonState(3, CLauncher::kSelectionStop) == CLauncher::kActive);
}

void TestClickWhilePlayingQueuesUntilSwitchPoint() {
	CLauncher launcher;
	FillGrid(launcher);
	PlayThrough(launcher, kBar, kBar + 100);
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(kBar + 100));

	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kQueued);
	// The outgoing button stays active and the CV keeps its value.
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
	CHECK(launcher.GetStopLight(0) == CLauncher::kDim);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);

	// Still queued just before the switch point.
	PlayThrough(launcher, kBar + 120, kInterval - 2 * kBatch);
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kQueued);

	// The batch that reaches the switch point makes the change.
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kActive);
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kOff);
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8.0);
}

void TestStopButtonQueuesLikeALaunchButton() {
	CLauncher launcher;
	FillGrid(launcher);
	OpenWith(launcher, 0, 4);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kQueued);
	CHECK(launcher.GetButtonState(0, 4) == CLauncher::kActive);
	launcher.Advance(Playing(kInterval - 1));
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
	CHECK(launcher.GetButtonState(0, 4) == CLauncher::kOff);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
}

void TestLastClickWins() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(120));
	launcher.SetSelection(0, 5);
	launcher.Advance(Playing(140));
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kOff);
	CHECK(launcher.GetButtonState(0, 5) == CLauncher::kQueued);
	launcher.Advance(Playing(kInterval - 1));
	CHECK(launcher.GetButtonState(0, 5) == CLauncher::kActive);
}

void TestClickingQueuedButtonAgainIsIgnored() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(120));
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(140));
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kQueued);
}

void TestClickingActiveButtonCancelsQueue() {
	CLauncher launcher;
	FillGrid(launcher);
	OpenWith(launcher, 0, 3);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 5);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetButtonState(0, 5) == CLauncher::kQueued);
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(140));
	CHECK(launcher.GetButtonState(0, 5) == CLauncher::kOff);
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kActive);
	launcher.Advance(Playing(kInterval - 1));
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kActive);
}

void TestStoppingTransportPromotesQueued() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100));
	launcher.SetSelection(1, 7);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetButtonState(1, 7) == CLauncher::kQueued);
	launcher.Advance(Stopped(140));
	CHECK(launcher.GetButtonState(1, 7) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(1, 0) == 7.0 / 8.0);
	// Starting again keeps the same scene.
	launcher.Advance(Playing(140));
	CHECK(launcher.GetButtonState(1, 7) == CLauncher::kActive);
}

void TestJumpOverSwitchPointDoesNotFire() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(120));
	// The user drags the song position past the switch point at bar 5.
	launcher.Advance(Playing(kInterval + kBar));
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kQueued);
	// It fires at the next switch point that is played through.
	launcher.Advance(Playing(2 * kInterval - 1));
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
}

void TestLoopWithoutSwitchPointKeepsQueue() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	// Loop over bars 2 and 3, several times round.
	for (int round = 0; round < 3; ++round) {
		PlayThrough(launcher, kBar, 3 * kBar);
	}
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kQueued);
}

void TestSelectionChangeOnSwitchPointIsImmediate() {
	// Automation drawn exactly on a switch point.
	CLauncher launcher;
	FillGrid(launcher);
	PlayThrough(launcher, kInterval - 100, kInterval);
	launcher.SetSelection(0, 6);
	launcher.Advance(Playing(kInterval));
	CHECK(launcher.GetButtonState(0, 6) == CLauncher::kActive);

	// The same change arriving one batch late is still taken at once.
	CLauncher late;
	FillGrid(late);
	PlayThrough(late, kInterval - 100, kInterval + kBatch);
	late.SetSelection(0, 6);
	late.Advance(Playing(kInterval + kBatch));
	CHECK(late.GetButtonState(0, 6) == CLauncher::kActive);

	// Two batches late is an ordinary click and waits for the next switch point.
	CLauncher later;
	FillGrid(later);
	PlayThrough(later, kInterval - 100, kInterval + 2 * kBatch);
	later.SetSelection(0, 6);
	later.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(later.GetButtonState(0, 6) == CLauncher::kQueued);
}

void TestSwitchPointsFollowTimeSignature() {
	const int fourBars = CLauncher::kLengthFourBars;
	CHECK(CLauncher::ComputeSwitchIntervalLength(fourBars, 4, 4) == 16 * CLauncher::kPPQPerCrotchet);
	CHECK(CLauncher::ComputeSwitchIntervalLength(fourBars, 3, 4) == 12 * CLauncher::kPPQPerCrotchet);
	CHECK(CLauncher::ComputeSwitchIntervalLength(fourBars, 6, 8) == 12 * CLauncher::kPPQPerCrotchet);
	CHECK(CLauncher::ComputeSwitchIntervalLength(fourBars, 7, 8) == 14 * CLauncher::kPPQPerCrotchet);

	// In 3/4 the first switch point after the start is twelve crotchets in.
	const long long interval = 12 * CLauncher::kPPQPerCrotchet;
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100, 3, 4));
	launcher.SetSelection(0, 1);
	launcher.Advance(Playing(interval - 100, 3, 4));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kQueued);
	launcher.Advance(Playing(interval - 1, 3, 4));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
}

void TestQueuedButtonFlashesOnTheBeat() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionStop);
	FillGrid(launcher);
	launcher.SetClipColour(0, 3, 4);
	OpenWith(launcher, 1, 2);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 3);
	launcher.SetSelection(1, CLauncher::kSelectionStop);
	const long long quaver = CLauncher::kPPQPerCrotchet / 2;
	const int dimFrame = 1 + 2 * 4;
	const int vibrantFrame = dimFrame + 1;

	// Vibrant for the first quaver of a crotchet, dim for the second.
	launcher.Advance(Playing(CLauncher::kPPQPerCrotchet));
	CHECK(launcher.GetLightFrame(0, 3) == vibrantFrame);
	CHECK(launcher.GetFunctionLightFrame(1) == 2 + 2 * CLauncher::kColourRed);
	launcher.Advance(Playing(CLauncher::kPPQPerCrotchet + quaver - kBatch));
	CHECK(launcher.GetLightFrame(0, 3) == vibrantFrame);
	launcher.Advance(Playing(CLauncher::kPPQPerCrotchet + quaver));
	CHECK(launcher.GetLightFrame(0, 3) == dimFrame);
	CHECK(launcher.GetFunctionLightFrame(1) == 1 + 2 * CLauncher::kColourRed);
	launcher.Advance(Playing(2 * CLauncher::kPPQPerCrotchet));
	CHECK(launcher.GetLightFrame(0, 3) == vibrantFrame);

	// To a control surface the lights are steadily "flashing".
	CHECK(IsLight(launcher.GetLight(0, 3), CLauncher::kFlashing, 4));
	CHECK(launcher.GetStopLight(1) == CLauncher::kFlashing);

	// The active buttons do not flash. Track 2's clips are orange.
	launcher.Advance(Playing(CLauncher::kPPQPerCrotchet + quaver));
	CHECK(launcher.GetFunctionLightFrame(0) == 1 + 2 * CLauncher::kColourRed);
	CHECK(launcher.GetLightFrame(1, 2) == 2 + 2 * 2);
}

void TestOpenMakesSelectionsActive() {
	CLauncher launcher;
	FillGrid(launcher);
	const int selections[CLauncher::kTrackCount] = { 0, 1, 2, 3, 4, 5, 6, 8 };
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		launcher.SetSelection(track, selections[track]);
	}
	launcher.Open();
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.GetButtonState(track, selections[track]) == CLauncher::kActive);
		CHECK(launcher.GetCVValue(track, 0) == selections[track] / 8.0);
	}
}

void TestClipEmitsItsPatternNotItsRow() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 2, true);
	launcher.SetClipPattern(0, 2, 0, 6);
	launcher.SetClipPresent(0, 7, true);
	launcher.SetClipPattern(0, 7, 0, 6);
	launcher.Advance(Stopped());
	launcher.SetSelection(0, 2);
	launcher.Advance(Stopped());
	CHECK(launcher.GetCVValue(0, 0) == 7.0 / 8.0);
	// Two clips of a track may use the same pattern.
	launcher.SetSelection(0, 7);
	launcher.Advance(Stopped());
	CHECK(launcher.GetButtonState(0, 7) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 0) == 7.0 / 8.0);
}

void TestNewClipPlaysThePatternOfItsRow() {
	CLauncher launcher;
	launcher.SetClipPresent(4, 6, true);
	OpenWith(launcher, 4, 6);
	CHECK(launcher.GetCVValue(4, 0) == 6.0 / 8.0);
	// ...and has the colour of its track.
	CHECK(IsLight(launcher.GetLight(4, 6), CLauncher::kVibrant, CLauncher::DefaultColour(4)));
}

void TestSelectingEmptyLaunchButtonStopsTheTrack() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 3, true);
	OpenWith(launcher, 0, 3);
	launcher.Advance(Playing(100));
	// Automation can still point at a launch button that has lost its clip.
	launcher.SetSelection(0, 5);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kQueued);
	CHECK(launcher.GetButtonState(0, 5) == CLauncher::kOff);
	CHECK(IsUnlit(launcher.GetLight(0, 5)));
	launcher.Advance(Playing(kInterval - 1));
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
}

void TestLaunchModeLights() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 1, true);
	launcher.SetClipColour(0, 1, 2);
	launcher.SetClipPresent(0, 2, true);
	launcher.SetClipColour(0, 2, 9);
	launcher.SetClipPresent(0, 3, true);
	launcher.SetClipColour(0, 3, 13);
	OpenWith(launcher, 0, 1);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(120));

	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, 2));
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kFlashing, 9));
	CHECK(IsLight(launcher.GetLight(0, 3), CLauncher::kDim, 13));
	CHECK(IsUnlit(launcher.GetLight(0, 4)));

	// As numbers for control surfaces: dim, vibrant, flashing per colour.
	CHECK(launcher.GetLightValue(0, 1) == 1 + 3 * 2 + 1);
	CHECK(launcher.GetLightValue(0, 2) == 1 + 3 * 9 + 2);
	CHECK(launcher.GetLightValue(0, 3) == 1 + 3 * 13);
	CHECK(launcher.GetLightValue(0, 4) == 0);
	CHECK(launcher.GetLightValue(0, 3) == CLauncher::kLightValueCount - 3);

	// As frames of the film strip: dim, vibrant per colour.
	CHECK(launcher.GetLightFrame(0, 1) == 2 + 2 * 2);
	CHECK(launcher.GetLightFrame(0, 3) == 1 + 2 * 13);
	CHECK(launcher.GetLightFrame(0, 4) == 0);
}

void TestEditingActiveClipWaitsForSwitchPoint() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 1, true);
	OpenWith(launcher, 0, 1);
	launcher.Advance(Playing(100));
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::DefaultColour(0)));
	launcher.SetClipPattern(0, 1, 0, 4);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetCVValue(0, 0) == 1.0 / 8.0);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
	// It flashes while the new pattern waits, as a queued clip would.
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kFlashing, CLauncher::DefaultColour(0)));
	launcher.Advance(Playing(kInterval - 1));
	CHECK(launcher.GetCVValue(0, 0) == 5.0 / 8.0);
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::DefaultColour(0)));

	// Changing it back before the switch point leaves nothing to wait for.
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	launcher.SetClipPattern(0, 1, 0, 6);
	launcher.Advance(Playing(kInterval + 3 * kBatch));
	CHECK(launcher.GetLight(0, 1).fBrightness == CLauncher::kFlashing);
	launcher.SetClipPattern(0, 1, 0, 4);
	launcher.Advance(Playing(kInterval + 4 * kBatch));
	CHECK(launcher.GetLight(0, 1).fBrightness == CLauncher::kVibrant);

	// While the transport is stopped the change is heard at once.
	launcher.Advance(Stopped());
	launcher.SetClipPattern(0, 1, 0, 7);
	launcher.Advance(Stopped());
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8.0);
}

void TestSwitchingActiveClipOffStopsAtOnce() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 1, true);
	launcher.SetClipColour(0, 1, 5);
	OpenWith(launcher, 0, 1);
	launcher.Advance(Playing(100));
	launcher.SetClipPresent(0, 1, false);
	launcher.Advance(Playing(120));

	// It does not wait for the switch point.
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
	CHECK(IsUnlit(launcher.GetLight(0, 1)));
	launcher.Advance(Playing(kInterval - 1));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);

	// The track's selection still names it, so switched on again it is queued,
	// as it was.
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	launcher.SetClipPresent(0, 1, true);
	launcher.Advance(Playing(kInterval + 3 * kBatch));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kQueued);
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kFlashing, 5));
}

void TestStopLights() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionStop);
	launcher.SetClipPresent(0, 1, true);
	launcher.SetClipPresent(1, 1, true);
	OpenWith(launcher, 1, 1);
	launcher.Advance(Playing(100));

	// A track with clips, none playing: dim. One playing: vibrant. No clips: unlit.
	CHECK(launcher.GetStopLight(0) == CLauncher::kDim);
	CHECK(launcher.GetStopLight(1) == CLauncher::kVibrant);
	CHECK(launcher.GetStopLight(2) == CLauncher::kUnlit);
	CHECK(launcher.GetFunctionLightFrame(0) == 1 + 2 * CLauncher::kColourRed);
	CHECK(launcher.GetFunctionLightFrame(1) == 2 + 2 * CLauncher::kColourRed);
	CHECK(launcher.GetFunctionLightFrame(2) == 0);

	// A queued clip does not change the stop button...
	launcher.SetSelection(0, 1);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetStopLight(0) == CLauncher::kDim);
	// ...a queued stop makes it flash...
	launcher.SetSelection(1, CLauncher::kSelectionStop);
	launcher.Advance(Playing(140));
	CHECK(launcher.GetStopLight(1) == CLauncher::kFlashing);
	// ...until the track has stopped.
	launcher.Advance(Playing(kInterval - 1));
	CHECK(launcher.GetStopLight(0) == CLauncher::kVibrant);
	CHECK(launcher.GetStopLight(1) == CLauncher::kDim);

	// Losing its last clip while it plays, a track stops at once, with
	// nothing left to stop.
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	launcher.SetClipPresent(0, 1, false);
	launcher.Advance(Playing(kInterval + 3 * kBatch));
	CHECK(launcher.GetStopLight(0) == CLauncher::kUnlit);
}

void TestDefaultColourFollowsTheTrack() {
	// Red, orange, yellow, green, cyan, blue, purple, pink.
	const int expected[CLauncher::kTrackCount] = { 1, 2, 3, 5, 7, 9, 11, 13 };
	CLauncher launcher;
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(CLauncher::DefaultColour(track) == expected[track]);
		launcher.SetClipPresent(track, 3, true);
		CHECK(IsLight(launcher.GetLight(track, 3), CLauncher::kDim, expected[track]));
	}
}

void TestClipPickingFlashesEveryLaunchButton() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 4, true);
	launcher.SetClipColour(2, 4, 7);
	OpenWith(launcher, 2, 4);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	launcher.Advance(Stopped());

	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			const bool isTheClip = track == 2 && row == 4;
			CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kFlashing, isTheClip ? 7 : CLauncher::kColourWhite));
		}
	}
	// Tracks go on playing and stop buttons go on showing their light.
	CHECK(launcher.GetCVValue(2, 0) == 4.0 / 8.0);
	CHECK(launcher.GetStopLight(2) == CLauncher::kVibrant);
	CHECK(launcher.GetStopLight(3) == CLauncher::kUnlit);
}

void TestFlashingGoesOnWhileStopped() {
	CLauncher launcher;
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	const double batch = CLauncher::kPPQPerCrotchet / 8.0;
	CLauncher::TTransport stopped = Stopped();
	stopped.fBatchLength = batch;

	// Eight batches make a crotchet: four vibrant, four dim, and round again.
	for (int round = 0; round < 2; ++round) {
		for (int i = 0; i < 8; ++i) {
			launcher.Advance(stopped);
			CHECK(launcher.GetLightFrame(0, 1) == (i < 4 ? 2 : 1));
		}
	}
}

void TestClipEditingOfEmptyLaunchButtonShowsOnlyToggle() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetClipPresent(3, 6, false);
	launcher.SetSetup(CLauncher::SetupForClipEditing(3, 6));

	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			const bool isToggle = track == 7 && row == 1;
			if (isToggle) {
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kDim, CLauncher::kColourRed));
			}
			else {
				CHECK(IsUnlit(launcher.GetLight(track, row)));
			}
		}
	}
}

void TestClipEditingShowsColoursAndPatterns() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetClipColour(3, 6, 9);
	launcher.SetClipPattern(3, 6, 0, 2);
	launcher.SetSetup(CLauncher::SetupForClipEditing(3, 6));

	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kVibrant, CLauncher::kColourGreen));

	// Row 1 holds white to turquoise, row 2 cyan to pink, in columns 1 to 7.
	for (int column = 0; column < 7; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 1), CLauncher::kDim, column));
		const int colour = 7 + column;
		CHECK(IsLight(launcher.GetLight(column, 2), colour == 9 ? CLauncher::kVibrant : CLauncher::kDim, colour));
	}
	CHECK(IsUnlit(launcher.GetLight(7, 2)));

	// Row 3 stands for output A, in pattern mode: eight patterns, in orange.
	for (int column = 0; column < 8; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 3), column == 2 ? CLauncher::kVibrant : CLauncher::kDim, CLauncher::kColourOrange));
	}

	// Rows 4 to 8 stand for outputs B to F, in unipolar mode at 0, with the
	// transition off.
	for (int row = 4; row <= 8; ++row) {
		CHECK(IsLight(launcher.GetLight(0, row), CLauncher::kVibrant, CLauncher::kColourCyan));
		for (int column = 1; column < 7; ++column) {
			CHECK(IsUnlit(launcher.GetLight(column, row)));
		}
		CHECK(IsLight(launcher.GetLight(7, row), CLauncher::kDim, CLauncher::kColourRed));
	}
}

void TestPatternsAreOrangeInEveryStep() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetFillInPresent(3, 6, true);
	launcher.SetFillInPattern(3, 6, 0, 4);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(3, 6));
	for (int column = 0; column < 8; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 3), column == 4 ? CLauncher::kVibrant : CLauncher::kDim, CLauncher::kColourOrange));
	}
}

void TestUnipolarValueLightsTheValuesBelowIt() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 3, true);
	launcher.SetClipUnipolar(0, 3, 1, 5 * kStep);
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 3));
	for (int column = 0; column < 5; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 4), CLauncher::kDim, CLauncher::kColourCyan));
	}
	CHECK(IsLight(launcher.GetLight(5, 4), CLauncher::kVibrant, CLauncher::kColourCyan));
	CHECK(IsUnlit(launcher.GetLight(6, 4)));

	// A value raised by quarter steps lights the button of its step.
	launcher.SetClipUnipolar(0, 3, 1, 5 * kStep + 3);
	CHECK(IsLight(launcher.GetLight(4, 4), CLauncher::kDim, CLauncher::kColourCyan));
	CHECK(IsLight(launcher.GetLight(5, 4), CLauncher::kVibrant, CLauncher::kColourCyan));
	CHECK(IsUnlit(launcher.GetLight(6, 4)));
}

void TestBipolarValueLightsTheValuesBackToZero() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 3, true);
	launcher.SetCVMode(0, 2, CLauncher::kCVModeBipolar);
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 3));

	// At 0 only the middle is lit.
	for (int column = 0; column < 7; ++column) {
		if (column == 3) {
			CHECK(IsLight(launcher.GetLight(column, 5), CLauncher::kVibrant, CLauncher::kColourFuchsia));
		}
		else {
			CHECK(IsUnlit(launcher.GetLight(column, 5)));
		}
	}

	launcher.SetClipBipolar(0, 3, 2, 5 * kStep);
	CHECK(IsUnlit(launcher.GetLight(2, 5)));
	CHECK(IsLight(launcher.GetLight(3, 5), CLauncher::kDim, CLauncher::kColourFuchsia));
	CHECK(IsLight(launcher.GetLight(4, 5), CLauncher::kDim, CLauncher::kColourFuchsia));
	CHECK(IsLight(launcher.GetLight(5, 5), CLauncher::kVibrant, CLauncher::kColourFuchsia));
	CHECK(IsUnlit(launcher.GetLight(6, 5)));

	launcher.SetClipBipolar(0, 3, 2, 0);
	CHECK(IsLight(launcher.GetLight(0, 5), CLauncher::kVibrant, CLauncher::kColourFuchsia));
	CHECK(IsLight(launcher.GetLight(1, 5), CLauncher::kDim, CLauncher::kColourFuchsia));
	CHECK(IsLight(launcher.GetLight(2, 5), CLauncher::kDim, CLauncher::kColourFuchsia));
	CHECK(IsLight(launcher.GetLight(3, 5), CLauncher::kDim, CLauncher::kColourFuchsia));
	CHECK(IsUnlit(launcher.GetLight(4, 5)));

	// A value raised by quarter steps lights the button of its step, below 0
	// too, where that is the button further from 0.
	launcher.SetClipBipolar(0, 3, 2, 1 * kStep + 3);
	CHECK(IsUnlit(launcher.GetLight(0, 5)));
	CHECK(IsLight(launcher.GetLight(1, 5), CLauncher::kVibrant, CLauncher::kColourFuchsia));
	CHECK(IsLight(launcher.GetLight(2, 5), CLauncher::kDim, CLauncher::kColourFuchsia));
}

void TestTransitionButtonShowsTheColourOfItsTransition() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 3, true);
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 3));
	const int colours[] = { CLauncher::kColourRed, CLauncher::kColourLime, CLauncher::kColourLightBlue, CLauncher::kColourPurple, CLauncher::kColourPink };
	for (int transition = 0; transition < CLauncher::kTransitionCount; ++transition) {
		launcher.SetClipTransition(0, 3, 3, transition);
		CHECK(IsLight(launcher.GetLight(7, 6), transition == 0 ? CLauncher::kDim : CLauncher::kVibrant, colours[transition]));
	}
	// A CV output in pattern mode has no transition button.
	launcher.SetCVMode(0, 3, CLauncher::kCVModePattern);
	CHECK(IsLight(launcher.GetLight(7, 6), CLauncher::kDim, CLauncher::kColourOrange));
}

void TestEditingFollowsTheCVModesOfThePickedTrack() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 1, true);
	launcher.SetCVMode(2, 1, CLauncher::kCVModePattern);
	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 1));
	CHECK(IsLight(launcher.GetLight(7, 4), CLauncher::kDim, CLauncher::kColourOrange));
	// Another track's CV modes make no difference.
	launcher.SetSetup(CLauncher::SetupForClipEditing(1, 1));
	launcher.SetClipPresent(1, 1, true);
	CHECK(IsLight(launcher.GetLight(7, 4), CLauncher::kDim, CLauncher::kColourRed));
}

void TestLeavingSetupModeShowsTheEditedClip() {
	CLauncher launcher;
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 1));
	launcher.SetClipPresent(0, 1, true);
	launcher.SetClipColour(0, 1, 3);
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	launcher.Advance(Stopped());
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kDim, 3));
}

void TestButtonIndexAndSetupNumbering() {
	CHECK(CLauncher::ButtonIndex(0, 1) == 0);
	CHECK(CLauncher::ButtonIndex(0, 8) == 7);
	CHECK(CLauncher::ButtonIndex(1, 1) == 8);
	CHECK(CLauncher::ButtonIndex(7, 8) == 63);
	CHECK(CLauncher::SetupForClipEditing(0, 1) == 2);
	CHECK(CLauncher::SetupForClipEditing(7, 8) == 65);
	CHECK(CLauncher::SetupForFillInEditing(0, 1) == 66);
	CHECK(CLauncher::SetupForFillInEditing(7, 8) == 129);
	CHECK(CLauncher::SetupForLandingEditing(0, 1) == 130);
	CHECK(CLauncher::SetupForLandingEditing(7, 8) == 193);
	CHECK(CLauncher::SetupForIntroEditing(0, 1) == 194);
	CHECK(CLauncher::SetupForIntroEditing(7, 8) == 257);
	CHECK(CLauncher::SetupForOutroEditing(0, 1) == 258);
	CHECK(CLauncher::SetupForOutroEditing(7, 8) == 321);
	CHECK(CLauncher::kSetupClearMode == 322);

	CHECK(!CLauncher::IsClipEditing(CLauncher::kSetupClipPicking));
	CHECK(CLauncher::IsClipEditing(2));
	CHECK(CLauncher::IsClipEditing(65));
	CHECK(!CLauncher::IsClipEditing(66));
	CHECK(!CLauncher::IsFillInEditing(65));
	CHECK(CLauncher::IsFillInEditing(66));
	CHECK(CLauncher::IsFillInEditing(129));
	CHECK(!CLauncher::IsFillInEditing(130));
	CHECK(!CLauncher::IsLandingEditing(129));
	CHECK(CLauncher::IsLandingEditing(130));
	CHECK(CLauncher::IsLandingEditing(193));
	CHECK(!CLauncher::IsLandingEditing(194));
	CHECK(CLauncher::IsIntroEditing(194));
	CHECK(CLauncher::IsIntroEditing(257));
	CHECK(!CLauncher::IsIntroEditing(258));
	CHECK(CLauncher::IsOutroEditing(258));
	CHECK(CLauncher::IsOutroEditing(321));
	CHECK(!CLauncher::IsOutroEditing(322));
	CHECK(CLauncher::IsSetupMode(321));

	CHECK(CLauncher::PickedButton(CLauncher::kSetupLaunchMode) == -1);
	CHECK(CLauncher::PickedButton(CLauncher::kSetupClipPicking) == -1);
	CHECK(CLauncher::PickedButton(CLauncher::SetupForClipEditing(3, 6)) == CLauncher::ButtonIndex(3, 6));
	CHECK(CLauncher::PickedButton(CLauncher::SetupForFillInEditing(3, 6)) == CLauncher::ButtonIndex(3, 6));
	CHECK(CLauncher::PickedButton(CLauncher::SetupForLandingEditing(3, 6)) == CLauncher::ButtonIndex(3, 6));
	CHECK(CLauncher::PickedButton(CLauncher::SetupForIntroEditing(3, 6)) == CLauncher::ButtonIndex(3, 6));
	CHECK(CLauncher::PickedButton(CLauncher::SetupForOutroEditing(3, 6)) == CLauncher::ButtonIndex(3, 6));
}

void TestOutOfRangeClipSettingsAreIgnored() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 1, true);
	launcher.SetClipColour(0, 1, 14);
	launcher.SetClipPattern(0, 1, 0, 8);
	launcher.SetClipPresent(8, 1, true);
	launcher.SetClipPresent(0, 0, true);
	launcher.SetClipPresent(0, 9, true);
	launcher.SetSetup(CLauncher::kSetupCount);
	OpenWith(launcher, 0, 1);
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::DefaultColour(0)));
	CHECK(launcher.GetCVValue(0, 0) == 1.0 / 8.0);
}

void TestOneActiveAndAtMostOneQueuedPerTrack() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100));
	const int clicks[] = { 3, 5, 0, 5, 8, 8, 1 };
	double position = 120;
	for (int click : clicks) {
		launcher.SetSelection(0, click);
		launcher.Advance(Playing(position));
		position += kBatch;
		int active = 0;
		int queued = 0;
		for (int selection = 0; selection < CLauncher::kSelectionCount; ++selection) {
			const CLauncher::EButtonState state = launcher.GetButtonState(0, selection);
			active += state == CLauncher::kActive ? 1 : 0;
			queued += state == CLauncher::kQueued ? 1 : 0;
		}
		CHECK(active == 1);
		CHECK(queued <= 1);
	}
}

void TestOutOfRangeSelectionIsIgnored() {
	CLauncher launcher;
	launcher.SetSelection(0, 9);
	launcher.SetSelection(8, 1);
	launcher.SetSelection(-1, 1);
	launcher.Advance(Stopped());
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
}

// How many scene buttons the interval meter has lit, checking on the way that
// they are the lowest ones.
int CountLitSceneButtons(const CLauncher& iLauncher) {
	int count = 0;
	bool unlitSeen = false;
	for (int scene = CLauncher::kRowCount; scene >= 1; --scene) {
		if (IsUnlit(iLauncher.GetSceneLight(scene))) {
			unlitSeen = true;
		}
		else {
			CHECK(!unlitSeen);
			++count;
		}
	}
	return count;
}

void TestIntervalMeterFillsFromTheBottom() {
	CLauncher launcher;
	const long long kMinim = CLauncher::kPPQPerCrotchet * 2;

	// One more scene button for every two beats in 4/4.
	for (int segment = 0; segment < 8; ++segment) {
		launcher.Advance(Playing(static_cast<double>(segment * kMinim)));
		CHECK(CountLitSceneButtons(launcher) == segment + 1);
		launcher.Advance(Playing(static_cast<double>((segment + 1) * kMinim - 1)));
		CHECK(CountLitSceneButtons(launcher) == segment + 1);
	}

	// It starts again at the switch point, in every switch interval.
	launcher.Advance(Playing(static_cast<double>(kInterval)));
	CHECK(CountLitSceneButtons(launcher) == 1);
	launcher.Advance(Playing(static_cast<double>(5 * kInterval + 3 * kMinim)));
	CHECK(CountLitSceneButtons(launcher) == 4);
}

void TestIntervalMeterColours() {
	CLauncher launcher;
	launcher.Advance(Playing(static_cast<double>(kInterval - 1)));

	// Scene 8 is the bottom scene button: five green, two yellow, one red, all
	// dim.
	for (int scene = 8; scene >= 4; --scene) {
		CHECK(IsLight(launcher.GetSceneLight(scene), CLauncher::kDim, CLauncher::kColourGreen));
	}
	CHECK(IsLight(launcher.GetSceneLight(3), CLauncher::kDim, CLauncher::kColourYellow));
	CHECK(IsLight(launcher.GetSceneLight(2), CLauncher::kDim, CLauncher::kColourYellow));
	CHECK(IsLight(launcher.GetSceneLight(1), CLauncher::kDim, CLauncher::kColourRed));

	// Encoded like the light of a launch button: dim green, dim yellow, dim red.
	CHECK(launcher.GetSceneLightValue(8) == 1 + 3 * CLauncher::kColourGreen);
	CHECK(launcher.GetSceneLightValue(3) == 1 + 3 * CLauncher::kColourYellow);
	CHECK(launcher.GetSceneLightValue(1) == 1 + 3 * CLauncher::kColourRed);

	// The film strip is laid out like the launch buttons'.
	CHECK(launcher.GetSceneLightFrame(8) == 1 + 2 * CLauncher::kColourGreen);
	CHECK(launcher.GetSceneLightFrame(3) == 1 + 2 * CLauncher::kColourYellow);
	CHECK(launcher.GetSceneLightFrame(1) == 1 + 2 * CLauncher::kColourRed);

	launcher.Advance(Playing(0.0));
	CHECK(launcher.GetSceneLightValue(7) == 0);
	CHECK(launcher.GetSceneLightFrame(7) == 0);
}

void TestIntervalMeterFollowsTheSongPositionWhileStopped() {
	CLauncher launcher;
	const long long kMinim = CLauncher::kPPQPerCrotchet * 2;

	launcher.Advance(Stopped(0.0));
	CHECK(CountLitSceneButtons(launcher) == 1);
	launcher.Advance(Stopped(static_cast<double>(2 * kInterval + 5 * kMinim + 100)));
	CHECK(CountLitSceneButtons(launcher) == 6);
	launcher.Advance(Stopped(static_cast<double>(kMinim)));
	CHECK(CountLitSceneButtons(launcher) == 2);
}

void TestIntervalMeterIsUnlitBeforeTheSongStarts() {
	CLauncher launcher;
	CHECK(CountLitSceneButtons(launcher) == 0);
	launcher.Advance(Playing(-100.0));
	CHECK(CountLitSceneButtons(launcher) == 0);
	launcher.Advance(Stopped(-1.0));
	CHECK(CountLitSceneButtons(launcher) == 0);
}

void TestIntervalMeterDividesAnyTimeSignatureIntoEight() {
	CLauncher launcher;
	// Four bars of 3/4 are twelve crotchets, so a segment is one and a half.
	const long long kSegment = CLauncher::kPPQPerCrotchet * 3 / 2;
	launcher.Advance(Playing(static_cast<double>(kSegment - 1), 3, 4));
	CHECK(CountLitSceneButtons(launcher) == 1);
	launcher.Advance(Playing(static_cast<double>(kSegment), 3, 4));
	CHECK(CountLitSceneButtons(launcher) == 2);
	launcher.Advance(Playing(static_cast<double>(8 * kSegment - 1), 3, 4));
	CHECK(CountLitSceneButtons(launcher) == 8);
	launcher.Advance(Playing(static_cast<double>(8 * kSegment), 3, 4));
	CHECK(CountLitSceneButtons(launcher) == 1);
}

void TestIntervalMeterRunsInClipEditing() {
	CLauncher launcher;
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 1));
	launcher.Advance(Playing(static_cast<double>(2 * kBar)));
	CHECK(CountLitSceneButtons(launcher) == 5);
}

void TestLengthsInFourFour() {
	const long long crotchet = CLauncher::kPPQPerCrotchet;
	const long long expected[CLauncher::kLengthCount] = { 0, crotchet, 2 * crotchet, kBar, 2 * kBar, 4 * kBar, 8 * kBar, 16 * kBar };
	for (int length = 0; length < CLauncher::kLengthCount; ++length) {
		CHECK(CLauncher::ComputeSwitchIntervalLength(length, 4, 4) == expected[length]);
	}
}

void TestBeatAndHalfBarFollowTheTimeSignature() {
	const long long crotchet = CLauncher::kPPQPerCrotchet;
	// In 6/8 a beat is a quaver and half a bar three of them.
	CHECK(CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthBeat, 6, 8) == crotchet / 2);
	CHECK(CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthHalfBar, 6, 8) == 3 * crotchet / 2);
	// In 3/4 half a bar is one and a half crotchets.
	CHECK(CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthBeat, 3, 4) == crotchet);
	CHECK(CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthHalfBar, 3, 4) == 3 * crotchet / 2);
	CHECK(CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthFirstBars, 3, 4) == 3 * crotchet);
	// In any signature a bar is a whole number of beats and two half bars, and
	// each longer length is twice the one before, so all of them line up with
	// the bars. Half a bar need not be a whole number of beats.
	const int signatures[][2] = { { 4, 4 }, { 3, 4 }, { 6, 8 }, { 7, 8 }, { 5, 4 }, { 9, 16 } };
	for (const auto& signature : signatures) {
		const long long beat = CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthBeat, signature[0], signature[1]);
		const long long halfBar = CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthHalfBar, signature[0], signature[1]);
		const long long bar = CLauncher::ComputeSwitchIntervalLength(CLauncher::kLengthFirstBars, signature[0], signature[1]);
		CHECK(beat > 0 && bar == signature[0] * beat);
		CHECK(bar == 2 * halfBar);
		for (int length = CLauncher::kLengthFirstBars + 1; length < CLauncher::kLengthCount; ++length) {
			const long long longer = CLauncher::ComputeSwitchIntervalLength(length, signature[0], signature[1]);
			const long long shorter = CLauncher::ComputeSwitchIntervalLength(length - 1, signature[0], signature[1]);
			CHECK(longer == 2 * shorter);
		}
	}
}

void TestNewDeviceHasFourBars() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 1);
	PlayThrough(launcher, 120, static_cast<double>(kInterval) - 40);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kQueued);
	PlayThrough(launcher, static_cast<double>(kInterval) - 40, static_cast<double>(kInterval) + 40);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
}

void TestShorterLengthSwitchesSooner() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLength(CLauncher::kLengthFirstBars);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 1);
	PlayThrough(launcher, 120, static_cast<double>(kBar) - 40);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kQueued);
	PlayThrough(launcher, static_cast<double>(kBar) - 40, static_cast<double>(kBar) + 40);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
}

void TestImmediateNeverQueues() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLength(CLauncher::kLengthImmediate);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 1);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 0) == 1.0 / 8);
	// There is no interval to measure.
	CHECK(CountLitSceneButtons(launcher) == 0);
}

void TestChangingLengthMovesTheNextSwitchPoint() {
	// From four bars to sixteen in bar 6: the next switch point is bar 17, not 9.
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(static_cast<double>(5 * kBar)));
	launcher.SetSelection(0, 1);
	launcher.SetLength(7);
	PlayThrough(launcher, static_cast<double>(8 * kBar) - 40, static_cast<double>(8 * kBar) + 40);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kQueued);
	PlayThrough(launcher, static_cast<double>(16 * kBar) - 40, static_cast<double>(16 * kBar) + 40);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
}

void TestChangingToImmediateFiresWhatIsQueued() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Playing(100));
	launcher.SetSelection(0, 1);
	launcher.Advance(Playing(120));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kQueued);
	launcher.SetLength(CLauncher::kLengthImmediate);
	launcher.Advance(Playing(140));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
}

void TestIntervalMeterFollowsTheLength() {
	CLauncher launcher;
	// Sixteen bars: a segment is two bars.
	launcher.SetLength(7);
	launcher.Advance(Playing(static_cast<double>(2 * kBar - 1)));
	CHECK(CountLitSceneButtons(launcher) == 1);
	launcher.Advance(Playing(static_cast<double>(2 * kBar)));
	CHECK(CountLitSceneButtons(launcher) == 2);
	// One bar: a segment is a quaver.
	launcher.SetLength(CLauncher::kLengthFirstBars);
	launcher.Advance(Playing(static_cast<double>(3 * kBar + 3 * CLauncher::kPPQPerCrotchet / 2)));
	CHECK(CountLitSceneButtons(launcher) == 4);
	// One beat: a segment is a demisemiquaver.
	launcher.SetLength(CLauncher::kLengthBeat);
	launcher.Advance(Playing(static_cast<double>(CLauncher::kPPQPerCrotchet - 1)));
	CHECK(CountLitSceneButtons(launcher) == 8);
}

void TestClipPickingShowsTheLengthOnTheSceneButtons() {
	CLauncher launcher;
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	launcher.Advance(Playing(static_cast<double>(kBar)));

	// A new device has four bars, the third scene button from the top.
	for (int scene = 1; scene <= 8; ++scene) {
		CHECK(IsLight(launcher.GetSceneLight(scene), CLauncher::kFlashing, scene == 3 ? CLauncher::kColourGreen : CLauncher::kColourWhite));
	}
	// Flashing white is light value 3, flashing green 18.
	CHECK(launcher.GetSceneLightValue(1) == 3);
	CHECK(launcher.GetSceneLightValue(3) == 18);

	// Immediate is the bottom scene button, sixteen bars the top one.
	launcher.SetLength(CLauncher::kLengthImmediate);
	CHECK(IsLight(launcher.GetSceneLight(8), CLauncher::kFlashing, CLauncher::kColourGreen));
	CHECK(IsLight(launcher.GetSceneLight(3), CLauncher::kFlashing, CLauncher::kColourWhite));
	launcher.SetLength(7);
	CHECK(IsLight(launcher.GetSceneLight(1), CLauncher::kFlashing, CLauncher::kColourGreen));
	for (int length = 0; length < CLauncher::kLengthCount; ++length) {
		CHECK(CLauncher::LengthForScene(CLauncher::SceneForLength(length)) == length);
	}
}

void TestSceneButtonsFlashWithTheLaunchButtons() {
	CLauncher launcher;
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	launcher.SetLength(7);

	// Vibrant green and white, then dim.
	launcher.Advance(Playing(100));
	CHECK(launcher.GetSceneLightFrame(1) == 2 + 2 * CLauncher::kColourGreen);
	CHECK(launcher.GetSceneLightFrame(2) == 2 + 2 * CLauncher::kColourWhite);
	CHECK(launcher.GetLightFrame(0, 1) == 2);
	launcher.Advance(Playing(static_cast<double>(CLauncher::kPPQPerCrotchet / 2 + 100)));
	CHECK(launcher.GetSceneLightFrame(1) == 1 + 2 * CLauncher::kColourGreen);
	CHECK(launcher.GetSceneLightFrame(2) == 1 + 2 * CLauncher::kColourWhite);
	CHECK(launcher.GetLightFrame(0, 1) == 1);
}

void TestOutOfRangeLengthIsIgnored() {
	CLauncher launcher;
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	launcher.SetLength(8);
	launcher.SetLength(-1);
	CHECK(IsLight(launcher.GetSceneLight(3), CLauncher::kFlashing, CLauncher::kColourGreen));
}

// Launches a clip on a live track in record mode, which picks it as the
// track's record clip.
void PickRecordClip(CLauncher& ioLauncher, int iTrack, int iRow, int& ioPick) {
	ioLauncher.SetRecordMode(true);
	ioLauncher.SetSelection(iTrack, iRow);
	ioLauncher.SetRelaunchPressed(iTrack, true);
	ioLauncher.SetRelaunchPressed(iTrack, false);
	ioPick = CLauncher::RecordPick(iRow, ioPick);
	ioLauncher.SetRecordPick(iTrack, ioPick);
}

bool IsArmed(const CLauncher& iLauncher, int iTrack) {
	return iLauncher.GetArmedRow(iTrack) > 0 && iLauncher.GetRecordingRow(iTrack) == 0;
}

// Nothing is armed or recording on any track.
bool IsIdle(const CLauncher& iLauncher) {
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		if (iLauncher.GetArmedRow(track) != 0 || iLauncher.GetRecordingRow(track) != 0) {
			return false;
		}
	}
	return true;
}

void TestRecordState() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Stopped());
	// Off, dim white, also while no track is live, and in every mode.
	CHECK(launcher.GetRecordState() == CLauncher::kRecordOff);
	CHECK(IsLight(launcher.GetRecordLight(), CLauncher::kDim, CLauncher::kColourWhite));
	launcher.SetRecordMode(true);
	const int setups[] = { CLauncher::kSetupLaunchMode, CLauncher::kSetupClipPicking, CLauncher::kSetupClearMode, CLauncher::kSetupSourcePicking, CLauncher::kSetupQuantiseMode };
	for (int setup : setups) {
		launcher.SetSetup(setup);
		CHECK(launcher.GetRecordState() == CLauncher::kRecordOn);
		CHECK(IsLight(launcher.GetRecordLight(), CLauncher::kVibrant, CLauncher::kColourRed));
	}
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	// It is suspended while the length is shorter than a bar.
	const int tooShort[] = { CLauncher::kLengthImmediate, CLauncher::kLengthBeat, CLauncher::kLengthHalfBar };
	for (int length : tooShort) {
		launcher.SetLength(length);
		CHECK(launcher.GetRecordState() == CLauncher::kRecordInactive);
		CHECK(IsUnlit(launcher.GetRecordLight()));
	}
	launcher.SetLength(CLauncher::kLengthFirstBars);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordOn);
	launcher.SetRecordMode(false);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordOff);
	// A track that is not live cannot record; a live track can, whatever its
	// output A does.
	launcher.SetCVMode(4, 0, CLauncher::kCVModeUnipolar);
	CHECK(!launcher.CanRecord(4));
	launcher.SetLive(4, true);
	CHECK(launcher.CanRecord(4));

	CHECK(CLauncher::Records(true, CLauncher::kLengthFirstBars, true));
	CHECK(!CLauncher::Records(false, CLauncher::kLengthFirstBars, true));
	CHECK(!CLauncher::Records(true, CLauncher::kLengthHalfBar, true));
	CHECK(!CLauncher::Records(true, CLauncher::kLengthFirstBars, false));
}

void TestRecordPicks() {
	// The row, plus 8 times a count that each pick moves on by one.
	CHECK(CLauncher::RecordPick(3, 0) == 3);
	CHECK(CLauncher::RecordPick(3, 3) == 11);
	CHECK(CLauncher::RecordPick(8, 11) == 24);
	CHECK(CLauncher::RecordPick(1, 24) == 1);
	CHECK(CLauncher::kRecordPickCount == 25);

	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetLive(3, true);
	launcher.Advance(Stopped());
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Stopped());
	CHECK(IsArmed(launcher, 2));
	const int first = pick;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Stopped());
	CHECK(IsArmed(launcher, 2));
	// Undoing a pick calls it off, and picks nothing.
	launcher.SetRecordPick(2, first);
	launcher.Advance(Stopped());
	CHECK(IsIdle(launcher));
	// Values out of range are ignored.
	launcher.SetRecordPick(2, 25);
	launcher.SetRecordPick(2, -1);
	launcher.SetRecordPick(8, 1);
	launcher.Advance(Stopped());
	CHECK(IsIdle(launcher));
	// What the property holds when the realtime code starts picks nothing,
	// and the next pick counts on from it.
	launcher.LoadRecordPick(3, 12);
	launcher.Advance(Stopped());
	CHECK(IsIdle(launcher));
	pick = 12;
	PickRecordClip(launcher, 3, 4, pick);
	launcher.Advance(Stopped());
	CHECK(IsArmed(launcher, 3));
}

void TestAlerts() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.Advance(Stopped());
	CHECK(launcher.GetAlert() == CLauncher::kAlertNone);
	// A refused record with no live track says to make one live.
	const int first = CLauncher::RefusedRecordOf(0);
	CHECK(first == 1 + 649);
	launcher.SetDuplicate(first);
	CHECK(launcher.GetAlert() == CLauncher::kAlertRecordNoLiveTrack);
	// It shows for three seconds, whether or not the song plays.
	launcher.AdvanceAlert(2.9);
	CHECK(launcher.GetAlert() == CLauncher::kAlertRecordNoLiveTrack);
	launcher.AdvanceAlert(0.2);
	CHECK(launcher.GetAlert() == CLauncher::kAlertNone);
	// Pressing again starts the three seconds anew.
	const int second = CLauncher::RefusedRecordOf(first);
	launcher.SetDuplicate(second);
	CHECK(launcher.GetAlert() == CLauncher::kAlertRecordNoLiveTrack);
	launcher.AdvanceAlert(2.0);
	const int third = CLauncher::RefusedRecordOf(second);
	launcher.SetDuplicate(third);
	launcher.AdvanceAlert(2.0);
	CHECK(launcher.GetAlert() == CLauncher::kAlertRecordNoLiveTrack);
	// A refused quantise replaces it.
	const int fourth = CLauncher::RefusedQuantiseOf(third);
	CHECK((fourth - 1) % CLauncher::kDuplicatePairCount == 650);
	launcher.SetDuplicate(fourth);
	CHECK(launcher.GetAlert() == CLauncher::kAlertQuantiseNoLiveTrack);
	launcher.AdvanceAlert(3.0);
	CHECK(launcher.GetAlert() == CLauncher::kAlertNone);
	// Undo takes the count back, which shows nothing; redo shows it again.
	launcher.SetDuplicate(third);
	CHECK(launcher.GetAlert() == CLauncher::kAlertNone);
	launcher.SetDuplicate(fourth);
	CHECK(launcher.GetAlert() == CLauncher::kAlertQuantiseNoLiveTrack);
	// A pick refused for want of a Rec'n'Run pattern says which output to
	// switch.
	const int fifth = CLauncher::RefusedQuantisePatternOf(fourth);
	CHECK((fifth - 1) % CLauncher::kDuplicatePairCount == 1228);
	launcher.SetDuplicate(fifth);
	CHECK(launcher.GetAlert() == CLauncher::kAlertQuantiseNoPattern);
	const int sixth = CLauncher::RefusedClearPatternOf(fifth);
	CHECK((sixth - 1) % CLauncher::kDuplicatePairCount == 1229);
	launcher.SetDuplicate(sixth);
	CHECK(launcher.GetAlert() == CLauncher::kAlertClearNoPattern);
	const int seventh = CLauncher::RefusedDuplicatePatternOf(sixth);
	CHECK((seventh - 1) % CLauncher::kDuplicatePairCount == 1230);
	launcher.SetDuplicate(seventh);
	CHECK(launcher.GetAlert() == CLauncher::kAlertDuplicateNoPattern);
	CHECK(CLauncher::kDuplicatePairCount == 1231);
	// Refused presses send no message to any track.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeDuplicateMessage(track) == 0);
		CHECK(launcher.TakeClearMessage(track) == 0);
		CHECK(launcher.TakeQuantiseMessage(track) == 0);
		CHECK(launcher.TakeUndoMessage(track) == 0);
	}
}

// Record mode changes nothing but the record button and the live buttons.
void TestRecordModeLights() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(3, true);
	OpenWith(launcher, 3, 2);
	launcher.SetFunction(CLauncher::kFunctionLive);
	PlayThrough(launcher, 2 * kBar, 2 * kBar + 100);
	CHECK(IsLight(launcher.GetFunctionLight(3), CLauncher::kVibrant, CLauncher::kColourCyan));
	int lights[CLauncher::kTrackCount][CLauncher::kRowCount];
	int sceneLights[CLauncher::kRowCount];
	bool meterShows = false;
	for (int row = 1; row <= CLauncher::kRowCount; ++row) {
		sceneLights[row - 1] = launcher.GetSceneLightValue(row);
		meterShows = meterShows || sceneLights[row - 1] != 0;
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			lights[track][row - 1] = launcher.GetLightValue(track, row);
		}
	}
	CHECK(meterShows);
	launcher.SetRecordMode(true);
	launcher.Advance(Playing(2 * kBar + 100));
	for (int row = 1; row <= CLauncher::kRowCount; ++row) {
		CHECK(launcher.GetSceneLightValue(row) == sceneLights[row - 1]);
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			CHECK(launcher.GetLightValue(track, row) == lights[track][row - 1]);
		}
	}
	CHECK(launcher.GetModeColour() == CLauncher::kModeWhite);
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsLaunchMode);
	CHECK(IsUnlit(launcher.GetBackButtonLight()));
	// The live buttons of live tracks are vibrant red, the others stay dim cyan.
	CHECK(IsLight(launcher.GetFunctionLight(3), CLauncher::kVibrant, CLauncher::kColourRed));
	CHECK(launcher.GetFunctionLightValue(3) == CLauncher::kFunctionLightRecordMode);
	CHECK(IsLight(launcher.GetFunctionLight(4), CLauncher::kDim, CLauncher::kColourCyan));
	// In any other function the function buttons look as they always do.
	launcher.SetFunction(CLauncher::kFunctionMute);
	CHECK(IsLight(launcher.GetFunctionLight(3), CLauncher::kVibrant, CLauncher::kColourYellow));
	launcher.SetFunction(CLauncher::kFunctionLive);
	// Suspended, nothing shows it.
	launcher.SetLength(CLauncher::kLengthBeat);
	CHECK(IsLight(launcher.GetFunctionLight(3), CLauncher::kVibrant, CLauncher::kColourCyan));
}

// The record button and the live button of the track that records flash
// red; those of other live tracks stay vibrant red.
void TestLightsWhileRecording() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetFunction(CLauncher::kFunctionLive);
	launcher.SetLive(2, true);
	launcher.SetLive(5, true);
	PlayThrough(launcher, kBar, kBar + 100);
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 100));
	// Armed, both stay vibrant red.
	CHECK(launcher.GetRecordState() == CLauncher::kRecordOn);
	CHECK(IsLight(launcher.GetFunctionLight(2), CLauncher::kVibrant, CLauncher::kColourRed));
	PlayThrough(launcher, kBar + 120, kInterval + kBatch / 2);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	CHECK(IsLight(launcher.GetRecordLight(), CLauncher::kFlashing, CLauncher::kColourRed));
	CHECK(IsLight(launcher.GetFunctionLight(2), CLauncher::kFlashing, CLauncher::kColourRed));
	CHECK(launcher.GetFunctionLightValue(2) == CLauncher::kFlashing);
	CHECK(IsLight(launcher.GetFunctionLight(5), CLauncher::kVibrant, CLauncher::kColourRed));
	launcher.SetFunction(CLauncher::kFunctionMute);
	CHECK(launcher.GetFunctionLightValue(2) == CLauncher::kVibrant);
	launcher.SetFunction(CLauncher::kFunctionLive);
	// Record mode switched off meanwhile, the recording still shows.
	launcher.SetRecordMode(false);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	CHECK(IsLight(launcher.GetFunctionLight(2), CLauncher::kFlashing, CLauncher::kColourRed));
	CHECK(IsLight(launcher.GetFunctionLight(5), CLauncher::kVibrant, CLauncher::kColourCyan));
	launcher.SetRecordMode(true);
	PlayThrough(launcher, kInterval + kBatch, 2 * kInterval + kBatch);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordOn);
	CHECK(IsLight(launcher.GetFunctionLight(2), CLauncher::kVibrant, CLauncher::kColourRed));
}

// Control surfaces are told which clip is armed and which is being recorded
// into, on top of the light itself, which stays what it is without that.
void TestRecordLightsForSurfaces() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetFunction(CLauncher::kFunctionStop);
	PlayThrough(launcher, kBar, kBar + 100);
	const int count = CLauncher::kLightValueCount;
	const int colour = CLauncher::DefaultColour(2);
	const int vibrant = 1 + 3 * colour + 1;
	const int flashing = 1 + 3 * colour + 2;
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 100));
	CHECK(launcher.GetLightValue(2, 4) == count + flashing);
	CHECK(launcher.GetLightValue(2, 5) < count);
	CHECK(launcher.GetLightValue(1, 4) < count);
	// In setup mode the lights are about the setup, so nothing is added.
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	launcher.Advance(Playing(kBar + 110));
	CHECK(launcher.GetLightValue(2, 4) == flashing);
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	PlayThrough(launcher, kBar + 120, kInterval + kBatch / 2);
	CHECK(launcher.GetLightValue(2, 4) == 2 * count + vibrant);
	// Picked again, it is armed for the next take while this one runs.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(launcher.GetLightValue(2, 4) / count == CLauncher::kRecordLightArmed);
	// Another clip picked: one is being recorded into, the other is armed.
	PickRecordClip(launcher, 2, 5, pick);
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(launcher.GetLightValue(2, 4) / count == CLauncher::kRecordLightRecording);
	CHECK(launcher.GetLightValue(2, 5) == count + flashing);
	// The takes over, nothing is added any more.
	PlayThrough(launcher, kInterval + 3 * kBatch, 3 * kInterval + kBatch);
	CHECK(launcher.GetLightValue(2, 5) == vibrant);
	CHECK(launcher.GetLightValue(2, 4) < count);
}

// Every live track records on its own, and one undo or bake goes to all
// tracks whose takes started together.
void TestRecordingSeveralTracks() {
	CLauncher launcher;
	FillGrid(launcher);
	const int tracks[] = { 1, 2, 5 };
	for (int track : tracks) {
		launcher.SetLive(track, true);
		launcher.SetCVMode(track, 0, CLauncher::kCVModeRecNRun);
	}
	PlayThrough(launcher, kBar, kBar + 100);
	int pick1 = 0;
	int pick2 = 0;
	int pick5 = 0;
	PickRecordClip(launcher, 1, 3, pick1);
	PickRecordClip(launcher, 2, 4, pick2);
	launcher.Advance(Playing(kBar + 100));
	CHECK(IsArmed(launcher, 1) && IsArmed(launcher, 2) && !IsArmed(launcher, 5));
	PlayThrough(launcher, kBar + 120, kInterval + kBatch / 2);
	CHECK(launcher.GetRecordingRow(1) == 3 && launcher.GetRecordingRow(2) == 4);
	// One track's recording called off leaves the other's.
	launcher.SetLive(1, false);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(launcher.GetRecordingRow(1) == 0 && launcher.GetRecordingRow(2) == 4);
	CHECK(launcher.GetRecordMessage(1) == CLauncher::kRecordMessageStop);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageRecord);
	int duplicate = CLauncher::UndoOf(0);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeUndoMessage(1) == 1 && launcher.TakeUndoMessage(2) == 1 && launcher.TakeUndoMessage(5) == 0);
	duplicate = CLauncher::BakeOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(1) == 3 && launcher.TakeBakeMessage(2) == 4 && launcher.TakeBakeMessage(5) == 0);
	// A track without a Rec'n'Run pattern is left out of a bake.
	launcher.SetCVMode(1, 0, CLauncher::kCVModeUnipolar);
	duplicate = CLauncher::BakeOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(1) == 0 && launcher.TakeBakeMessage(2) == 4);
	CHECK(launcher.GetAlert() == CLauncher::kAlertNone);
	// Another take, started later, is then the only one to undo.
	PickRecordClip(launcher, 5, 2, pick5);
	PlayThrough(launcher, kInterval + 2 * kBatch, 2 * kInterval + kBatch);
	CHECK(launcher.GetRecordingRow(5) == 2 && launcher.GetRecordingRow(2) == 0);
	duplicate = CLauncher::UndoOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeUndoMessage(1) == 0 && launcher.TakeUndoMessage(2) == 0 && launcher.TakeUndoMessage(5) == 1);
}

// A clip picked in the batch after a switch point starts there with the
// others, and is undone with them.
void TestTakesStartedOneBatchApartAreOne() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(1, true);
	launcher.SetLive(2, true);
	PlayThrough(launcher, kBar, kBar + 100);
	int pick1 = 0;
	int pick2 = 0;
	PickRecordClip(launcher, 1, 3, pick1);
	PlayThrough(launcher, kBar + 100, kInterval - kBatch);
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetRecordingRow(1) == 3);
	PickRecordClip(launcher, 2, 4, pick2);
	launcher.Advance(Playing(kInterval + kBatch / 2));
	CHECK(launcher.GetRecordingRow(1) == 3 && launcher.GetRecordingRow(2) == 4);
	launcher.SetDuplicate(CLauncher::UndoOf(0));
	CHECK(launcher.TakeUndoMessage(1) == 1 && launcher.TakeUndoMessage(2) == 1);
}

// A clip launched while its track records, the same one or another, takes
// over at the switch point, without a stop between the takes.
void TestTakesFollowEachOther() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	PlayThrough(launcher, kBar, kBar + 100);
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	PlayThrough(launcher, kBar + 100, kInterval - kBatch);
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.HasTakeStarted(2));
	launcher.Advance(Playing(kInterval + kBatch / 2));
	CHECK(!launcher.HasTakeStarted(2));
	// The same clip again: it goes on recording, and flashes meanwhile.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(launcher.GetRecordingRow(2) == 4 && launcher.GetArmedRow(2) == 4);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageRecord);
	CHECK(launcher.GetLight(2, 4).fBrightness == CLauncher::kFlashing);
	PlayThrough(launcher, kInterval + 3 * kBatch, 2 * kInterval - kBatch);
	launcher.Advance(Playing(2 * kInterval - kBatch / 2));
	CHECK(launcher.HasTakeStarted(2));
	CHECK(launcher.GetRecordingRow(2) == 4 && launcher.GetArmedRow(2) == 0);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageRecord);
	launcher.Advance(Playing(2 * kInterval + kBatch / 2));
	CHECK(!launcher.HasTakeStarted(2) && launcher.GetRecordingRow(2) == 4);
	// Another clip: the first take goes on until the switch point.
	PickRecordClip(launcher, 2, 6, pick);
	launcher.Advance(Playing(2 * kInterval + 2 * kBatch));
	CHECK(launcher.GetRecordingRow(2) == 4 && launcher.GetArmedRow(2) == 6);
	PlayThrough(launcher, 2 * kInterval + 3 * kBatch, 3 * kInterval - kBatch);
	launcher.Advance(Playing(3 * kInterval - kBatch / 2));
	CHECK(launcher.HasTakeStarted(2));
	CHECK(launcher.GetRecordingRow(2) == 6 && launcher.GetArmedRow(2) == 0);
	// Nothing picked, the take ends at the next one.
	PlayThrough(launcher, 3 * kInterval + kBatch, 4 * kInterval + kBatch);
	CHECK(IsIdle(launcher));
	CHECK(launcher.GetButtonState(2, 6) == CLauncher::kActive);
}

// Without a pick, launching a clip records nothing, as when automation plays
// back a selection and a relaunch press.
void TestOnlyAPickRecords() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetRecordMode(true);
	PlayThrough(launcher, kBar, kBar + 100);
	launcher.SetSelection(2, 4);
	launcher.SetRelaunchPressed(2, true);
	PlayThrough(launcher, kBar + 100, kInterval + kBatch);
	CHECK(launcher.GetButtonState(2, 4) == CLauncher::kActive);
	CHECK(IsIdle(launcher));
	// Nor does a pick while record mode is off.
	launcher.SetRecordMode(false);
	launcher.SetSelection(2, 5);
	launcher.SetRecordPick(2, CLauncher::RecordPick(5, 0));
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(IsIdle(launcher));
}

void TestClipRecording() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	PlayThrough(launcher, kBar, kBar + 100);
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 100));
	// Armed: the clip is queued and flashes, the message is armed.
	CHECK(IsArmed(launcher, 2));
	CHECK(launcher.GetArmedRow(2) == 4);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageArmed);
	CHECK(launcher.GetRecordMessage(1) == CLauncher::kRecordMessageStop);
	CHECK(launcher.GetLight(2, 4).fBrightness == CLauncher::kFlashing);
	// Recording starts at the switch point at which the clip becomes active.
	PlayThrough(launcher, kBar + 120, kInterval - kBatch);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageArmed);
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetButtonState(2, 4) == CLauncher::kActive);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageRecord);
	// Not ended by the batch after the switch point.
	launcher.Advance(Playing(kInterval + kBatch / 2));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	CHECK(IsLight(launcher.GetLight(2, 4), CLauncher::kVibrant, CLauncher::DefaultColour(2)));
	// It ends at the next one, and the clip plays on.
	PlayThrough(launcher, kInterval + 2 * kBatch, 2 * kInterval - kBatch);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	launcher.Advance(Playing(2 * kInterval - kBatch / 2));
	CHECK(IsIdle(launcher));
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageStop);
	CHECK(IsIdle(launcher));
	CHECK(launcher.GetButtonState(2, 4) == CLauncher::kActive);
	// The same launch button can be picked again.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(2 * kInterval + kBatch));
	CHECK(IsArmed(launcher, 2));
}

void TestRecordingPickedJustAfterASwitchPoint() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(0, true);
	launcher.SetCVMode(0, 0, CLauncher::kCVModeRecNRun);
	PlayThrough(launcher, kInterval - 3 * kBatch, kInterval + kBatch / 2);
	int pick = 0;
	PickRecordClip(launcher, 0, 2, pick);
	launcher.Advance(Playing(kInterval + kBatch / 2));
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
}

void TestRecordBars() {
	CLauncher launcher;
	CHECK(launcher.GetRecordBars() == 4);
	const int bars[CLauncher::kLengthCount] = { 4, 4, 4, 1, 2, 4, 8, 16 };
	for (int length = 0; length < CLauncher::kLengthCount; ++length) {
		launcher.SetLength(length);
		CHECK(launcher.GetRecordBars() == bars[length]);
	}
}

void TestRecordingCalledOff() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	launcher.SetLive(5, true);
	launcher.SetCVMode(5, 0, CLauncher::kCVModeRecNRun);
	PlayThrough(launcher, kBar, kBar + 100);
	int pick = 0;

	// By the record button.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 100));
	launcher.SetRecordMode(false);
	launcher.Advance(Playing(kBar + 120));
	CHECK(launcher.GetButtonState(2, 4) == CLauncher::kQueued);
	CHECK(IsIdle(launcher));
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageStop);

	// By another clip chosen on the track.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 140));
	launcher.SetSelection(2, 6);
	launcher.Advance(Playing(kBar + 160));
	CHECK(IsIdle(launcher));

	// Not by another track.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 180));
	launcher.SetSelection(5, 6);
	launcher.Advance(Playing(kBar + 200));
	CHECK(IsArmed(launcher, 2));

	// Not by a jump either, while armed.
	launcher.Advance(Playing(3 * kBar));
	CHECK(IsArmed(launcher, 2));

	// By the track ceasing to be live.
	launcher.SetLive(2, false);
	launcher.Advance(Playing(3 * kBar + kBatch));
	CHECK(IsIdle(launcher));
	launcher.SetLive(2, true);

	// Not by its output A leaving Rec'n'Run mode: any live track records.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(3 * kBar + kBatch));
	CHECK(IsArmed(launcher, 2));
	launcher.SetCVMode(2, 0, CLauncher::kCVModePattern);
	launcher.Advance(Playing(3 * kBar + kBatch));
	CHECK(IsArmed(launcher, 2));
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	launcher.SetRecordMode(false);
	launcher.Advance(Playing(3 * kBar + kBatch));
	CHECK(IsIdle(launcher));

	// By the length becoming immediate.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(3 * kBar + 2 * kBatch));
	launcher.SetLength(CLauncher::kLengthImmediate);
	launcher.Advance(Playing(3 * kBar + 3 * kBatch));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordInactive);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageStop);
	// A pick with the length immediate arms nothing.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(3 * kBar + 4 * kBatch));
	CHECK(IsIdle(launcher));
	launcher.SetLength(CLauncher::kDefaultLength);

	// By the length becoming shorter than a bar.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(3 * kBar + 5 * kBatch));
	CHECK(IsArmed(launcher, 2));
	launcher.SetLength(CLauncher::kLengthHalfBar);
	launcher.Advance(Playing(3 * kBar + 6 * kBatch));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordInactive);
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(3 * kBar + 7 * kBatch));
	CHECK(IsIdle(launcher));
	launcher.SetLength(CLauncher::kDefaultLength);

	// By the transport stopping.
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(3 * kBar + 5 * kBatch));
	launcher.Advance(Stopped(3 * kBar + 6 * kBatch));
	CHECK(IsIdle(launcher));

	// A pick on a track that is not live arms nothing.
	launcher.SetLive(5, false);
	PickRecordClip(launcher, 5, 4, pick);
	launcher.Advance(Stopped(3 * kBar + 6 * kBatch));
	CHECK(IsIdle(launcher));
}

void TestRecordingEnded() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	int pick = 0;
	PlayThrough(launcher, kBar, kBar + 100);
	PickRecordClip(launcher, 2, 4, pick);
	PlayThrough(launcher, kBar + 100, kInterval + kBatch);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	// By a jump of the song position.
	launcher.Advance(Playing(3 * kBar));
	CHECK(IsIdle(launcher));

	// Not by the record button: the take goes on to its switch point.
	PickRecordClip(launcher, 2, 4, pick);
	PlayThrough(launcher, 3 * kBar + kBatch, kInterval + kBatch);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	launcher.SetRecordMode(false);
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(launcher.GetRecordingRow(2) == 4);
	PlayThrough(launcher, kInterval + 3 * kBatch, 2 * kInterval + kBatch);
	CHECK(IsIdle(launcher));

	// By the record clip being made empty.
	PickRecordClip(launcher, 2, 4, pick);
	PlayThrough(launcher, 2 * kInterval + 2 * kBatch, 3 * kInterval + kBatch);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	launcher.SetClipPresent(2, 4, false);
	launcher.Advance(Playing(3 * kInterval + kBatch));
	CHECK(IsIdle(launcher));
}

// A loop from one switch point to the next: the song position jumps back just
// as recording starts, and recording goes on until the switch point after.
void TestRecordingGoesOnThroughALoop() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	int pick = 0;
	PlayThrough(launcher, kInterval + kBar, kInterval + kBar + 100);
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kInterval + kBar + 100));
	CHECK(IsArmed(launcher, 2));
	// The batch that reaches the end of the loop, then the one after it wraps.
	launcher.Advance(Playing(2 * kInterval - 10));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	launcher.Advance(Playing(kInterval + 10));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	CHECK(launcher.GetRecordMessage(2) == CLauncher::kRecordMessageRecord);
	// It ends at the next switch point, as the loop wraps round again.
	PlayThrough(launcher, kInterval + 10 + kBatch, 2 * kInterval - 10);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	launcher.Advance(Playing(2 * kInterval - 10));
	CHECK(IsIdle(launcher));

	// A loop whose start is not a switch point ends recording.
	PickRecordClip(launcher, 2, 4, pick);
	PlayThrough(launcher, kInterval + 10, 2 * kInterval - 10);
	launcher.Advance(Playing(2 * kInterval - 10));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	launcher.Advance(Playing(kInterval + kBar + 10));
	CHECK(IsIdle(launcher));

	// So does a jump back to a switch point later on.
	PickRecordClip(launcher, 2, 4, pick);
	PlayThrough(launcher, kInterval + kBar + 10 + kBatch, 2 * kInterval + kBatch);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	launcher.Advance(Playing(kInterval + 10));
	CHECK(IsIdle(launcher));
}

void TestRecordingWhileStopped() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(1, true);
	launcher.SetCVMode(1, 0, CLauncher::kCVModeRecNRun);
	launcher.Advance(Stopped());
	int pick = 0;
	PickRecordClip(launcher, 1, 3, pick);
	launcher.Advance(Stopped());
	// The clip is launched at once, but recording waits for the song.
	CHECK(launcher.GetButtonState(1, 3) == CLauncher::kActive);
	CHECK(IsArmed(launcher, 1));
	CHECK(launcher.GetLight(1, 3).fBrightness == CLauncher::kFlashing);
	launcher.Advance(Stopped());
	CHECK(IsArmed(launcher, 1));
	// Started from a switch point, it records from there.
	launcher.Advance(Playing(0.0));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
}

void TestPickingTheActiveClipRelaunchesIt() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLandingPresent(2, 4, true);
	launcher.SetLive(2, true);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	OpenWith(launcher, 2, 4);
	PlayThrough(launcher, kBar, kBar + 100);
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 100));
	CHECK(launcher.IsRelaunched(2));
	PlayThrough(launcher, kBar + 120, kInterval + kBatch);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	CHECK(launcher.PlaysLanding(2));
}

} // namespace

void TestModeColourFollowsTheSetupStep() {
	CLauncher launcher;
	CHECK(launcher.GetModeColour() == CLauncher::kModeWhite);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(launcher.GetModeColour() == CLauncher::kModeGreen);
	launcher.SetSetup(CLauncher::SetupForClipEditing(3, 5));
	CHECK(launcher.GetModeColour() == CLauncher::kModeYellow);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(3, 5));
	CHECK(launcher.GetModeColour() == CLauncher::kModeOrange);
	launcher.SetSetup(CLauncher::SetupForLandingEditing(3, 5));
	CHECK(launcher.GetModeColour() == CLauncher::kModeBlue);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(3, 5));
	CHECK(launcher.GetModeColour() == CLauncher::kModePink);
	launcher.SetSetup(CLauncher::SetupForOutroEditing(3, 5));
	CHECK(launcher.GetModeColour() == CLauncher::kModeTurquoise);
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(launcher.GetModeColour() == CLauncher::kModeRed);
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	CHECK(launcher.GetModeColour() == CLauncher::kModeWhite);
}

// The logo's film strip holds one frame for each colour.
void TestLogoShowsTheModeColour() {
	CLauncher launcher;
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourWhite);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourGreen);
	launcher.SetSetup(CLauncher::SetupForClipEditing(3, 5));
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourYellow);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(3, 5));
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourOrange);
	launcher.SetSetup(CLauncher::SetupForLandingEditing(3, 5));
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourBlue);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(3, 5));
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourPink);
	launcher.SetSetup(CLauncher::SetupForOutroEditing(3, 5));
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourTurquoise);
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourRed);
	launcher.SetSetup(CLauncher::kSetupSourcePicking);
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourFuchsia);
}

// Frames of the launch labels' film strip: unlit, SET/CLEAR lit, all lit.
void TestLaunchLabelsAreLitOnlyInClipEditing() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 4, true);
	// In launch mode they show the default quantisation, which a new device
	// has ON with the 1/16 grid.
	CHECK(launcher.GetLaunchLabelsFrame() == CLauncher::kLaunchLabelsQuantised + 1);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(launcher.GetLaunchLabelsFrame() == 0);

	// The labels of colours and patterns stay unlit while the picked launch
	// button is empty, as do their lights.
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 1));
	CHECK(launcher.GetLaunchLabelsFrame() == 1);
	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 4));
	CHECK(launcher.GetLaunchLabelsFrame() == 2);
	launcher.SetClipPresent(2, 4, false);
	CHECK(launcher.GetLaunchLabelsFrame() == 1);

	// In fill-in editing they are red: SET/CLEAR alone until there is a
	// fill-in.
	launcher.SetClipPresent(2, 4, true);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(2, 4));
	CHECK(launcher.GetLaunchLabelsFrame() == 3);
	launcher.SetFillInPresent(2, 4, true);
	CHECK(launcher.GetLaunchLabelsFrame() == 4);

	// In landing editing they are blue, likewise.
	launcher.SetSetup(CLauncher::SetupForLandingEditing(2, 4));
	CHECK(launcher.GetLaunchLabelsFrame() == 5);
	launcher.SetLandingPresent(2, 4, true);
	CHECK(launcher.GetLaunchLabelsFrame() == 6);

	// In intro editing they are pink, in outro editing turquoise.
	launcher.SetSetup(CLauncher::SetupForIntroEditing(2, 4));
	CHECK(launcher.GetLaunchLabelsFrame() == 7);
	launcher.SetIntroPresent(2, 4, true);
	CHECK(launcher.GetLaunchLabelsFrame() == 8);
	launcher.SetSetup(CLauncher::SetupForOutroEditing(2, 4));
	CHECK(launcher.GetLaunchLabelsFrame() == 9);
	launcher.SetOutroPresent(2, 4, true);
	CHECK(launcher.GetLaunchLabelsFrame() == 10);
}

void TestBackButtonShowsTheStepItGoesBackFrom() {
	CLauncher launcher;
	CHECK(IsUnlit(launcher.GetBackButtonLight()));
	CHECK(launcher.GetBackButtonFrame() == 0);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourWhite));
	CHECK(launcher.GetBackButtonFrame() == 2 + 2 * CLauncher::kColourWhite);
	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 4));
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(launcher.GetBackButtonFrame() == 2 + 2 * CLauncher::kColourGreen);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(2, 4));
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourYellow));
	launcher.SetSetup(CLauncher::SetupForLandingEditing(2, 4));
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourOrange));
	launcher.SetSetup(CLauncher::SetupForIntroEditing(2, 4));
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourBlue));
	launcher.SetSetup(CLauncher::SetupForOutroEditing(2, 4));
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourPink));
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	CHECK(IsUnlit(launcher.GetBackButtonLight()));
	// In clear mode it goes back to launch mode, as in clip picking.
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourWhite));
}

// Frames of the SETUP caption's film strip: white, dark grey, then green,
// yellow, orange and blue.
void TestSetupButtonShowsTheStepOfSetupMode() {
	CLauncher launcher;
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kDim, CLauncher::kColourWhite));
	CHECK(launcher.GetSetupLightFrame() == 1 + 2 * CLauncher::kColourWhite);
	CHECK(launcher.GetSetupCaptionFrame() == 0);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(launcher.GetSetupLightFrame() == 2 + 2 * CLauncher::kColourGreen);
	CHECK(launcher.GetSetupCaptionFrame() == 2);
	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 4));
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kVibrant, CLauncher::kColourYellow));
	CHECK(launcher.GetSetupCaptionFrame() == 3);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(2, 4));
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(launcher.GetSetupCaptionFrame() == 4);
	launcher.SetSetup(CLauncher::SetupForLandingEditing(2, 4));
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kVibrant, CLauncher::kColourBlue));
	CHECK(launcher.GetSetupCaptionFrame() == 5);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(2, 4));
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kVibrant, CLauncher::kColourPink));
	CHECK(launcher.GetSetupCaptionFrame() == 6);
	launcher.SetSetup(CLauncher::SetupForOutroEditing(2, 4));
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kVibrant, CLauncher::kColourTurquoise));
	CHECK(launcher.GetSetupCaptionFrame() == 7);

	// Dark in clear mode and duplicate mode, where it does nothing.
	const int steps[] = { CLauncher::kSetupClearMode, CLauncher::kSetupSourcePicking, CLauncher::SetupForClipDestinationPicking(2, 4), CLauncher::SetupForSceneDestinationPicking(4) };
	for (int step : steps) {
		launcher.SetSetup(step);
		CHECK(IsUnlit(launcher.GetSetupLight()));
		CHECK(launcher.GetSetupLightFrame() == 0);
		CHECK(launcher.GetSetupCaptionFrame() == 1);
	}
}

// Frames of the back labels' film strip: all unlit, then LAUNCH, PICK CLIP,
// EDIT CLIP, SET FILL-IN, SET LANDING or SET INTRO lit.
void TestBackLabelHasTheColourOfTheBackButton() {
	CLauncher launcher;
	CHECK(launcher.GetBackLabelFrame() == 0);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(launcher.GetBackLabelFrame() == 1);
	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 4));
	CHECK(launcher.GetBackLabelFrame() == 2);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(2, 4));
	CHECK(launcher.GetBackLabelFrame() == 3);
	launcher.SetSetup(CLauncher::SetupForLandingEditing(2, 4));
	CHECK(launcher.GetBackLabelFrame() == 4);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(2, 4));
	CHECK(launcher.GetBackLabelFrame() == 5);
	launcher.SetSetup(CLauncher::SetupForOutroEditing(2, 4));
	CHECK(launcher.GetBackLabelFrame() == 6);
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	CHECK(launcher.GetBackLabelFrame() == 0);
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(launcher.GetBackLabelFrame() == 1);
}

// Frames of the scene labels' film strip: unlit, white, green.
void TestSceneLabelsShowTheLength() {
	CLauncher launcher;

	// In launch mode only the label of the current length is lit, in white; a
	// new device has four bars, the third scene button from the top.
	for (int scene = 1; scene <= 8; ++scene) {
		CHECK(launcher.GetSceneLabelFrame(scene) == (scene == 3 ? 1 : 0));
	}
	launcher.SetLength(CLauncher::kLengthImmediate);
	CHECK(launcher.GetSceneLabelFrame(8) == 1);
	CHECK(launcher.GetSceneLabelFrame(3) == 0);

	// In clip picking every label is lit in green, the current length included.
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	for (int scene = 1; scene <= 8; ++scene) {
		CHECK(launcher.GetSceneLabelFrame(scene) == 2);
	}

	// In clip editing it is as in launch mode.
	launcher.SetSetup(CLauncher::SetupForClipEditing(7, 8));
	for (int scene = 1; scene <= 8; ++scene) {
		CHECK(launcher.GetSceneLabelFrame(scene) == (scene == 8 ? 1 : 0));
	}
	CHECK(launcher.GetSceneLabelFrame(0) == 0);
	CHECK(launcher.GetSceneLabelFrame(9) == 0);
}

// Track 0 plays the clip in row 1, pattern 3, which holds a fill-in with
// pattern 6 in cyan; track 1 plays a clip without a fill-in; track 2 is stopped.
void SetUpFillIns(CLauncher& iLauncher) {
	iLauncher.SetClipPresent(0, 1, true);
	iLauncher.SetClipPattern(0, 1, 0, 2);
	iLauncher.SetFillInPresent(0, 1, true);
	iLauncher.SetFillInPattern(0, 1, 0, 5);
	iLauncher.SetFillInColour(0, 1, 7);
	iLauncher.SetClipPresent(1, 1, true);
	iLauncher.SetClipPattern(1, 1, 0, 0);
	iLauncher.SetClipPresent(2, 1, true);
	iLauncher.SetSelection(0, 1);
	iLauncher.SetSelection(1, 1);
	iLauncher.Open();
}

void Press(CLauncher& iLauncher) {
	iLauncher.SetFillInPressed(true);
	iLauncher.SetFillInPressed(false);
}

void TestNewFillInHasThePatternOfItsClipInWhite() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(3, 6));
	launcher.SetFillInPresent(3, 6, true);
	// The pattern of a new clip in row 6 is 6.
	CHECK(IsLight(launcher.GetLight(5, 3), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::kColourWhite));
}

void TestFillInPlaysUntilTheNextSwitchPoint() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	PlayThrough(launcher, 0.0, kBar);
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
	CHECK(!launcher.IsFillInPlaying());

	Press(launcher);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsFillInPlaying());
	// It takes effect at once, not at the switch point.
	CHECK(launcher.GetCVValue(0, 0) == 6.0 / 8);
	// A track whose active clip has no fill-in, and a stopped track, go on as
	// before.
	CHECK(launcher.GetCVValue(1, 0) == 1.0 / 8);
	CHECK(launcher.GetCVValue(2, 0) == 0.0);

	PlayThrough(launcher, kBar + kBatch, kInterval);
	CHECK(launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 6.0 / 8);

	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(!launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
}

// A clip, fill-in, landing, intro or outro with no pattern on a CV output
// emits 0 there, as if the track were stopped.
void TestNoPatternEmitsZero() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	PlayThrough(launcher, 0.0, kBar);
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);

	// A change of the active clip waits for the switch point, flashing.
	launcher.SetClipPattern(0, 1, 0, CLauncher::kNoPattern);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
	CHECK(launcher.GetLight(0, 1).fBrightness == CLauncher::kFlashing);
	PlayThrough(launcher, kBar + 2 * kBatch, kInterval + 2 * kBatch);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetLight(0, 1).fBrightness == CLauncher::kVibrant);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 0);

	// The fill-in has a pattern while the clip has none.
	Press(launcher);
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 6.0 / 8);
	// And none while it plays: at once.
	launcher.SetFillInPattern(0, 1, 0, CLauncher::kNoPattern);
	launcher.Advance(Playing(kInterval + 3 * kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);

	// In editing, all eight buttons of the output are dim.
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 1));
	for (int column = 0; column < 8; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 3), CLauncher::kDim, CLauncher::kColourOrange));
	}
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 0);
	CHECK(launcher.GetValueTable(0).fColumns[1].fValue == 0);
}

void TestFillInGivesWayToWhatIsQueued() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetClipPresent(0, 2, true);
	launcher.SetClipPattern(0, 2, 0, 7);
	PlayThrough(launcher, 0.0, kBar);

	Press(launcher);
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	// The queued clip waits for the switch point; the fill-in plays meanwhile.
	CHECK(launcher.GetCVValue(0, 0) == 6.0 / 8);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kQueued);

	PlayThrough(launcher, kBar + kBatch, kInterval + kBatch);
	CHECK(!launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
}

void TestFillInDoesNotEndOneBatchAfterAPress() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	// A press in the batch after a switch point fills in the whole interval,
	// even though a selection made then still counts as landing on the switch
	// point.
	PlayThrough(launcher, kInterval - kBatch, kInterval + kBatch);
	Press(launcher);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(launcher.IsFillInPlaying());
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(launcher.IsFillInPlaying());
}

void TestPressingDuringAFillInDoesNothing() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	Press(launcher);
	launcher.Advance(Playing(kBar));
	Press(launcher);
	PlayThrough(launcher, kBar + kBatch, kInterval + kBatch);
	// It neither cancels the fill-in nor makes another follow it.
	CHECK(!launcher.IsFillInPlaying());
}

void TestHoldingTheButtonTriggersOnlyOnce() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetFillInPressed(true);
	launcher.Advance(Playing(kBar));
	PlayThrough(launcher, kBar + kBatch, kInterval + kBatch);
	CHECK(!launcher.IsFillInPlaying());
	// The same value again is no press.
	launcher.SetFillInPressed(true);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(!launcher.IsFillInPlaying());
}

// Letting go of the button while the fill-in it triggered plays does
// nothing, since a press does nothing then.
void TestLettingGoWhileTheFillInPlaysDoesNothing() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetFillInPressed(true);
	launcher.Advance(Playing(kBar));
	launcher.SetFillInPressed(false);
	PlayThrough(launcher, kBar + kBatch, kInterval + kBatch);
	CHECK(!launcher.IsFillInPlaying());
}

// A computer key or a Remote Override that toggles the property, rather than
// holding it down and letting it go, triggers a fill-in with every press.
void TestEveryChangeOfTheButtonIsAPress() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetFillInPressed(true);
	launcher.Advance(Playing(kBar));
	PlayThrough(launcher, kBar + kBatch, kInterval + kBatch);
	CHECK(!launcher.IsFillInPlaying());
	launcher.SetFillInPressed(false);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(launcher.IsFillInPlaying());
	PlayThrough(launcher, kInterval + 2 * kBatch, 2 * kInterval + kBatch);
	CHECK(!launcher.IsFillInPlaying());
	launcher.SetFillInPressed(true);
	launcher.Advance(Playing(2 * kInterval + kBatch));
	CHECK(launcher.IsFillInPlaying());
}

void TestNoFillInWithTheLengthImmediate() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetLength(CLauncher::kLengthImmediate);
	Press(launcher);
	launcher.Advance(Playing(kBar));
	CHECK(!launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);

	// Changing to immediate ends a fill-in, as there is no switch point left to
	// end at.
	launcher.SetLength(CLauncher::kDefaultLength);
	Press(launcher);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.IsFillInPlaying());
	launcher.SetLength(CLauncher::kLengthImmediate);
	launcher.Advance(Playing(kBar + 2 * kBatch));
	CHECK(!launcher.IsFillInPlaying());
}

void TestFillInWaitsWhileTheTransportIsStopped() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	Press(launcher);
	launcher.Advance(Stopped(kBar));
	CHECK(launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 6.0 / 8);
	for (int batch = 0; batch < 1000; ++batch) {
		launcher.Advance(Stopped(kBar));
	}
	CHECK(launcher.IsFillInPlaying());
	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(!launcher.IsFillInPlaying());
}

void TestChangesToTheFillInTakeEffectAtOnce() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	Press(launcher);
	launcher.Advance(Playing(kBar));
	launcher.SetFillInPattern(0, 1, 0, 1);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);

	// Track 1 gets a fill-in while one is playing, and plays it straight away.
	launcher.SetFillInPresent(1, 1, true);
	launcher.SetFillInPattern(1, 1, 0, 4);
	launcher.Advance(Playing(kBar + 2 * kBatch));
	CHECK(launcher.GetCVValue(1, 0) == 5.0 / 8);

	launcher.SetFillInPresent(0, 1, false);
	launcher.Advance(Playing(kBar + 3 * kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
}

void TestEmptyLaunchButtonHasNoFillInToPlay() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	PlayThrough(launcher, 0.0, kBar);
	// Switching the active clip off stops the track at once, so it has no
	// fill-in to play.
	launcher.SetClipPresent(0, 1, false);
	Press(launcher);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
}

void TestFillInLights() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	PlayThrough(launcher, 0.0, kBar);
	CHECK(IsLight(launcher.GetFillInLight(), CLauncher::kDim, CLauncher::kColourWhite));
	CHECK(launcher.GetFillInLightValue() == 1);
	CHECK(launcher.GetFillInLightFrame() == 1 + 2 * CLauncher::kColourWhite);
	CHECK(launcher.GetFillInLabelFrame() == 0);
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::DefaultColour(0)));

	Press(launcher);
	launcher.Advance(Playing(kBar));
	CHECK(IsLight(launcher.GetFillInLight(), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(launcher.GetFillInLightValue() == 8);
	CHECK(launcher.GetFillInLightFrame() == 2 + 2 * CLauncher::kColourOrange);
	CHECK(launcher.GetFillInLabelFrame() == 1);
	// The launch button of a track that plays its fill-in flashes in the
	// fill-in's colour; the others are as they were.
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kFlashing, 7));
	CHECK(IsLight(launcher.GetLight(1, 1), CLauncher::kVibrant, CLauncher::DefaultColour(1)));
	CHECK(IsLight(launcher.GetLight(2, 1), CLauncher::kDim, CLauncher::DefaultColour(2)));

	// The button is orange whether or not any track has a fill-in, and in
	// every mode.
	launcher.SetFillInPresent(0, 1, false);
	launcher.SetSetup(CLauncher::SetupForClipEditing(4, 4));
	CHECK(IsLight(launcher.GetFillInLight(), CLauncher::kVibrant, CLauncher::kColourOrange));
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(IsLight(launcher.GetFillInLight(), CLauncher::kVibrant, CLauncher::kColourOrange));

	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(IsLight(launcher.GetFillInLight(), CLauncher::kDim, CLauncher::kColourWhite));
	CHECK(launcher.GetFillInLabelFrame() == 0);
}

void TestForwardButtonIsLitWhileItLeadsSomewhere() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 4, true);
	CHECK(IsUnlit(launcher.GetForwardLight()));
	CHECK(launcher.GetForwardLightValue() == 0);
	CHECK(launcher.GetForwardLightFrame() == 0);
	CHECK(launcher.GetForwardLabelFrame() == 0);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(IsUnlit(launcher.GetForwardLight()));
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 1));
	CHECK(IsUnlit(launcher.GetForwardLight()));

	// Orange towards fill-in editing.
	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 4));
	CHECK(IsLight(launcher.GetForwardLight(), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(launcher.GetForwardLightValue() == 8);
	CHECK(launcher.GetForwardLightFrame() == 2 + 2 * CLauncher::kColourOrange);
	CHECK(launcher.GetForwardLabelFrame() == 1);

	// Blue towards landing editing, whether or not there is a fill-in.
	launcher.SetSetup(CLauncher::SetupForFillInEditing(2, 4));
	CHECK(IsLight(launcher.GetForwardLight(), CLauncher::kVibrant, CLauncher::kColourBlue));
	CHECK(launcher.GetForwardLightValue() == 29);
	CHECK(launcher.GetForwardLightFrame() == 2 + 2 * CLauncher::kColourBlue);
	CHECK(launcher.GetForwardLabelFrame() == 2);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(0, 1));
	CHECK(IsUnlit(launcher.GetForwardLight()));

	// Pink towards intro editing, turquoise towards outro editing.
	launcher.SetSetup(CLauncher::SetupForLandingEditing(2, 4));
	CHECK(IsLight(launcher.GetForwardLight(), CLauncher::kVibrant, CLauncher::kColourPink));
	CHECK(launcher.GetForwardLightValue() == 41);
	CHECK(launcher.GetForwardLabelFrame() == 3);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(2, 4));
	CHECK(IsLight(launcher.GetForwardLight(), CLauncher::kVibrant, CLauncher::kColourTurquoise));
	CHECK(launcher.GetForwardLightValue() == 20);
	CHECK(launcher.GetForwardLabelFrame() == 4);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(0, 1));
	CHECK(IsUnlit(launcher.GetForwardLight()));

	// Outro editing is the last step.
	launcher.SetSetup(CLauncher::SetupForOutroEditing(2, 4));
	CHECK(IsUnlit(launcher.GetForwardLight()));
	CHECK(launcher.GetForwardLabelFrame() == 0);

	// Clear mode has no steps.
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(IsUnlit(launcher.GetForwardLight()));
}

void TestClearModeLightsWhatThereIsToClear() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 4, true);
	launcher.SetClipColour(2, 4, CLauncher::kColourBlue);
	launcher.SetClipPresent(5, 4, true);
	launcher.SetClipPresent(0, 7, true);
	launcher.SetSelection(2, 4);
	launcher.Open();
	launcher.SetSetup(CLauncher::kSetupClearMode);
	launcher.Advance(Playing(100));

	// Launch buttons that hold a clip flash in its colour, whatever their
	// state, so that the user can tell them apart; empty ones are unlit.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			const bool holdsClip = (track == 2 && row == 4) || (track == 5 && row == 4) || (track == 0 && row == 7);
			if (holdsClip) {
				const int colour = track == 2 ? CLauncher::kColourBlue : CLauncher::DefaultColour(track);
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kFlashing, colour));
			}
			else {
				CHECK(IsUnlit(launcher.GetLight(track, row)));
			}
		}
	}
	// The scene buttons of scenes that hold a clip flash red, the mode colour,
	// instead of the interval meter.
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		if (scene == 4 || scene == 7) {
			CHECK(IsLight(launcher.GetSceneLight(scene), CLauncher::kFlashing, CLauncher::kColourRed));
		}
		else {
			CHECK(IsUnlit(launcher.GetSceneLight(scene)));
		}
	}
	// Flashing blue is light value 3 * 9 + 3, flashing red 3 * 1 + 3; the
	// film strips show the vibrant frames in the first quaver of a beat.
	CHECK(launcher.GetLightValue(2, 4) == 30);
	CHECK(launcher.GetSceneLightValue(4) == 6);
	CHECK(launcher.GetLightFrame(2, 4) == 20);
	CHECK(launcher.GetSceneLightFrame(4) == 2 + 2 * CLauncher::kColourRed);

	// The labels of the setup steps stay unlit, and the scene labels are as in
	// launch mode.
	CHECK(launcher.GetLaunchLabelsFrame() == 0);
	CHECK(launcher.GetTransitionDiagramsFrame() == 0);
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		CHECK(launcher.GetOutputLabelsFrame(output) == 0);
	}
	CHECK(launcher.GetSceneLabelFrame(3) == 1);
	CHECK(launcher.GetSceneLabelFrame(4) == 0);
}

void TestClearModeLetsTracksPlayOn() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 4, true);
	launcher.SetClipPresent(3, 1, true);
	launcher.SetSelection(2, 4);
	launcher.SetSelection(3, 1);
	launcher.Open();
	launcher.SetSetup(CLauncher::kSetupClearMode);
	PlayThrough(launcher, 0.0, kBar);
	CHECK(launcher.GetButtonState(2, 4) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(2, 0) == 4.0 / 8);
	CHECK(launcher.GetButtonState(3, 1) == CLauncher::kActive);
}

// Track 1 plays a clip in row 2 with output A in pattern mode, B unipolar at
// 100 and C bipolar at +100.
void SetUpClipToClear(CLauncher& iLauncher) {
	iLauncher.SetClipPresent(0, 2, true);
	iLauncher.SetCVMode(0, 2, CLauncher::kCVModeBipolar);
	iLauncher.SetClipUnipolar(0, 2, 1, (CLauncher::kValueCount - 1) * kStep);
	iLauncher.SetClipBipolar(0, 2, 2, (CLauncher::kValueCount - 1) * kStep);
	iLauncher.SetSelection(0, 2);
	iLauncher.Open();
}

void CheckClearedAtOnce(CLauncher& iLauncher) {
	CHECK(iLauncher.GetButtonState(0, 2) == CLauncher::kOff);
	CHECK(IsUnlit(iLauncher.GetLight(0, 2)));
	CHECK(iLauncher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		CHECK(iLauncher.GetCVValue(0, output) == 0.0);
	}
}

// Emptying the active launch button stops its track at once, with 0 on
// every CV output, not at the next switch point.
void TestClearingThePlayingClipStopsAtOnce() {
	CLauncher launcher;
	SetUpClipToClear(launcher);
	PlayThrough(launcher, 0.0, kBar);
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);
	CHECK(launcher.GetCVValue(0, 1) == 1.0);
	CHECK(launcher.GetCVValue(0, 2) == 1.0);

	launcher.SetClipPresent(0, 2, false);
	CheckClearedAtOnce(launcher);
	PlayThrough(launcher, kBar, kBar + 4 * kBatch);
	CheckClearedAtOnce(launcher);
	// It stays stopped past the switch point.
	PlayThrough(launcher, kBar + 4 * kBatch, kInterval + kBatch);
	CheckClearedAtOnce(launcher);
}

void TestClearingThePlayingClipWhileStoppedEmitsZero() {
	CLauncher launcher;
	SetUpClipToClear(launcher);
	launcher.Advance(Stopped(kBar));
	launcher.SetClipPresent(0, 2, false);
	launcher.Advance(Stopped(kBar));
	CheckClearedAtOnce(launcher);
}

void TestClearingTheClipThatFillsInStopsAtOnce() {
	CLauncher launcher;
	SetUpClipToClear(launcher);
	launcher.SetFillInPresent(0, 2, true);
	launcher.SetFillInPattern(0, 2, 0, 6);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetFillInPressed(true);
	PlayThrough(launcher, kBar, kBar + kBatch);
	CHECK(launcher.GetCVValue(0, 0) == 7.0 / 8);

	launcher.SetClipPresent(0, 2, false);
	CheckClearedAtOnce(launcher);
	PlayThrough(launcher, kBar + kBatch, kBar + 4 * kBatch);
	CheckClearedAtOnce(launcher);
}

void TestClearingTheClipThatLandsStopsAtOnce() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 2, true);
	launcher.SetLandingPresent(0, 2, true);
	launcher.SetLandingPattern(0, 2, 0, 6);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetSelection(0, 2);
	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, 0) == 7.0 / 8);

	launcher.SetClipPresent(0, 2, false);
	CHECK(!launcher.PlaysLanding(0));
	CheckClearedAtOnce(launcher);
	PlayThrough(launcher, kInterval + kBatch, kInterval + 4 * kBatch);
	CheckClearedAtOnce(launcher);
}

// A clip that is only queued goes on as before: the track heads for stop.
void TestClearingAQueuedClipLeavesTheActiveOne() {
	CLauncher launcher;
	SetUpClipToClear(launcher);
	launcher.SetClipPresent(0, 5, true);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetSelection(0, 5);
	PlayThrough(launcher, kBar, kBar + kBatch);
	launcher.SetClipPresent(0, 5, false);
	PlayThrough(launcher, kBar + kBatch, kBar + 2 * kBatch);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 1) == 1.0);
}

// Setting the clip again, or undoing the clear, queues it once more, since
// the track's selection still names it.
void TestClearedClipComesBackAtTheSwitchPoint() {
	CLauncher launcher;
	SetUpClipToClear(launcher);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetClipPresent(0, 2, false);
	PlayThrough(launcher, kBar, kBar + kBatch);
	launcher.SetClipPresent(0, 2, true);
	PlayThrough(launcher, kBar + kBatch, kBar + 2 * kBatch);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kQueued);
	CHECK(launcher.GetCVValue(0, 1) == 0.0);
	PlayThrough(launcher, kBar + 2 * kBatch, kInterval + kBatch);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 1) == 1.0);
}

void TestClearButtonLights() {
	CLauncher launcher;
	CHECK(IsLight(launcher.GetClearLight(), CLauncher::kDim, CLauncher::kColourWhite));
	// Without a live track, the quantise button is dark.
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsLaunchModeNoQuantise);
	launcher.SetLive(4, true);
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsLaunchMode);

	// In clear mode it is red, the mode colour, like its caption.
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(IsLight(launcher.GetClearLight(), CLauncher::kVibrant, CLauncher::kColourRed));
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsClearMode);

	// In setup mode and duplicate mode it does nothing, so it is dark, with
	// its caption dark grey.
	const int steps[] = {
		CLauncher::kSetupClipPicking, CLauncher::SetupForClipEditing(2, 4), CLauncher::SetupForFillInEditing(2, 4), CLauncher::SetupForLandingEditing(2, 4),
		CLauncher::kSetupSourcePicking, CLauncher::SetupForClipDestinationPicking(2, 4), CLauncher::SetupForSceneDestinationPicking(4),
	};
	for (int step : steps) {
		launcher.SetSetup(step);
		CHECK(IsUnlit(launcher.GetClearLight()));
		// In clip picking the quantise button is lit, with track 5 live.
		const CLauncher::ESideButtonsFrame expected = CLauncher::IsDuplicateMode(step) ? CLauncher::kSideButtonsDuplicateMode
			: step == CLauncher::kSetupClipPicking ? CLauncher::kSideButtonsClipPicking : CLauncher::kSideButtonsElsewhere;
		CHECK(launcher.GetSideButtonsFrame() == expected);
	}
}

void TestClearModeIsNotASetupStep() {
	CHECK(!CLauncher::IsClipEditing(CLauncher::kSetupClearMode));
	CHECK(!CLauncher::IsFillInEditing(CLauncher::kSetupClearMode));
	CHECK(!CLauncher::IsLandingEditing(CLauncher::kSetupClearMode));
	CHECK(CLauncher::PickedButton(CLauncher::kSetupClearMode) == -1);
	CHECK(!CLauncher::IsIntroEditing(CLauncher::kSetupClearMode));
	CHECK(!CLauncher::IsOutroEditing(CLauncher::kSetupClearMode));
	CHECK(CLauncher::IsOutroEditing(CLauncher::kSetupClearMode - 1));
	CHECK(!CLauncher::IsSetupMode(CLauncher::kSetupClearMode));
	CHECK(!CLauncher::IsDuplicateMode(CLauncher::kSetupClearMode));

	// It is a setup state like any other, and one past it is ignored.
	CLauncher launcher;
	launcher.SetSetup(CLauncher::kSetupClearMode);
	launcher.SetSetup(CLauncher::kSetupCount);
	CHECK(launcher.GetModeColour() == CLauncher::kModeRed);
}

void TestFillInEditingWithoutFillInShowsOnlyToggle() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(3, 6));
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			if (track == 7 && row == 1) {
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kDim, CLauncher::kColourRed));
			}
			else {
				CHECK(IsUnlit(launcher.GetLight(track, row)));
			}
		}
	}
}

void TestFillInEditingShowsColoursAndPatterns() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetClipColour(3, 6, 2);
	launcher.SetClipPattern(3, 6, 0, 4);
	launcher.SetClipUnipolar(3, 6, 1, 6 * kStep);
	launcher.SetFillInPresent(3, 6, true);
	launcher.SetFillInColour(3, 6, 9);
	launcher.SetFillInPattern(3, 6, 0, 2);
	launcher.SetFillInUnipolar(3, 6, 1, 1 * kStep);
	launcher.SetSetup(CLauncher::SetupForFillInEditing(3, 6));

	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kVibrant, CLauncher::kColourGreen));
	for (int column = 0; column < 7; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 1), CLauncher::kDim, column));
		const int colour = 7 + column;
		CHECK(IsLight(launcher.GetLight(column, 2), colour == 9 ? CLauncher::kVibrant : CLauncher::kDim, colour));
	}
	// The fill-in's settings, not the clip's.
	for (int column = 0; column < 8; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 3), column == 2 ? CLauncher::kVibrant : CLauncher::kDim, CLauncher::kColourOrange));
	}
	CHECK(IsLight(launcher.GetLight(0, 4), CLauncher::kDim, CLauncher::kColourCyan));
	CHECK(IsLight(launcher.GetLight(1, 4), CLauncher::kVibrant, CLauncher::kColourCyan));
	CHECK(IsUnlit(launcher.GetLight(2, 4)));
}

void TestIntervalMeterRunsInFillInEditing() {
	CLauncher launcher;
	launcher.SetSetup(CLauncher::SetupForFillInEditing(1, 1));
	launcher.Advance(Playing(0.0));
	CHECK(IsLight(launcher.GetSceneLight(8), CLauncher::kDim, CLauncher::kColourGreen));
	CHECK(launcher.GetSceneLabelFrame(3) == 1);
}

// Tracks 0, 1 and 2 play clips with patterns 3, 1 and 5; track 3 holds a
// clip but is stopped; track 4 has no clips. The song plays up to bar 2.
void SetUpMutesAndSolos(CLauncher& iLauncher) {
	iLauncher.SetClipPresent(0, 1, true);
	iLauncher.SetClipPattern(0, 1, 0, 2);
	iLauncher.SetClipPresent(1, 1, true);
	iLauncher.SetClipPattern(1, 1, 0, 0);
	iLauncher.SetClipPresent(2, 1, true);
	iLauncher.SetClipPattern(2, 1, 0, 4);
	iLauncher.SetClipPresent(3, 1, true);
	for (int track = 0; track < 3; ++track) {
		iLauncher.SetSelection(track, 1);
	}
	iLauncher.Open();
	PlayThrough(iLauncher, 0.0, kBar);
}

void PressMute(CLauncher& iLauncher, int iTrack) {
	iLauncher.SetMutePressed(iTrack, true);
	iLauncher.SetMutePressed(iTrack, false);
}

void PressSolo(CLauncher& iLauncher, int iTrack) {
	iLauncher.SetSoloPressed(iTrack, true);
	iLauncher.SetSoloPressed(iTrack, false);
}

void TestNewDeviceHasTheLiveFunction() {
	CLauncher launcher;
	CHECK(launcher.GetFunction() == CLauncher::kFunctionLive);
	for (int function = 0; function < CLauncher::kFunctionSelectCount; ++function) {
		CHECK(IsLight(launcher.GetFunctionSelectLight(function), CLauncher::kDim, CLauncher::kColourWhite));
		CHECK(launcher.GetFunctionSelectCaptionFrame(function) == 0);
	}
	// The live buttons are dim cyan, also without clips.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(IsLight(launcher.GetFunctionLight(track), CLauncher::kDim, CLauncher::kColourCyan));
	}
}

void TestTheStopFunction() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionStop);
	CHECK(launcher.GetFunction() == CLauncher::kFunctionStop);
	CHECK(IsLight(launcher.GetFunctionSelectLight(CLauncher::kFunctionStop), CLauncher::kVibrant, CLauncher::kColourRed));
	CHECK(IsLight(launcher.GetFunctionSelectLight(CLauncher::kFunctionMute), CLauncher::kDim, CLauncher::kColourWhite));
	CHECK(IsLight(launcher.GetFunctionSelectLight(CLauncher::kFunctionSolo), CLauncher::kDim, CLauncher::kColourWhite));
	CHECK(launcher.GetFunctionSelectLightFrame(CLauncher::kFunctionStop) == 2 + 2 * CLauncher::kColourRed);
	CHECK(launcher.GetFunctionSelectLightFrame(CLauncher::kFunctionMute) == 1 + 2 * CLauncher::kColourWhite);
	CHECK(launcher.GetFunctionSelectCaptionFrame(CLauncher::kFunctionStop) == 1);
	CHECK(launcher.GetFunctionSelectCaptionFrame(CLauncher::kFunctionMute) == 0);
	CHECK(launcher.GetFunctionSelectCaptionFrame(CLauncher::kFunctionSolo) == 0);
}

void TestFunctionSelectButtonsWorkLikeRadioButtons() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionMute);
	CHECK(launcher.GetFunction() == CLauncher::kFunctionMute);
	CHECK(launcher.GetFunctionSelectLightFrame(CLauncher::kFunctionMute) == 2 + 2 * CLauncher::kColourYellow);
	CHECK(launcher.GetFunctionSelectLightFrame(CLauncher::kFunctionStop) == 1 + 2 * CLauncher::kColourWhite);
	CHECK(launcher.GetFunctionSelectCaptionFrame(CLauncher::kFunctionMute) == 1);
	CHECK(launcher.GetFunctionSelectCaptionFrame(CLauncher::kFunctionStop) == 0);

	launcher.SetFunction(CLauncher::kFunctionSolo);
	CHECK(IsLight(launcher.GetFunctionSelectLight(CLauncher::kFunctionSolo), CLauncher::kVibrant, CLauncher::kColourBlue));
	CHECK(launcher.GetFunctionSelectLightFrame(CLauncher::kFunctionSolo) == 2 + 2 * CLauncher::kColourBlue);
	CHECK(launcher.GetFunctionSelectLightFrame(CLauncher::kFunctionMute) == 1 + 2 * CLauncher::kColourWhite);

	launcher.SetFunction(CLauncher::kFunctionCount);
	launcher.SetFunction(-1);
	CHECK(launcher.GetFunction() == CLauncher::kFunctionSolo);
}

void TestInLiveFunctionNoFunctionSelectButtonIsLit() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionStop);
	launcher.SetFunction(CLauncher::kFunctionLive);
	CHECK(launcher.GetFunction() == CLauncher::kFunctionLive);
	for (int function = 0; function < CLauncher::kFunctionSelectCount; ++function) {
		CHECK(IsLight(launcher.GetFunctionSelectLight(function), CLauncher::kDim, CLauncher::kColourWhite));
		CHECK(launcher.GetFunctionSelectCaptionFrame(function) == 0);
	}
}

void TestNewDeviceHasNoTrackLive() {
	CLauncher launcher;
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(!launcher.IsLive(track));
	}
}

void TestLiveButtonsAreCyanAlsoWithoutClips() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionLive);
	CHECK(IsLight(launcher.GetFunctionLight(0), CLauncher::kDim, CLauncher::kColourCyan));
	CHECK(launcher.GetFunctionLightFrame(0) == 1 + 2 * CLauncher::kColourCyan);
	launcher.SetLive(0, true);
	CHECK(launcher.IsLive(0));
	CHECK(IsLight(launcher.GetFunctionLight(0), CLauncher::kVibrant, CLauncher::kColourCyan));
	CHECK(launcher.GetFunctionLightValue(0) == CLauncher::kVibrant);
	CHECK(IsLight(launcher.GetFunctionLight(1), CLauncher::kDim, CLauncher::kColourCyan));
	launcher.SetLive(0, false);
	CHECK(!launcher.IsLive(0));
	launcher.SetLive(-1, true);
	launcher.SetLive(CLauncher::kTrackCount, true);
}

void TestATrackStaysLiveInEveryFunction() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	launcher.SetLive(1, true);
	launcher.SetLive(2, true);
	launcher.SetFunction(CLauncher::kFunctionStop);
	CHECK(launcher.IsLive(1));
	CHECK(launcher.IsLive(2));
	// The stop buttons show the stop light, not whether the track is live.
	CHECK(launcher.GetFunctionLight(1).fColour == CLauncher::kColourRed);
	// Mute and solo leave it live.
	PressMute(launcher, 1);
	PressSolo(launcher, 0);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsLive(1));
	CHECK(launcher.IsLive(2));
}

void TestMuteSilencesATrackAtOnceUntilTheNextSwitchPoint() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PressMute(launcher, 0);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsMuted(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(1, 0) == 1.0 / 8);
	// The launch buttons go on as before.
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::DefaultColour(0)));

	PlayThrough(launcher, kBar + kBatch, kInterval - kBatch / 2);
	CHECK(launcher.IsMuted(0));
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(!launcher.IsMuted(0));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
}

void TestSecondPressUnmutes() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PressMute(launcher, 0);
	launcher.Advance(Playing(kBar));
	PressMute(launcher, 0);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(!launcher.IsMuted(0));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
}

void TestSeveralTracksCanBeMuted() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PressMute(launcher, 0);
	PressMute(launcher, 2);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(1, 0) == 1.0 / 8);
	CHECK(launcher.GetCVValue(2, 0) == 0.0);
}

void TestHoldingAMuteButtonTogglesOnlyOnce() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	launcher.SetMutePressed(0, true);
	launcher.Advance(Playing(kBar));
	launcher.SetMutePressed(0, true);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.IsMuted(0));
	launcher.SetMutePressed(0, false);
	launcher.Advance(Playing(kBar + 2 * kBatch));
	CHECK(launcher.IsMuted(0));
}

void TestMuteInTheBatchAfterASwitchPointLastsTheWholeInterval() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PlayThrough(launcher, kBar, kInterval + kBatch);
	PressMute(launcher, 0);
	launcher.Advance(Playing(kInterval + kBatch));
	launcher.Advance(Playing(kInterval + 2 * kBatch));
	CHECK(launcher.IsMuted(0));
}

void TestMuteLastsWithTheLengthImmediate() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	launcher.SetLength(CLauncher::kLengthImmediate);
	PressMute(launcher, 0);
	launcher.Advance(Playing(kBar));
	PlayThrough(launcher, kBar + kBatch, 3 * kInterval);
	CHECK(launcher.IsMuted(0));
	// A clip launched meanwhile is muted as well.
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	launcher.Advance(Playing(3 * kInterval));
	launcher.SetSelection(0, 1);
	launcher.Advance(Playing(3 * kInterval + kBatch));
	CHECK(launcher.IsMuted(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
}

void TestMuteWaitsWhileTheTransportIsStopped() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PressMute(launcher, 0);
	launcher.Advance(Stopped(kBar));
	for (int batch = 0; batch < 1000; ++batch) {
		launcher.Advance(Stopped(kBar));
	}
	CHECK(launcher.IsMuted(0));
	// Playing on from where the transport stopped is not a jump.
	PlayThrough(launcher, kBar, kInterval - kBatch);
	CHECK(launcher.IsMuted(0));
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(!launcher.IsMuted(0));
}

void TestMutesAndSolosEndWhenTheSongPositionJumps() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	launcher.SetLength(CLauncher::kLengthImmediate);
	PressMute(launcher, 0);
	PressSolo(launcher, 1);
	launcher.Advance(Playing(kBar));
	PlayThrough(launcher, kBar + kBatch, 2 * kBar);
	CHECK(launcher.IsMuted(0));
	CHECK(launcher.IsSoloed(1));
	// A loop goes back to bar 2.
	launcher.Advance(Playing(kBar));
	CHECK(!launcher.IsMuted(0));
	CHECK(!launcher.IsSoloed(1));

	// So does a locate while the transport is stopped.
	PressMute(launcher, 0);
	launcher.Advance(Stopped(kBar + kBatch));
	launcher.Advance(Stopped(kBar + kBatch));
	CHECK(launcher.IsMuted(0));
	launcher.Advance(Stopped(3 * kBar));
	CHECK(!launcher.IsMuted(0));
}

void TestMuteAndSoloNeedClips() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PressMute(launcher, 4);
	PressSolo(launcher, 4);
	launcher.Advance(Playing(kBar));
	CHECK(!launcher.IsMuted(4));
	CHECK(!launcher.IsSoloed(4));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);

	// A stopped track that holds a clip can be soloed, and silences the others.
	PressSolo(launcher, 3);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.IsSoloed(3));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);

	// A track that loses its last clip is neither muted nor soloed any more.
	PressMute(launcher, 3);
	launcher.Advance(Playing(kBar + 2 * kBatch));
	CHECK(launcher.IsMuted(3));
	launcher.SetClipPresent(3, 1, false);
	launcher.Advance(Playing(kBar + 3 * kBatch));
	CHECK(!launcher.IsMuted(3));
	CHECK(!launcher.IsSoloed(3));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
}

void TestSoloSilencesTheOtherTracksUntilTheNextSwitchPoint() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PressSolo(launcher, 1);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsSoloed(1));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(1, 0) == 1.0 / 8);
	CHECK(launcher.GetCVValue(2, 0) == 0.0);
	CHECK(launcher.IsSilenced(0));
	CHECK(!launcher.IsSilenced(1));

	// Several tracks can be soloed.
	PressSolo(launcher, 2);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(2, 0) == 5.0 / 8);

	PlayThrough(launcher, kBar + 2 * kBatch, kInterval + kBatch);
	CHECK(!launcher.IsSoloed(1));
	CHECK(!launcher.IsSoloed(2));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
}

void TestSoloAndMuteCombine() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	PressMute(launcher, 0);
	PressMute(launcher, 1);
	launcher.Advance(Playing(kBar));

	// A muted track that is soloed plays at once.
	PressSolo(launcher, 0);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.IsMuted(0));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
	CHECK(launcher.GetCVValue(2, 0) == 0.0);

	// Switching the solo off leaves every track as it was: tracks 0 and 1
	// muted, track 2 playing.
	PressSolo(launcher, 0);
	launcher.Advance(Playing(kBar + 2 * kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(1, 0) == 0.0);
	CHECK(launcher.GetCVValue(2, 0) == 5.0 / 8);
}

void TestMutedTrackPlaysNoFillIn() {
	CLauncher launcher;
	SetUpMutesAndSolos(launcher);
	launcher.SetFillInPresent(0, 1, true);
	launcher.SetFillInPattern(0, 1, 0, 5);
	PressMute(launcher, 0);
	launcher.SetFillInPressed(true);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
}

void TestFunctionLights() {
	CLauncher launcher;
	launcher.SetFunction(CLauncher::kFunctionStop);
	SetUpMutesAndSolos(launcher);

	// In stop function, the stop buttons' lights in red.
	CHECK(IsLight(launcher.GetFunctionLight(0), CLauncher::kVibrant, CLauncher::kColourRed));
	CHECK(IsLight(launcher.GetFunctionLight(3), CLauncher::kDim, CLauncher::kColourRed));
	CHECK(IsUnlit(launcher.GetFunctionLight(4)));
	CHECK(launcher.GetFunctionLightValue(0) == 2);

	// In mute function, vibrant yellow, dim while muted, unlit without clips.
	PressMute(launcher, 1);
	launcher.SetFunction(CLauncher::kFunctionMute);
	launcher.Advance(Playing(kBar));
	CHECK(IsLight(launcher.GetFunctionLight(0), CLauncher::kVibrant, CLauncher::kColourYellow));
	CHECK(IsLight(launcher.GetFunctionLight(1), CLauncher::kDim, CLauncher::kColourYellow));
	CHECK(IsLight(launcher.GetFunctionLight(3), CLauncher::kVibrant, CLauncher::kColourYellow));
	CHECK(IsUnlit(launcher.GetFunctionLight(4)));
	CHECK(launcher.GetFunctionLightFrame(0) == 2 + 2 * CLauncher::kColourYellow);
	CHECK(launcher.GetFunctionLightFrame(1) == 1 + 2 * CLauncher::kColourYellow);
	CHECK(launcher.GetFunctionLightFrame(4) == 0);
	CHECK(launcher.GetFunctionLightValue(0) == 2);
	CHECK(launcher.GetFunctionLightValue(1) == 1);

	// In solo function, dim blue, vibrant while soloed. A muted track that is
	// soloed still shows dim yellow in mute function.
	PressSolo(launcher, 1);
	launcher.SetFunction(CLauncher::kFunctionSolo);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(IsLight(launcher.GetFunctionLight(0), CLauncher::kDim, CLauncher::kColourBlue));
	CHECK(IsLight(launcher.GetFunctionLight(1), CLauncher::kVibrant, CLauncher::kColourBlue));
	CHECK(IsUnlit(launcher.GetFunctionLight(4)));
	CHECK(launcher.GetFunctionLightFrame(0) == 1 + 2 * CLauncher::kColourBlue);
	CHECK(launcher.GetFunctionLightFrame(1) == 2 + 2 * CLauncher::kColourBlue);
	launcher.SetFunction(CLauncher::kFunctionMute);
	CHECK(IsLight(launcher.GetFunctionLight(1), CLauncher::kDim, CLauncher::kColourYellow));
}

// Tests of the CV outputs in unipolar and bipolar mode, and their
// transitions. Output B, the second, is in unipolar mode on a new device.

bool Near(double iActual, double iExpected) {
	return std::fabs(iActual - iExpected) < 1e-9;
}

const int kOutputB = 1;

// Track 1 plays the clip in row 1 at unipolar value iFrom, with transition
// iTransition on output B; the clips in rows 2 and 3 have the values 6 and 0.
void SetUpTransition(CLauncher& iLauncher, int iFrom, int iTransition) {
	FillGrid(iLauncher);
	iLauncher.SetClipUnipolar(0, 1, kOutputB, iFrom * kStep);
	iLauncher.SetClipTransition(0, 1, kOutputB, iTransition);
	iLauncher.SetClipUnipolar(0, 2, kOutputB, 6 * kStep);
	OpenWith(iLauncher, 0, 1);
}

void TestCVModesOfANewDevice() {
	CLauncher launcher;
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.GetCVMode(track, 0) == CLauncher::kCVModePattern);
		for (int output = 1; output < CLauncher::kOutputCount; ++output) {
			CHECK(launcher.GetCVMode(track, output) == CLauncher::kCVModeUnipolar);
			CHECK(launcher.GetCVValue(track, output) == 0.0);
		}
	}
}

void TestUnipolarAndBipolarSteps() {
	CHECK(CLauncher::UnipolarCV(0) == 0.0);
	CHECK(Near(CLauncher::UnipolarCV(1 * kStep), 1.0 / 6));
	CHECK(CLauncher::UnipolarCV(6 * kStep) == 1.0);
	CHECK(CLauncher::BipolarCV(0) == -1.0);
	CHECK(CLauncher::BipolarCV(3 * kStep) == 0.0);
	CHECK(Near(CLauncher::BipolarCV(4 * kStep), 1.0 / 3));
	CHECK(CLauncher::BipolarCV(6 * kStep) == 1.0);
	// A quarter step is a quarter of the way to the next step.
	CHECK(Near(CLauncher::UnipolarCV(2 * kStep + 1), 0.375));
	CHECK(Near(CLauncher::UnipolarCV(2 * kStep + 3), 0.375 + 1.0 / 12));
	CHECK(Near(CLauncher::BipolarCV(1), -1.0 + 1.0 / 12));
	CHECK(Near(CLauncher::BipolarCV(4 * kStep + 2), 0.5));
}

void TestOutputsEmitTheValueOfTheirCVMode() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetClipPattern(0, 1, kOutputB, 4);
	launcher.SetClipUnipolar(0, 1, kOutputB, 3 * kStep);
	launcher.SetClipBipolar(0, 1, kOutputB, 1 * kStep);
	OpenWith(launcher, 0, 1);
	launcher.Advance(Stopped());
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	// Switching the CV mode takes effect at once, and loses nothing.
	launcher.SetCVMode(0, kOutputB, CLauncher::kCVModeBipolar);
	launcher.Advance(Stopped());
	CHECK(Near(launcher.GetCVValue(0, kOutputB), -2.0 / 3));
	launcher.SetCVMode(0, kOutputB, CLauncher::kCVModePattern);
	launcher.Advance(Stopped());
	CHECK(launcher.GetCVValue(0, kOutputB) == 5.0 / 8);
	launcher.SetCVMode(0, kOutputB, CLauncher::kCVModeUnipolar);
	launcher.Advance(Stopped());
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestEditingAValueTakesEffectAtOnce() {
	CLauncher launcher;
	SetUpTransition(launcher, 2, CLauncher::kTransitionOff);
	launcher.Advance(Playing(kBar));
	launcher.SetClipUnipolar(0, 1, kOutputB, 5 * kStep);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 5.0 / 6));
}

void TestStoppedTrackHoldsItsValue() {
	CLauncher launcher;
	SetUpTransition(launcher, 4, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	// A queued stop never moves.
	launcher.Advance(Playing(kBar * 3));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 4.0 / 6));
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
	// Output A, in pattern mode, emits 0; output B goes on with its value.
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 4.0 / 6));
}

void TestMuteAndSoloLeaveUnipolarAndBipolarOutputsAlone() {
	CLauncher launcher;
	SetUpTransition(launcher, 4, CLauncher::kTransitionOff);
	launcher.SetCVMode(0, 2, CLauncher::kCVModeBipolar);
	launcher.SetMutePressed(0, true);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsMuted(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 4.0 / 6));
	CHECK(launcher.GetCVValue(0, 2) == 0.0);
	launcher.SetClipBipolar(0, 1, 2, 6 * kStep);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.GetCVValue(0, 2) == 1.0);
}

void TestWithoutTransitionTheValueJumpsAtTheSwitchPoint() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionOff);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar * 3));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestTransitionAMovesInAStraightLine() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	// From the moment of queueing to the switch point, three bars later.
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	launcher.Advance(Playing(kBar * 3.25));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.75));
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestTheIncomingClipsTransitionDoesNotCount() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionOff);
	launcher.SetClipTransition(0, 2, kOutputB, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
}

void TestTransitionBFollowsAnExponentialCurve() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionB);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), (std::exp(2.0) - 1.0) / (std::exp(4.0) - 1.0)));
	CHECK(Near(CLauncher::TransitionCurve(CLauncher::kTransitionD, 1.0), 1.0));
	CHECK(CLauncher::TransitionCurve(CLauncher::kTransitionB, 0.5) < 0.5);
}

void TestTransitionCMovesOnlyInTheLastBar() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionC);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	launcher.Advance(Playing(kBar * 3.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	// Queued within the last bar, it moves from then on.
	CLauncher late;
	SetUpTransition(late, 0, CLauncher::kTransitionC);
	late.Advance(Playing(kBar * 3.5));
	late.SetSelection(0, 2);
	late.Advance(Playing(kBar * 3.5));
	late.Advance(Playing(kBar * 3.75));
	CHECK(Near(late.GetCVValue(0, kOutputB), 0.5));
}

void TestTransitionCWithOneBarIsLikeA() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionC);
	launcher.SetLength(CLauncher::kLengthFirstBars);
	launcher.Advance(Playing(kBar + kBar / 4));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar + kBar / 4));
	launcher.Advance(Playing(kBar + kBar * 5 / 8));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestNoTransitionWithTheLengthImmediate() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionA);
	launcher.SetLength(CLauncher::kLengthImmediate);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestQueueingAnotherClipStartsOverFromWhereItIs() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	// Row 3 is at 0: from 0.5 down to 0 over the remaining bar and a half.
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	launcher.Advance(Playing(kBar * 3.25));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
}

void TestEditingTheQueuedValueStartsOver() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	launcher.Advance(Playing(kBar * 2.5));
	launcher.SetClipUnipolar(0, 2, kOutputB, 0);
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	launcher.Advance(Playing(kBar * 3.25));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
}

void TestCancellingJumpsBack() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	launcher.Advance(Playing(kBar * 2.5));
	// Choosing the active clip again.
	launcher.SetSelection(0, 1);
	launcher.Advance(Playing(kBar * 2.5 + kBatch));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	// Queueing stop.
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar * 3));
	launcher.Advance(Playing(kBar * 3.5));
	CHECK(launcher.GetCVValue(0, kOutputB) > 0.0);
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	launcher.Advance(Playing(kBar * 3.5 + kBatch));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	// Switching the transition off.
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar * 3.5 + kBatch * 2));
	launcher.Advance(Playing(kBar * 3.75));
	CHECK(launcher.GetCVValue(0, kOutputB) > 0.0);
	launcher.SetClipTransition(0, 1, kOutputB, CLauncher::kTransitionOff);
	launcher.Advance(Playing(kBar * 3.75 + kBatch));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
}

void TestChangingTheCVModeDropsTheTransition() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	launcher.Advance(Playing(kBar * 2.5));
	// In bipolar mode both clips start at 0; the movement starts again from
	// the active clip's value.
	launcher.SetClipBipolar(0, 2, kOutputB, 6 * kStep);
	launcher.SetCVMode(0, kOutputB, CLauncher::kCVModeBipolar);
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	launcher.Advance(Playing(kBar * 3.25));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

// The clip in row 1 of track 1 is at unipolar 0 on output B, its fill-in at
// 6 with transition iTransition.
void SetUpRiser(CLauncher& iLauncher, int iTransition) {
	SetUpTransition(iLauncher, 0, CLauncher::kTransitionOff);
	iLauncher.SetFillInPresent(0, 1, true);
	iLauncher.SetFillInUnipolar(0, 1, kOutputB, 6 * kStep);
	iLauncher.SetFillInTransition(0, 1, kOutputB, iTransition);
}

void TestFillInWithoutTransitionJumpsAtThePress() {
	CLauncher launcher;
	SetUpRiser(launcher, CLauncher::kTransitionOff);
	launcher.Advance(Playing(kBar));
	Press(launcher);
	launcher.Advance(Playing(kBar * 2));
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
	// At the switch point it jumps back to the clip.
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
}

void TestFillInTransitionRisesToTheSwitchPoint() {
	CLauncher launcher;
	SetUpRiser(launcher, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	Press(launcher);
	launcher.Advance(Playing(kBar * 2));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	launcher.Advance(Playing(kBar * 3));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	// It jumps to whatever was queued meanwhile, without a transition.
	launcher.SetSelection(0, 3);
	launcher.SetClipUnipolar(0, 3, kOutputB, 3 * kStep);
	launcher.Advance(Playing(kBar * 3.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.75));
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestFillInTransitionDWaitsForTheLastBar() {
	CLauncher launcher;
	SetUpRiser(launcher, CLauncher::kTransitionD);
	launcher.Advance(Playing(kBar));
	Press(launcher);
	launcher.Advance(Playing(kBar * 2));
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	launcher.Advance(Playing(kBar * 3.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), CLauncher::TransitionCurve(CLauncher::kTransitionD, 0.5)));
}

void TestFillInHidesTheClipsTransition() {
	CLauncher launcher;
	SetUpRiser(launcher, CLauncher::kTransitionA);
	launcher.SetClipTransition(0, 1, kOutputB, CLauncher::kTransitionA);
	launcher.SetFillInUnipolar(0, 1, kOutputB, 0);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	Press(launcher);
	launcher.Advance(Playing(kBar * 2));
	launcher.Advance(Playing(kBar * 3));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	// Cleared, the fill-in shows the clip's transition underneath, half way
	// from the second bar, when the queue was seen, to the switch point.
	launcher.SetFillInPresent(0, 1, false);
	launcher.Advance(Playing(kBar * 3));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestFillInStartsFromWhatIsEmitted() {
	CLauncher launcher;
	SetUpRiser(launcher, CLauncher::kTransitionA);
	launcher.SetClipTransition(0, 1, kOutputB, CLauncher::kTransitionA);
	launcher.SetFillInUnipolar(0, 1, kOutputB, 0);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	Press(launcher);
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	launcher.Advance(Playing(kBar * 3.25));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
}

void TestChangedPatternOnAnyOutputFlashes() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(0, kOutputB, CLauncher::kCVModePattern);
	OpenWith(launcher, 0, 1);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.GetLight(0, 1).fBrightness == CLauncher::kVibrant);
	launcher.SetClipPattern(0, 1, kOutputB, 5);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.GetLight(0, 1).fBrightness == CLauncher::kFlashing);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0 / 8);
	// A pattern on an output in another CV mode makes no difference.
	launcher.SetClipPattern(0, 1, kOutputB, 0);
	launcher.SetClipPattern(0, 1, 2, 5);
	launcher.Advance(Playing(kBar + kBatch * 2));
	CHECK(launcher.GetLight(0, 1).fBrightness == CLauncher::kVibrant);
}

void TestOutputLabelsFollowTheCVModeAndTransition() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 1, true);
	launcher.SetCVMode(0, 2, CLauncher::kCVModeBipolar);
	launcher.SetClipTransition(0, 1, kOutputB, CLauncher::kTransitionC);
	launcher.SetClipTransition(0, 1, 2, CLauncher::kTransitionA);
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		CHECK(launcher.GetOutputLabelsFrame(output) == 0);
	}
	CHECK(launcher.GetTransitionDiagramsFrame() == 0);

	// Patterns, then unipolar values with each transition, then bipolar ones.
	launcher.SetSetup(CLauncher::SetupForClipEditing(0, 1));
	CHECK(launcher.GetOutputLabelsFrame(0) == 1);
	CHECK(launcher.GetOutputLabelsFrame(kOutputB) == 2 + CLauncher::kTransitionC);
	CHECK(launcher.GetOutputLabelsFrame(2) == 7 + CLauncher::kTransitionA);
	CHECK(launcher.GetOutputLabelsFrame(3) == 2);
	CHECK(launcher.GetTransitionDiagramsFrame() == 1);

	// In fill-in editing in red, and only while there is a fill-in.
	launcher.SetSetup(CLauncher::SetupForFillInEditing(0, 1));
	CHECK(launcher.GetOutputLabelsFrame(0) == 0);
	CHECK(launcher.GetTransitionDiagramsFrame() == 0);
	launcher.SetFillInPresent(0, 1, true);
	CHECK(launcher.GetOutputLabelsFrame(0) == 12);
	CHECK(launcher.GetOutputLabelsFrame(2) == 18);
	CHECK(launcher.GetOutputLabelsFrame(5) == 13);
	CHECK(launcher.GetTransitionDiagramsFrame() == 2);

	// In landing editing in blue, and only while there is a landing.
	launcher.SetSetup(CLauncher::SetupForLandingEditing(0, 1));
	CHECK(launcher.GetOutputLabelsFrame(0) == 0);
	CHECK(launcher.GetTransitionDiagramsFrame() == 0);
	launcher.SetLandingPresent(0, 1, true);
	launcher.SetLandingTransition(0, 1, kOutputB, CLauncher::kTransitionD);
	CHECK(launcher.GetOutputLabelsFrame(0) == 23);
	CHECK(launcher.GetOutputLabelsFrame(kOutputB) == 24 + CLauncher::kTransitionD);
	CHECK(launcher.GetOutputLabelsFrame(2) == 29);
	CHECK(launcher.GetTransitionDiagramsFrame() == 3);
	CHECK(CLauncher::kOutputLabelsFrameCount == 56);

	// Without a clip they are unlit.
	launcher.SetSetup(CLauncher::SetupForClipEditing(1, 1));
	CHECK(launcher.GetOutputLabelsFrame(0) == 0);
	CHECK(launcher.GetTransitionDiagramsFrame() == 0);
}

// Tests of landings. Track 1 plays the clip in row 1 at unipolar 0 on output
// B; the clip in row 2 is at 6 and holds a landing at 0 with transition
// iTransition, pattern 8 on output A and colour 7.
void SetUpLanding(CLauncher& iLauncher, int iTransition) {
	SetUpTransition(iLauncher, 0, CLauncher::kTransitionOff);
	iLauncher.SetLandingPresent(0, 2, true);
	iLauncher.SetLandingUnipolar(0, 2, kOutputB, 0);
	iLauncher.SetLandingTransition(0, 2, kOutputB, iTransition);
	iLauncher.SetLandingPattern(0, 2, 0, 7);
	iLauncher.SetLandingColour(0, 2, 7);
}

// Queues row 2 in the first bar and plays on up to the switch point, at which
// it becomes active; a landing starts there.
void LandOnRow2(CLauncher& iLauncher) {
	PlayThrough(iLauncher, 0.0, kBar);
	iLauncher.SetSelection(0, 2);
	PlayThrough(iLauncher, kBar, kInterval + kBatch);
}

// Plays on from the batch after iFrom up to iTo, which is the last batch.
void PlayOnTo(CLauncher& iLauncher, double iFrom, double iTo) {
	PlayThrough(iLauncher, iFrom + kBatch, iTo);
	iLauncher.Advance(Playing(iTo));
}

void TestNewLandingHasThePatternOfItsClipInWhite() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetSetup(CLauncher::SetupForLandingEditing(3, 6));
	launcher.SetLandingPresent(3, 6, true);
	CHECK(IsLight(launcher.GetLight(5, 3), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::kColourWhite));
}

void TestLandingPlaysForTheFirstSwitchIntervalOnly() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetSelection(0, 2);
	PlayThrough(launcher, kBar, kInterval);
	CHECK(!launcher.PlaysLanding(0));

	// At the switch point the landing's pattern, value and colour take over.
	launcher.Advance(Playing(kInterval));
	CHECK(launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, 7));

	// Without a transition it holds the landing's value to the next switch
	// point, then jumps to the clip's.
	PlayThrough(launcher, kInterval + kBatch, 2 * kInterval);
	CHECK(launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	launcher.Advance(Playing(2 * kInterval));
	CHECK(!launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, CLauncher::DefaultColour(0)));
}

void TestLandingPlaysAfterStop() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	OpenWith(launcher, 0, CLauncher::kSelectionStop);
	LandOnRow2(launcher);
	CHECK(launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
}

void TestEveryTrackOfASceneLandsOnItsOwn() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	PlayThrough(launcher, 0.0, kBar);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		launcher.SetSelection(track, 2);
	}
	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(launcher.PlaysLanding(0));
	CHECK(!launcher.PlaysLanding(1));
	CHECK(launcher.GetButtonState(1, 2) == CLauncher::kActive);
}

void TestNoLandingWithoutASwitchPoint() {
	// Opening a song.
	CLauncher opened;
	SetUpLanding(opened, CLauncher::kTransitionOff);
	OpenWith(opened, 0, 2);
	opened.Advance(Playing(0.0));
	CHECK(!opened.PlaysLanding(0));

	// Choosing while the transport is stopped, even if it starts again.
	CLauncher stopped;
	SetUpLanding(stopped, CLauncher::kTransitionOff);
	stopped.SetSelection(0, 2);
	stopped.Advance(Stopped(kBar));
	CHECK(stopped.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(!stopped.PlaysLanding(0));
	PlayOnTo(stopped, kBar, kBar * 2);
	CHECK(!stopped.PlaysLanding(0));

	// With the length immediate.
	CLauncher immediate;
	SetUpLanding(immediate, CLauncher::kTransitionOff);
	immediate.SetLength(CLauncher::kLengthImmediate);
	immediate.Advance(Playing(kBar));
	immediate.SetSelection(0, 2);
	immediate.Advance(Playing(kBar + kBatch));
	CHECK(immediate.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(!immediate.PlaysLanding(0));
	CHECK(immediate.GetCVValue(0, kOutputB) == 1.0);
}

void TestChoosingTheActiveClipAgainDoesNotLand() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	LandOnRow2(launcher);
	PlayThrough(launcher, kInterval + kBatch, kInterval + kBar);
	// Another clip queued and the active one chosen again before the switch
	// point: the clip never stops, so it does not land again.
	launcher.SetSelection(0, 1);
	PlayThrough(launcher, kInterval + kBar, kInterval + 2 * kBar);
	launcher.SetSelection(0, 2);
	PlayThrough(launcher, kInterval + 2 * kBar, 2 * kInterval + kBatch);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(!launcher.PlaysLanding(0));
}

void TestJumpingEndsALanding() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	LandOnRow2(launcher);
	launcher.Advance(Playing(kInterval + 2 * kBar));
	CHECK(!launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestLandingTransitionAMovesInAStraightLine() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionA);
	LandOnRow2(launcher);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.0));
	// From the start of the switch interval to its end.
	PlayOnTo(launcher, kInterval, kInterval + kBar);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
	PlayOnTo(launcher, kInterval + kBar, kInterval + 2 * kBar);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestLandingTransitionBSettlesSlowly() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionB);
	LandOnRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + 2 * kBar);
	// A clip's curve mirrored in time: quick at first, slow at the end.
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 1.0 - (std::exp(2.0) - 1.0) / (std::exp(4.0) - 1.0)));
	CHECK(CLauncher::LandingCurve(CLauncher::kTransitionB, 0.5) > 0.5);
	CHECK(Near(CLauncher::LandingCurve(CLauncher::kTransitionD, 0.0), 0.0));
	CHECK(Near(CLauncher::LandingCurve(CLauncher::kTransitionD, 1.0), 1.0));
	CHECK(Near(CLauncher::LandingCurve(CLauncher::kTransitionA, 0.25), 0.25));
}

void TestLandingTransitionsCAndDMoveOnlyInTheFirstBar() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionC);
	LandOnRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kBar / 2);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	// For the rest of the interval, the clip's value.
	PlayOnTo(launcher, kInterval + kBar / 2, kInterval + 2 * kBar);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
	CHECK(launcher.PlaysLanding(0));

	CLauncher curved;
	SetUpLanding(curved, CLauncher::kTransitionD);
	LandOnRow2(curved);
	PlayOnTo(curved, kInterval, kInterval + kBar / 2);
	CHECK(Near(curved.GetCVValue(0, kOutputB), CLauncher::LandingCurve(CLauncher::kTransitionD, 0.5)));
}

void TestLandingTransitionCWithLessThanTwoBarsIsLikeA() {
	// With half a bar, C moves across the whole interval.
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionC);
	launcher.SetLength(CLauncher::kLengthHalfBar);
	PlayThrough(launcher, 0.0, kBar / 8);
	launcher.SetSelection(0, 2);
	PlayThrough(launcher, kBar / 8, kBar / 2 + kBatch);
	CHECK(launcher.PlaysLanding(0));
	PlayOnTo(launcher, kBar / 2, kBar / 2 + kBar / 4);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestTransitionMovesTowardsTheQueuedClipsLanding() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	launcher.SetClipUnipolar(0, 1, kOutputB, 3 * kStep);
	launcher.SetClipTransition(0, 1, kOutputB, CLauncher::kTransitionA);
	launcher.Advance(Playing(kBar));
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kBar));
	// From 0.5 towards the landing's 0 rather than the clip's 1.
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
	// Without the landing it starts over towards the clip.
	launcher.SetLandingPresent(0, 2, false);
	launcher.Advance(Playing(kBar * 2.5));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
	launcher.Advance(Playing(kBar * 3.25));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.625));
}

void TestQueueingDuringALandingStartsOverFromWhatIsEmitted() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionA);
	launcher.SetClipTransition(0, 2, kOutputB, CLauncher::kTransitionA);
	LandOnRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kBar - kBatch);
	const double emitted = launcher.GetCVValue(0, kOutputB);
	CHECK(Near(emitted, 0.25 - kBatch / kInterval));

	// The landing's movement is dropped; the clip's own transition moves from
	// there towards row 3, at 0, over the remaining three bars.
	launcher.SetSelection(0, 3);
	PlayOnTo(launcher, kInterval + kBar - kBatch, kInterval + 2 * kBar);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), emitted * 2.0 / 3.0));
	CHECK(launcher.PlaysLanding(0));

	// Choosing the active clip again leaves nothing to move towards: back to
	// where the landing has got to.
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kInterval + 2 * kBar + kBatch));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5 + kBatch / kInterval));
}

void TestFillInLiesOverALanding() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	launcher.SetFillInPresent(0, 2, true);
	launcher.SetFillInUnipolar(0, 2, kOutputB, 3 * kStep);
	launcher.SetFillInPattern(0, 2, 0, 4);
	launcher.SetFillInColour(0, 2, 12);
	LandOnRow2(launcher);
	Press(launcher);
	launcher.Advance(Playing(kInterval + kBatch * 2));
	CHECK(launcher.GetCVValue(0, 0) == 5.0 / 8);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kFlashing, 12));
	// Underneath, the landing goes on.
	launcher.SetFillInPresent(0, 2, false);
	launcher.Advance(Playing(kInterval + kBatch * 3));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
}

void TestChangesToTheLandingTakeEffectAtOnce() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	LandOnRow2(launcher);
	launcher.SetLandingPattern(0, 2, 0, 3);
	launcher.SetLandingUnipolar(0, 2, kOutputB, 3 * kStep);
	launcher.SetLandingColour(0, 2, 9);
	launcher.Advance(Playing(kInterval + kBatch * 2));
	CHECK(launcher.GetCVValue(0, 0) == 4.0 / 8);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, 9));

	launcher.SetLandingPresent(0, 2, false);
	launcher.Advance(Playing(kInterval + kBatch * 3));
	CHECK(!launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestMutedTrackPlaysNoLandingPattern() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	LandOnRow2(launcher);
	launcher.SetMutePressed(0, true);
	launcher.Advance(Playing(kInterval + kBatch * 2));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
}

void TestLandingEditingShowsTheLanding() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetClipPattern(3, 6, 0, 4);
	launcher.SetSetup(CLauncher::SetupForLandingEditing(3, 6));
	// Only the toggle without a landing.
	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kDim, CLauncher::kColourRed));
	CHECK(IsUnlit(launcher.GetLight(4, 3)));

	launcher.SetLandingPresent(3, 6, true);
	launcher.SetLandingColour(3, 6, 9);
	launcher.SetLandingPattern(3, 6, 0, 2);
	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(IsLight(launcher.GetLight(2, 2), CLauncher::kVibrant, 9));
	CHECK(IsLight(launcher.GetLight(2, 3), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(IsLight(launcher.GetLight(4, 3), CLauncher::kDim, CLauncher::kColourOrange));
}

void TestClipLandsAgainAfterItsFillIn() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	launcher.SetFillInPresent(0, 2, true);
	launcher.SetFillInPattern(0, 2, 0, 4);
	OpenWith(launcher, 0, 2);
	PlayThrough(launcher, 0.0, kBar);
	CHECK(!launcher.PlaysLanding(0));
	Press(launcher);
	PlayThrough(launcher, kBar, kInterval);
	CHECK(launcher.GetCVValue(0, 0) == 5.0 / 8);

	// Nothing is queued: at the switch point the clip goes on, and lands.
	launcher.Advance(Playing(kInterval));
	CHECK(launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	PlayThrough(launcher, kInterval + kBatch, 2 * kInterval + kBatch);
	CHECK(!launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestNoLandingAfterAFillInWhenSomethingIsQueued() {
	// Row 1, queued during the fill-in, has no landing.
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	launcher.SetFillInPresent(0, 2, true);
	OpenWith(launcher, 0, 2);
	PlayThrough(launcher, 0.0, kBar);
	Press(launcher);
	launcher.SetSelection(0, 1);
	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kActive);
	CHECK(!launcher.PlaysLanding(0));

	// Stop queued during the fill-in.
	CLauncher stopping;
	SetUpLanding(stopping, CLauncher::kTransitionOff);
	stopping.SetFillInPresent(0, 2, true);
	OpenWith(stopping, 0, 2);
	PlayThrough(stopping, 0.0, kBar);
	Press(stopping);
	stopping.SetSelection(0, CLauncher::kSelectionStop);
	PlayThrough(stopping, kBar, kInterval + kBatch);
	CHECK(!stopping.PlaysLanding(0));
	CHECK(stopping.GetCVValue(0, 0) == 0.0);
}

void TestClipWithoutAFillInDoesNotLandAfterThePress() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	OpenWith(launcher, 0, 2);
	PlayThrough(launcher, 0.0, kBar);
	Press(launcher);
	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(!launcher.IsFillInPlaying());
	CHECK(!launcher.PlaysLanding(0));
}

void TestOneBarPatternPlaysTheLandingsPatternsForOneBar() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionA);
	launcher.SetLandingOneBarPattern(0, 2, true);
	LandOnRow2(launcher);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	PlayOnTo(launcher, kInterval, kInterval + kBar - kBatch);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);

	// From the second bar the clip's pattern; the rest of the landing goes on.
	PlayOnTo(launcher, kInterval + kBar - kBatch, kInterval + kBar);
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);
	CHECK(launcher.PlaysLanding(0));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, 7));

	// Switched off, the landing's pattern is back until the switch point.
	launcher.SetLandingOneBarPattern(0, 2, false);
	launcher.Advance(Playing(kInterval + kBar + kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
}

void TestOneBarPatternMakesNoDifferenceWithOneBarOrLess() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	launcher.SetLandingOneBarPattern(0, 2, true);
	launcher.SetLength(CLauncher::kLengthFirstBars);
	PlayThrough(launcher, 0.0, kBar / 4);
	launcher.SetSelection(0, 2);
	PlayThrough(launcher, kBar / 4, kBar + kBatch);
	CHECK(launcher.PlaysLanding(0));
	PlayOnTo(launcher, kBar, 2 * kBar - kBatch);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
}

void TestOneBarPatternSwitchInLandingEditing() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	// Not there in clip editing; in fill-in editing it is the fill-in's.
	launcher.SetFillInPresent(3, 6, true);
	launcher.SetSetup(CLauncher::SetupForClipEditing(3, 6));
	CHECK(IsUnlit(launcher.GetLight(7, 2)));
	launcher.SetSetup(CLauncher::SetupForFillInEditing(3, 6));
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kDim, CLauncher::kColourRed));
	launcher.SetFillInOneBarPattern(3, 6, true);
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kVibrant, CLauncher::kColourGreen));
	launcher.SetFillInPresent(3, 6, false);
	CHECK(IsUnlit(launcher.GetLight(7, 2)));

	// In landing editing only while there is a landing, lit like SET/CLEAR.
	launcher.SetSetup(CLauncher::SetupForLandingEditing(3, 6));
	CHECK(IsUnlit(launcher.GetLight(7, 2)));
	launcher.SetLandingPresent(3, 6, true);
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kDim, CLauncher::kColourRed));
	launcher.SetLandingOneBarPattern(3, 6, true);
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(launcher.GetLaunchLabelsFrame() == 6);
}

void TestFillInOneBarPatternPlaysInTheLastBar() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetFillInOneBarPattern(0, 1, true);
	PlayThrough(launcher, 0.0, kBar);
	Press(launcher);
	launcher.Advance(Playing(kBar));
	// The fill-in plays, but its patterns wait for the last bar.
	CHECK(launcher.IsFillInPlaying());
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kFlashing, 7));
	launcher.Advance(Playing(kBar * 3 - kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
	launcher.Advance(Playing(kBar * 3));
	CHECK(launcher.GetCVValue(0, 0) == 6.0 / 8);
	launcher.Advance(Playing(kInterval - kBatch / 2));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);

	// Pressed within the last bar, from the press.
	CLauncher late;
	SetUpFillIns(late);
	late.SetFillInOneBarPattern(0, 1, true);
	PlayThrough(late, 0.0, kBar * 3.5);
	Press(late);
	late.Advance(Playing(kBar * 3.5));
	CHECK(late.GetCVValue(0, 0) == 6.0 / 8);

	// With one bar or less it makes no difference.
	CLauncher short_;
	SetUpFillIns(short_);
	short_.SetFillInOneBarPattern(0, 1, true);
	short_.SetLength(CLauncher::kLengthFirstBars);
	short_.Advance(Playing(kBar / 4));
	Press(short_);
	short_.Advance(Playing(kBar / 4 + kBatch));
	CHECK(short_.GetCVValue(0, 0) == 6.0 / 8);
}

// Launches row iRow on track 1, as a press of its launch button does.
void Launch(CLauncher& iLauncher, int iRow) {
	iLauncher.SetSelection(0, iRow);
	iLauncher.SetRelaunchPressed(0, true);
	iLauncher.SetRelaunchPressed(0, false);
}

void TestRelaunchedClipLandsAtTheNextSwitchPoint() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	OpenWith(launcher, 0, 2);
	PlayThrough(launcher, 0.0, kBar);
	Launch(launcher, 2);
	launcher.Advance(Playing(kBar));
	CHECK(launcher.IsRelaunched(0));
	// It flashes in the landing's colour, and plays on as before.
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kFlashing, 7));
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);
	PlayThrough(launcher, kBar + kBatch, kInterval);
	CHECK(!launcher.PlaysLanding(0));
	launcher.Advance(Playing(kInterval));
	CHECK(launcher.PlaysLanding(0));
	CHECK(!launcher.IsRelaunched(0));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, 7));
}

void TestRelaunchCancelsWhatIsQueued() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	OpenWith(launcher, 0, 2);
	PlayThrough(launcher, 0.0, kBar);
	Launch(launcher, 1);
	launcher.Advance(Playing(kBar));
	CHECK(!launcher.IsRelaunched(0));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kQueued);
	// Launching the active clip again takes the queued one back, and lands.
	Launch(launcher, 2);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.IsRelaunched(0));
	CHECK(launcher.GetButtonState(0, 1) == CLauncher::kOff);
	PlayThrough(launcher, kBar + 2 * kBatch, kInterval + kBatch);
	CHECK(launcher.PlaysLanding(0));
}

void TestQueueingTakesARelaunchBack() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	OpenWith(launcher, 0, 2);
	PlayThrough(launcher, 0.0, kBar);
	Launch(launcher, 2);
	launcher.Advance(Playing(kBar));
	Launch(launcher, CLauncher::kSelectionStop);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(!launcher.IsRelaunched(0));
	// Choosing the clip again by its selection alone, as automation of the
	// selection might, does not relaunch it.
	launcher.SetSelection(0, 2);
	PlayThrough(launcher, kBar + 2 * kBatch, kInterval + kBatch);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(!launcher.PlaysLanding(0));
}

void TestNoRelaunchWithoutALandingOrSwitchPoint() {
	// A clip without a landing does not flash, and does not land.
	CLauncher plain;
	FillGrid(plain);
	OpenWith(plain, 0, 2);
	PlayThrough(plain, 0.0, kBar);
	Launch(plain, 2);
	plain.Advance(Playing(kBar));
	CHECK(IsLight(plain.GetLight(0, 2), CLauncher::kVibrant, CLauncher::DefaultColour(0)));
	PlayThrough(plain, kBar + kBatch, kInterval + kBatch);
	CHECK(!plain.PlaysLanding(0));

	// With the length immediate.
	CLauncher immediate;
	SetUpLanding(immediate, CLauncher::kTransitionOff);
	immediate.SetLength(CLauncher::kLengthImmediate);
	OpenWith(immediate, 0, 2);
	Launch(immediate, 2);
	immediate.Advance(Playing(kBar));
	CHECK(!immediate.IsRelaunched(0));

	// A clip that becomes active while the transport is stopped has not been
	// relaunched.
	CLauncher stopped;
	SetUpLanding(stopped, CLauncher::kTransitionOff);
	Launch(stopped, 2);
	stopped.Advance(Stopped(kBar));
	CHECK(stopped.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(!stopped.IsRelaunched(0));
}

void TestHoldingTheRelaunchPressRelaunchesOnlyOnce() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionOff);
	OpenWith(launcher, 0, 2);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetRelaunchPressed(0, true);
	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(launcher.PlaysLanding(0));
	PlayThrough(launcher, kInterval + kBatch, 2 * kInterval + kBatch);
	CHECK(!launcher.IsRelaunched(0));
	CHECK(!launcher.PlaysLanding(0));
}

void TestDuplicateModeStates() {
	// Source picking, then destination picking for each launch button and
	// each scene, after clear mode.
	CHECK(CLauncher::kSetupSourcePicking == CLauncher::kSetupClearMode + 1);
	CHECK(CLauncher::kSetupQuantiseMode == 396);
	CHECK(CLauncher::kSetupQuantiseSetup == 397);
	// Then clear mode and duplicate mode once more, with patterns.
	CHECK(CLauncher::kSetupClearModeWithPatterns == 398);
	CHECK(CLauncher::kSetupSourcePickingWithPatterns == 399);
	CHECK(CLauncher::SetupForClipDestinationPicking(0, 1, true) == 400);
	CHECK(CLauncher::SetupForClipDestinationPicking(7, 8, true) == 463);
	CHECK(CLauncher::SetupForSceneDestinationPicking(1, true) == 464);
	CHECK(CLauncher::SetupForSceneDestinationPicking(8, true) == 471);
	CHECK(CLauncher::kSetupCount == 472);
	CHECK(CLauncher::SourceButton(CLauncher::SetupForClipDestinationPicking(7, 8, true)) == CLauncher::ButtonIndex(7, 8));
	CHECK(CLauncher::SourceScene(CLauncher::SetupForSceneDestinationPicking(8, true)) == 8);
	CHECK(CLauncher::IsDuplicateMode(471) && CLauncher::IsSourcePicking(399) && CLauncher::IsClearMode(398));
	CHECK(CLauncher::WithPatterns(398) && CLauncher::WithPatterns(471) && !CLauncher::WithPatterns(397) && !CLauncher::WithPatterns(322));
	CHECK(!CLauncher::IsSetupMode(398) && !CLauncher::IsSetupMode(471));
	CHECK(CLauncher::SetupForClipDestinationPicking(0, 1) == 324);
	CHECK(CLauncher::SetupForClipDestinationPicking(7, 8) == 387);
	CHECK(CLauncher::SetupForSceneDestinationPicking(1) == 388);
	CHECK(CLauncher::SetupForSceneDestinationPicking(8) == 395);

	CHECK(!CLauncher::IsDuplicateMode(CLauncher::kSetupLaunchMode));
	CHECK(!CLauncher::IsDuplicateMode(CLauncher::kSetupClearMode));
	CHECK(CLauncher::IsDuplicateMode(CLauncher::kSetupSourcePicking));
	CHECK(CLauncher::IsDuplicateMode(CLauncher::kSetupQuantiseMode - 1));
	CHECK(!CLauncher::IsDuplicateMode(CLauncher::kSetupQuantiseMode));

	// Duplicate mode is not part of setup mode.
	CHECK(CLauncher::IsSetupMode(CLauncher::kSetupClipPicking));
	CHECK(CLauncher::IsSetupMode(CLauncher::SetupForLandingEditing(7, 8)));
	CHECK(!CLauncher::IsSetupMode(CLauncher::kSetupLaunchMode));
	CHECK(!CLauncher::IsSetupMode(CLauncher::kSetupSourcePicking));
	CHECK(!CLauncher::IsSetupMode(CLauncher::SetupForClipDestinationPicking(2, 4)));
	CHECK(!CLauncher::IsLandingEditing(CLauncher::kSetupSourcePicking));
	CHECK(CLauncher::PickedButton(CLauncher::SetupForClipDestinationPicking(2, 4)) == -1);

	// The source of destination picking.
	CHECK(CLauncher::SourceButton(CLauncher::SetupForClipDestinationPicking(2, 4)) == CLauncher::ButtonIndex(2, 4));
	CHECK(CLauncher::SourceScene(CLauncher::SetupForClipDestinationPicking(2, 4)) == 0);
	CHECK(CLauncher::SourceButton(CLauncher::SetupForSceneDestinationPicking(5)) == -1);
	CHECK(CLauncher::SourceScene(CLauncher::SetupForSceneDestinationPicking(5)) == 5);
	CHECK(CLauncher::SourceButton(CLauncher::kSetupSourcePicking) == -1);
	CHECK(CLauncher::SourceScene(CLauncher::kSetupSourcePicking) == 0);

	// The last state of duplicate mode is a setup state like any other.
	CLauncher launcher;
	launcher.SetSetup(CLauncher::kSetupQuantiseMode - 1);
	CHECK(launcher.GetModeColour() == CLauncher::kModeFuchsia);
}

// A launcher with clips in track 3, row 4 (blue), track 6, row 4 and track 1,
// row 7, with track 3 playing, in the first quaver of a beat.
CLauncher DuplicateLauncher(int iSetup) {
	CLauncher launcher;
	launcher.SetClipPresent(2, 4, true);
	launcher.SetClipColour(2, 4, CLauncher::kColourBlue);
	launcher.SetClipPresent(5, 4, true);
	launcher.SetClipPresent(0, 7, true);
	launcher.SetSelection(2, 4);
	launcher.Open();
	launcher.SetSetup(iSetup);
	launcher.Advance(Playing(100));
	return launcher;
}

bool HoldsDuplicateClip(int iTrack, int iRow) {
	return (iTrack == 2 && iRow == 4) || (iTrack == 5 && iRow == 4) || (iTrack == 0 && iRow == 7);
}

int DuplicateClipColour(int iTrack) {
	return iTrack == 2 ? CLauncher::kColourBlue : CLauncher::DefaultColour(iTrack);
}

void TestSourcePickingLightsWhatThereIsToCopy() {
	const CLauncher launcher = DuplicateLauncher(CLauncher::kSetupSourcePicking);

	// Launch buttons that hold a clip flash in its colour; empty ones are
	// unlit.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			if (HoldsDuplicateClip(track, row)) {
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kFlashing, DuplicateClipColour(track)));
			}
			else {
				CHECK(IsUnlit(launcher.GetLight(track, row)));
			}
		}
	}
	// The scene buttons of scenes that hold a clip flash fuchsia, instead of
	// the interval meter.
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		if (scene == 4 || scene == 7) {
			CHECK(IsLight(launcher.GetSceneLight(scene), CLauncher::kFlashing, CLauncher::kColourFuchsia));
		}
		else {
			CHECK(IsUnlit(launcher.GetSceneLight(scene)));
		}
	}
	// Flashing fuchsia is light value 3 * 12 + 3; the scene buttons' film
	// strip shows vibrant fuchsia in the first quaver.
	CHECK(launcher.GetSceneLightValue(4) == 39);
	CHECK(launcher.GetSceneLightFrame(4) == 2 + 2 * CLauncher::kColourFuchsia);
}

void TestClipDestinationPickingLightsTheDestinations() {
	const CLauncher launcher = DuplicateLauncher(CLauncher::SetupForClipDestinationPicking(2, 4));

	// The source stands still, in its colour; every other launch button
	// flashes, in its clip's colour or, if empty, in white.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			if (track == 2 && row == 4) {
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kVibrant, CLauncher::kColourBlue));
			}
			else if (HoldsDuplicateClip(track, row)) {
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kFlashing, DuplicateClipColour(track)));
			}
			else {
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kFlashing, CLauncher::kColourWhite));
			}
		}
	}
	// The scene buttons are unlit: a scene is no destination for a launch
	// button.
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		CHECK(IsUnlit(launcher.GetSceneLight(scene)));
	}
}

void TestSceneDestinationPickingLightsTheDestinations() {
	const CLauncher launcher = DuplicateLauncher(CLauncher::SetupForSceneDestinationPicking(4));

	// The launch buttons are unlit.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			CHECK(IsUnlit(launcher.GetLight(track, row)));
		}
	}
	// The source scene stands still in fuchsia; every other scene flashes
	// fuchsia, with clips or without.
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		const CLauncher::EBrightness brightness = scene == 4 ? CLauncher::kVibrant : CLauncher::kFlashing;
		CHECK(IsLight(launcher.GetSceneLight(scene), brightness, CLauncher::kColourFuchsia));
	}
}

void TestDuplicateModeWearsFuchsia() {
	const int steps[] = { CLauncher::kSetupSourcePicking, CLauncher::SetupForClipDestinationPicking(2, 4), CLauncher::SetupForSceneDestinationPicking(4) };
	for (int step : steps) {
		const CLauncher launcher = DuplicateLauncher(step);
		CHECK(launcher.GetModeColour() == CLauncher::kModeFuchsia);
		// The back button leads back to launch mode, in white.
		CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourWhite));
		CHECK(launcher.GetBackLabelFrame() == 1);
		// Nothing of setup mode is lit.
		CHECK(IsUnlit(launcher.GetForwardLight()));
		CHECK(launcher.GetLaunchLabelsFrame() == 0);
		CHECK(launcher.GetTransitionDiagramsFrame() == 0);
		for (int output = 0; output < CLauncher::kOutputCount; ++output) {
			CHECK(launcher.GetOutputLabelsFrame(output) == 0);
		}
		// The duplicate button and its caption are fuchsia.
		CHECK(IsLight(launcher.GetDuplicateLight(), CLauncher::kVibrant, CLauncher::kColourFuchsia));
		CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsDuplicateMode);
	}
}

void TestDuplicateButtonLights() {
	CLauncher launcher;
	CHECK(IsLight(launcher.GetDuplicateLight(), CLauncher::kDim, CLauncher::kColourWhite));
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsLaunchModeNoQuantise);

	// In setup mode and clear mode it does nothing, so it is dark, with its
	// caption dark grey.
	const int steps[] = { CLauncher::kSetupClipPicking, CLauncher::SetupForClipEditing(2, 4), CLauncher::SetupForFillInEditing(2, 4), CLauncher::SetupForLandingEditing(2, 4), CLauncher::kSetupClearMode };
	for (int step : steps) {
		launcher.SetSetup(step);
		CHECK(IsUnlit(launcher.GetDuplicateLight()));
		CHECK(launcher.GetSideButtonsFrame() == (step == CLauncher::kSetupClearMode ? CLauncher::kSideButtonsClearMode : CLauncher::kSideButtonsElsewhere));
	}
}

// Track 1 is stopped; the clip in row 2 plays pattern 2 and unipolar value 6
// on output B, and holds an intro with pattern 8, unipolar value 0 and
// transition iTransition on output B, in colour 4.
void SetUpIntro(CLauncher& iLauncher, int iTransition) {
	FillGrid(iLauncher);
	iLauncher.SetClipPattern(0, 2, 0, 1);
	iLauncher.SetClipUnipolar(0, 2, kOutputB, 6 * kStep);
	iLauncher.SetIntroPresent(0, 2, true);
	iLauncher.SetIntroPattern(0, 2, 0, 7);
	iLauncher.SetIntroUnipolar(0, 2, kOutputB, 0);
	iLauncher.SetIntroTransition(0, 2, kOutputB, iTransition);
	iLauncher.SetIntroColour(0, 2, 4);
	OpenWith(iLauncher, 0, CLauncher::kSelectionStop);
}

// Plays the first bar, then queues row 2.
void QueueRow2(CLauncher& iLauncher) {
	PlayThrough(iLauncher, 0.0, kBar);
	iLauncher.SetSelection(0, 2);
	iLauncher.Advance(Playing(kBar));
}

void TestIntroPlaysFromTheQueueUntilTheSwitchPoint() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	QueueRow2(launcher);
	CHECK(launcher.PlaysIntro(0));
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kQueued);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	CHECK(launcher.GetLight(0, 2).fBrightness == CLauncher::kFlashing);
	CHECK(launcher.GetLight(0, 2).fColour == 4);
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kDim, CLauncher::DefaultColour(0)));

	// Without a transition it holds the intro's value, then the clip takes
	// over at the switch point.
	PlayOnTo(launcher, kBar, kInterval - kBatch);
	CHECK(launcher.PlaysIntro(0));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	launcher.Advance(Playing(kInterval));
	CHECK(!launcher.PlaysIntro(0));
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, CLauncher::DefaultColour(0)));
}

void TestNoIntroWhileAnotherClipIsActive() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	OpenWith(launcher, 0, 1);
	QueueRow2(launcher);
	CHECK(!launcher.PlaysIntro(0));
	CHECK(launcher.GetCVValue(0, 0) == 1.0 / 8);
	CHECK(launcher.GetLight(0, 2).fColour == CLauncher::DefaultColour(0));
}

void TestNoIntroWithoutASwitchPointToWaitFor() {
	// While the transport is stopped, the clip becomes active at once.
	CLauncher stopped;
	SetUpIntro(stopped, CLauncher::kTransitionOff);
	stopped.Advance(Stopped(kBar));
	stopped.SetSelection(0, 2);
	stopped.Advance(Stopped(kBar));
	CHECK(!stopped.PlaysIntro(0));
	CHECK(stopped.GetButtonState(0, 2) == CLauncher::kActive);

	// Likewise with the length immediate.
	CLauncher immediate;
	SetUpIntro(immediate, CLauncher::kTransitionOff);
	immediate.SetLength(CLauncher::kLengthImmediate);
	QueueRow2(immediate);
	CHECK(!immediate.PlaysIntro(0));
	CHECK(immediate.GetCVValue(0, 0) == 2.0 / 8);
}

void TestIntroTransitionAMovesFromTheQueue() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionA);
	QueueRow2(launcher);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	const double halfway = kBar + (kInterval - kBar) / 2;
	PlayOnTo(launcher, kBar, halfway);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestIntroTransitionBStartsSlowly() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionB);
	QueueRow2(launcher);
	const double halfway = kBar + (kInterval - kBar) / 2;
	PlayOnTo(launcher, kBar, halfway);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), CLauncher::TransitionCurve(CLauncher::kTransitionB, 0.5)));
	CHECK(launcher.GetCVValue(0, kOutputB) < 0.5);
}

void TestIntroTransitionCMovesOnlyInTheLastBar() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionC);
	QueueRow2(launcher);
	PlayOnTo(launcher, kBar, kInterval - kBar);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	PlayOnTo(launcher, kInterval - kBar, kInterval - kBar / 2);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestIntroMovesTowardsTheLanding() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionA);
	launcher.SetLandingPresent(0, 2, true);
	launcher.SetLandingUnipolar(0, 2, kOutputB, 3 * kStep);
	QueueRow2(launcher);
	const double halfway = kBar + (kInterval - kBar) / 2;
	PlayOnTo(launcher, kBar, halfway);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.25));
	// The landing takes over at the switch point.
	PlayOnTo(launcher, halfway, kInterval);
	CHECK(launcher.PlaysLanding(0));
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.5);
}

void TestIntroOneBarPatternPlaysInTheLastBar() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionA);
	launcher.SetIntroOneBarPattern(0, 2, true);
	QueueRow2(launcher);
	// Before the last bar the pattern outputs emit nothing, while the values
	// move already.
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	PlayOnTo(launcher, kBar, kInterval - kBar - kBatch);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) > 0.0);
	PlayOnTo(launcher, kInterval - kBar - kBatch, kInterval - kBar);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetLight(0, 2).fColour == 4);

	// Queued within the last bar, it plays from the queue.
	CLauncher late;
	SetUpIntro(late, CLauncher::kTransitionOff);
	late.SetIntroOneBarPattern(0, 2, true);
	PlayThrough(late, 0.0, kInterval - kBar / 2);
	late.SetSelection(0, 2);
	late.Advance(Playing(kInterval - kBar / 2));
	CHECK(late.GetCVValue(0, 0) == 8.0 / 8);
}

void TestMutedTrackPlaysNoIntroPattern() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	launcher.SetIntroUnipolar(0, 2, kOutputB, 3 * kStep);
	QueueRow2(launcher);
	PressMute(launcher, 0);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.IsMuted(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.5);
}

void TestTakingTheClipBackDropsTheIntro() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	launcher.SetIntroUnipolar(0, 2, kOutputB, 3 * kStep);
	QueueRow2(launcher);
	PlayOnTo(launcher, kBar, 2 * kBar);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.5);

	// Stop: the pattern outputs emit nothing and the others hold their value.
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	launcher.Advance(Playing(2 * kBar + kBatch));
	CHECK(!launcher.PlaysIntro(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.5);
	PlayOnTo(launcher, 2 * kBar + kBatch, kInterval + kBar);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.5);
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kDim, CLauncher::DefaultColour(0)));

	// Queueing the clip again starts the intro over.
	launcher.SetSelection(0, 2);
	launcher.Advance(Playing(kInterval + kBar + kBatch));
	CHECK(launcher.PlaysIntro(0));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
}

void TestQueueingAnotherClipPlaysItsIntroInstead() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	launcher.SetIntroPresent(0, 3, true);
	launcher.SetIntroPattern(0, 3, 0, 4);
	launcher.SetIntroUnipolar(0, 3, kOutputB, 6 * kStep);
	QueueRow2(launcher);
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.PlaysIntro(0));
	CHECK(launcher.GetCVValue(0, 0) == 5.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);

	// One without an intro waits with what was emitted.
	launcher.SetSelection(0, 4);
	launcher.Advance(Playing(kBar + 2 * kBatch));
	CHECK(!launcher.PlaysIntro(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestJumpingDropsTheIntro() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	launcher.SetIntroUnipolar(0, 2, kOutputB, 3 * kStep);
	QueueRow2(launcher);
	launcher.Advance(Playing(kBar + kBatch));
	launcher.Advance(Playing(2 * kBar));
	CHECK(!launcher.PlaysIntro(0));
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kQueued);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.5);
	CHECK(launcher.GetLight(0, 2).fColour == CLauncher::DefaultColour(0));
}

void TestChangesToTheIntroTakeEffectAtOnce() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	launcher.SetIntroPresent(0, 2, false);
	QueueRow2(launcher);
	CHECK(!launcher.PlaysIntro(0));
	launcher.SetIntroPresent(0, 2, true);
	launcher.Advance(Playing(kBar + kBatch));
	CHECK(launcher.PlaysIntro(0));
	launcher.SetIntroPattern(0, 2, 0, 5);
	launcher.SetIntroUnipolar(0, 2, kOutputB, 6 * kStep);
	launcher.Advance(Playing(kBar + 2 * kBatch));
	CHECK(launcher.GetCVValue(0, 0) == 6.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 1.0);
}

void TestNewIntroAndOutroHaveThePatternOfTheirClipInWhite() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(3, 6));
	launcher.SetIntroPresent(3, 6, true);
	CHECK(IsLight(launcher.GetLight(5, 3), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::kColourWhite));
	launcher.SetSetup(CLauncher::SetupForOutroEditing(3, 6));
	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kDim, CLauncher::kColourRed));
	CHECK(IsUnlit(launcher.GetLight(0, 1)));
	launcher.SetOutroPresent(3, 6, true);
	CHECK(IsLight(launcher.GetLight(5, 3), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::kColourWhite));
}

void TestOneBarPatternSwitchInIntroAndOutroEditing() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 6, true);
	launcher.SetIntroPresent(3, 6, true);
	launcher.SetOutroPresent(3, 6, true);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(3, 6));
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kDim, CLauncher::kColourRed));
	launcher.SetIntroOneBarPattern(3, 6, true);
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kVibrant, CLauncher::kColourGreen));
	launcher.SetSetup(CLauncher::SetupForOutroEditing(3, 6));
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kDim, CLauncher::kColourRed));
	launcher.SetOutroOneBarPattern(3, 6, true);
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kVibrant, CLauncher::kColourGreen));
	// The output labels and transition diagrams are pink and turquoise.
	CHECK(launcher.GetOutputLabelsFrame(0) == 1 + 4 * CLauncher::kOutputLabelsFramesPerColour);
	CHECK(launcher.GetTransitionDiagramsFrame() == 5);
	launcher.SetSetup(CLauncher::SetupForIntroEditing(3, 6));
	CHECK(launcher.GetOutputLabelsFrame(0) == 1 + 3 * CLauncher::kOutputLabelsFramesPerColour);
	CHECK(launcher.GetTransitionDiagramsFrame() == 4);
}

// Track 1 plays the clip in row 2, with pattern 2 and unipolar value 6 on
// output B; it holds an outro with pattern 8, unipolar value 0 and
// transition iTransition on output B, in colour 4.
void SetUpOutro(CLauncher& iLauncher, int iTransition) {
	FillGrid(iLauncher);
	iLauncher.SetClipPattern(0, 2, 0, 1);
	iLauncher.SetClipUnipolar(0, 2, kOutputB, 6 * kStep);
	iLauncher.SetOutroPresent(0, 2, true);
	iLauncher.SetOutroPattern(0, 2, 0, 7);
	iLauncher.SetOutroUnipolar(0, 2, kOutputB, 0);
	iLauncher.SetOutroTransition(0, 2, kOutputB, iTransition);
	iLauncher.SetOutroColour(0, 2, 4);
	OpenWith(iLauncher, 0, 2);
}

// Queues stop in the first bar and plays on up to the switch point, at which
// the outro starts.
void StopRow2(CLauncher& iLauncher) {
	PlayThrough(iLauncher, 0.0, kBar);
	iLauncher.SetSelection(0, CLauncher::kSelectionStop);
	PlayThrough(iLauncher, kBar, kInterval);
	iLauncher.Advance(Playing(kInterval));
}

void TestOutroPlaysForOneSwitchIntervalAfterStop() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionOff);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	PlayThrough(launcher, kBar, kInterval);
	CHECK(!launcher.PlaysOutro(0));
	CHECK(launcher.GetCVValue(0, 0) == 2.0 / 8);

	launcher.Advance(Playing(kInterval));
	CHECK(launcher.PlaysOutro(0));
	CHECK(launcher.GetButtonState(0, CLauncher::kSelectionStop) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, 4));
	CHECK(launcher.GetStopLight(0) == CLauncher::kDim);

	// At the next switch point it is over: no pattern, and the outro's value
	// stays.
	PlayOnTo(launcher, kInterval, 2 * kInterval - kBatch);
	CHECK(launcher.PlaysOutro(0));
	launcher.Advance(Playing(2 * kInterval));
	CHECK(!launcher.PlaysOutro(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kDim, CLauncher::DefaultColour(0)));
	PlayOnTo(launcher, 2 * kInterval, 3 * kInterval + kBatch);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
}

void TestOutroTransitionAMovesFromWhatWasEmitted() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionA);
	StopRow2(launcher);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 1.0));
	PlayOnTo(launcher, kInterval, kInterval + kInterval / 2);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	PlayOnTo(launcher, kInterval + kInterval / 2, 2 * kInterval);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
}

void TestOutroTransitionBLeavesQuickly() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionB);
	StopRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kInterval / 2);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 1.0 - CLauncher::LandingCurve(CLauncher::kTransitionB, 0.5)));
	CHECK(launcher.GetCVValue(0, kOutputB) < 0.5);
}

void TestOutroTransitionCMovesOnlyInTheFirstBar() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionC);
	StopRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kBar / 2);
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
	PlayOnTo(launcher, kInterval + kBar / 2, kInterval + 2 * kBar);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.0);
	CHECK(launcher.PlaysOutro(0));
}

void TestOutroOneBarPatternPlaysInTheFirstBar() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionOff);
	launcher.SetOutroOneBarPattern(0, 2, true);
	StopRow2(launcher);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	PlayOnTo(launcher, kInterval, kInterval + kBar - kBatch);
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	PlayOnTo(launcher, kInterval + kBar - kBatch, kInterval + kBar);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.PlaysOutro(0));
	CHECK(IsLight(launcher.GetLight(0, 2), CLauncher::kVibrant, 4));
}

// Which column of the big display's value table is inverted for output
// iOutput of the shown clip, or -1.
int InvertedColumn(const CLauncher& iLauncher, int iOutput) {
	const CLauncher::TValueTable table = iLauncher.GetValueTable(iOutput);
	int inverted = -1;
	for (int column = 0; column < CLauncher::kTableColumnCount; ++column) {
		if (table.fColumns[column].fInverted) {
			CHECK(inverted == -1);
			inverted = column;
		}
	}
	return inverted;
}

// With Ableton Link, and at most tempos, a bar line falls inside a batch. A
// Player picks up the pattern for a bar only if it is there in the batch that
// reaches the bar line, as at a switch point, not in the batch after it.
void TestOneBarPatternsChangeInTheBatchThatReachesTheBarLine() {
	const double before = kBatch + kBatch / 2;
	const double across = kBatch / 2;

	CLauncher landing;
	SetUpLanding(landing, CLauncher::kTransitionOff);
	landing.SetLandingOneBarPattern(0, 2, true);
	LandOnRow2(landing);
	PlayOnTo(landing, kInterval, kInterval + kBar - before);
	CHECK(landing.GetCVValue(0, 0) == 8.0 / 8);
	landing.Advance(Playing(kInterval + kBar - across));
	CHECK(landing.GetCVValue(0, 0) == 2.0 / 8);
	CHECK(InvertedColumn(landing, 0) == 0);

	CLauncher fillIn;
	SetUpFillIns(fillIn);
	fillIn.SetFillInOneBarPattern(0, 1, true);
	PlayThrough(fillIn, 0.0, kBar);
	Press(fillIn);
	fillIn.Advance(Playing(kBar));
	fillIn.Advance(Playing(kBar * 3 - before));
	CHECK(fillIn.GetCVValue(0, 0) == 3.0 / 8);
	fillIn.Advance(Playing(kBar * 3 - across));
	CHECK(fillIn.GetCVValue(0, 0) == 6.0 / 8);
	CHECK(InvertedColumn(fillIn, 0) == 1);

	CLauncher intro;
	SetUpIntro(intro, CLauncher::kTransitionOff);
	intro.SetIntroOneBarPattern(0, 2, true);
	QueueRow2(intro);
	PlayOnTo(intro, kBar, kInterval - kBar - before);
	CHECK(intro.GetCVValue(0, 0) == 0.0);
	intro.Advance(Playing(kInterval - kBar - across));
	CHECK(intro.GetCVValue(0, 0) == 8.0 / 8);

	CLauncher outro;
	SetUpOutro(outro, CLauncher::kTransitionOff);
	outro.SetOutroOneBarPattern(0, 2, true);
	StopRow2(outro);
	PlayOnTo(outro, kInterval, kInterval + kBar - before);
	CHECK(outro.GetCVValue(0, 0) == 8.0 / 8);
	outro.Advance(Playing(kInterval + kBar - across));
	CHECK(outro.GetCVValue(0, 0) == 0.0);
}

void TestNoOutroWhenAnotherClipTakesOver() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionOff);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetSelection(0, 3);
	PlayThrough(launcher, kBar, kInterval + kBatch);
	CHECK(!launcher.PlaysOutro(0));
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);
}

void TestNoOutroWithoutASwitchPoint() {
	// Emptying the active launch button stops at once, with 0 everywhere.
	CLauncher emptied;
	SetUpOutro(emptied, CLauncher::kTransitionOff);
	PlayThrough(emptied, 0.0, kBar);
	emptied.SetClipPresent(0, 2, false);
	emptied.Advance(Playing(kBar));
	CHECK(!emptied.PlaysOutro(0));
	CHECK(emptied.GetCVValue(0, 0) == 0.0);
	CHECK(emptied.GetCVValue(0, kOutputB) == 0.0);

	// Stopping while the transport is stopped.
	CLauncher stopped;
	SetUpOutro(stopped, CLauncher::kTransitionOff);
	stopped.Advance(Stopped(kBar));
	stopped.SetSelection(0, CLauncher::kSelectionStop);
	stopped.Advance(Stopped(kBar));
	CHECK(!stopped.PlaysOutro(0));
	CHECK(stopped.GetCVValue(0, kOutputB) == 1.0);

	// With the length immediate.
	CLauncher immediate;
	SetUpOutro(immediate, CLauncher::kTransitionOff);
	immediate.SetLength(CLauncher::kLengthImmediate);
	PlayThrough(immediate, 0.0, kBar);
	immediate.SetSelection(0, CLauncher::kSelectionStop);
	immediate.Advance(Playing(kBar));
	CHECK(!immediate.PlaysOutro(0));
	CHECK(immediate.GetCVValue(0, kOutputB) == 1.0);
}

void TestOutroWaitsWhileTheTransportIsStopped() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionA);
	StopRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kInterval / 2);
	launcher.Advance(Stopped(kInterval + kInterval / 2));
	launcher.Advance(Stopped(kInterval + kInterval / 2));
	CHECK(launcher.PlaysOutro(0));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

void TestLaunchingDuringAnOutro() {
	// A clip without an intro takes over at the next switch point.
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionOff);
	StopRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kBar);
	launcher.SetSelection(0, 3);
	launcher.Advance(Playing(kInterval + kBar + kBatch));
	CHECK(launcher.PlaysOutro(0));
	CHECK(launcher.GetCVValue(0, 0) == 8.0 / 8);
	CHECK(launcher.GetLight(0, 3).fBrightness == CLauncher::kFlashing);
	PlayOnTo(launcher, kInterval + kBar + kBatch, 2 * kInterval);
	CHECK(!launcher.PlaysOutro(0));
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8);

	// One with an intro cuts the outro short.
	CLauncher intro;
	SetUpOutro(intro, CLauncher::kTransitionOff);
	intro.SetIntroPresent(0, 3, true);
	intro.SetIntroPattern(0, 3, 0, 4);
	intro.SetIntroUnipolar(0, 3, kOutputB, 3 * kStep);
	StopRow2(intro);
	PlayOnTo(intro, kInterval, kInterval + kBar);
	intro.SetSelection(0, 3);
	intro.Advance(Playing(kInterval + kBar + kBatch));
	CHECK(!intro.PlaysOutro(0));
	CHECK(intro.PlaysIntro(0));
	CHECK(intro.GetCVValue(0, 0) == 5.0 / 8);
	CHECK(intro.GetCVValue(0, kOutputB) == 0.5);
	CHECK(IsLight(intro.GetLight(0, 2), CLauncher::kDim, CLauncher::DefaultColour(0)));

	// Choosing stop again changes nothing.
	CLauncher again;
	SetUpOutro(again, CLauncher::kTransitionOff);
	StopRow2(again);
	again.SetSelection(0, CLauncher::kSelectionStop);
	again.Advance(Playing(kInterval + kBatch));
	CHECK(again.PlaysOutro(0));
}

void TestJumpingDropsTheOutro() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionA);
	StopRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kInterval / 2);
	const double held = launcher.GetCVValue(0, kOutputB);
	launcher.Advance(Playing(kBar));
	CHECK(!launcher.PlaysOutro(0));
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	CHECK(launcher.GetCVValue(0, kOutputB) == held);
}

void TestOutroLiesOverAFillInAndALanding() {
	// What the fill-in emitted is where the outro starts from.
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionA);
	launcher.SetFillInPresent(0, 2, true);
	launcher.SetFillInUnipolar(0, 2, kOutputB, 3 * kStep);
	PlayThrough(launcher, 0.0, kBar);
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	launcher.SetFillInPressed(true);
	PlayThrough(launcher, kBar, kInterval);
	CHECK(launcher.GetCVValue(0, kOutputB) == 0.5);
	launcher.Advance(Playing(kInterval));
	CHECK(launcher.PlaysOutro(0));
	CHECK(Near(launcher.GetCVValue(0, kOutputB), 0.5));
}

// The four settings of a CV output are one number, every combination its own.
// The big display's shown clip is the clip launched last.
void TestShownClipIsTheClipLaunchedLast() {
	CLauncher launcher;
	launcher.SetClipPresent(1, 3, true);
	launcher.SetClipPresent(2, 5, true);
	CHECK(launcher.GetShownButton() == -1);

	// At the moment of the selection, not at the switch point.
	launcher.Advance(Playing(kBatch));
	launcher.SetSelection(1, 3);
	launcher.Advance(Playing(kBatch * 2));
	CHECK(launcher.GetButtonState(1, 3) == CLauncher::kQueued);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));

	launcher.SetSelection(2, 5);
	launcher.Advance(Playing(kBatch * 3));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));

	// Stop and an empty launch button change nothing.
	launcher.SetSelection(2, CLauncher::kSelectionStop);
	launcher.Advance(Playing(kBatch * 4));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));
	launcher.SetSelection(1, 4);
	launcher.Advance(Playing(kBatch * 5));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));

	// Launching the clip that is selected already is a relaunch press.
	launcher.SetSelection(1, 3);
	launcher.Advance(Playing(kBatch * 6));
	launcher.SetSelection(2, 5);
	launcher.Advance(Playing(kBatch * 7));
	launcher.SetRelaunchPressed(1, true);
	launcher.Advance(Playing(kBatch * 8));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));
}

void TestSceneButtonShowsTheLeftmostClip() {
	CLauncher launcher;
	launcher.SetClipPresent(3, 2, true);
	launcher.SetClipPresent(6, 2, true);
	// A scene press writes eight selections; tracks 1 to 3 have no clip there.
	for (int track = CLauncher::kTrackCount - 1; track >= 0; --track) {
		launcher.SetSelection(track, 2);
		launcher.SetRelaunchPressed(track, true);
	}
	launcher.Advance(Playing(kBatch));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(3, 2));
}

void TestShownClipInSetupMode() {
	CLauncher launcher;
	launcher.SetClipPresent(1, 3, true);
	launcher.SetSelection(1, 3);
	launcher.Advance(Playing(kBatch));

	// Clip picking, clear mode and duplicate mode show the clip launched last.
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));
	launcher.SetSetup(CLauncher::kSetupSourcePicking);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));
	launcher.SetSetup(CLauncher::SetupForClipDestinationPicking(5, 5));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));

	// The editing steps show the launch button being set up, empty or not.
	launcher.SetSetup(CLauncher::SetupForClipEditing(4, 7));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(4, 7));
	launcher.SetSetup(CLauncher::SetupForLandingEditing(4, 7));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(4, 7));
	launcher.SetSetup(CLauncher::SetupForOutroEditing(4, 7));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(4, 7));

	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));
}

// A show press makes a clip the shown clip without launching it.
void TestAShowPressShowsAClipWithoutLaunchingIt() {
	CLauncher launcher;
	launcher.SetClipPresent(1, 3, true);
	launcher.SetClipPresent(1, 5, true);
	launcher.SetClipPresent(2, 5, true);
	launcher.SetSelection(1, 3);
	launcher.Advance(Playing(kBatch));
	const int stateBefore = launcher.GetButtonState(2, 5);

	launcher.Show(CLauncher::ButtonIndex(2, 5));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));
	launcher.Advance(Playing(kBatch * 2));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));
	CHECK(launcher.GetButtonState(2, 5) == stateBefore);

	// An empty launch button and a show press let go change nothing.
	launcher.Show(CLauncher::ButtonIndex(4, 4));
	launcher.Show(-1);
	launcher.Show(CLauncher::kButtonCount);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));

	// The next launch takes the big display back, and the next show press
	// has it again.
	launcher.SetSelection(1, 5);
	launcher.Advance(Playing(kBatch * 3));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 5));
	launcher.Show(CLauncher::ButtonIndex(2, 5));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));

	// A launch counts over a show press of the same batch.
	launcher.Show(CLauncher::ButtonIndex(2, 5));
	launcher.SetSelection(1, 3);
	launcher.Advance(Playing(kBatch * 4));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));

	// Only in launch mode; a clip shown there stays the shown clip.
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	launcher.Show(CLauncher::ButtonIndex(2, 5));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));
	launcher.SetSetup(CLauncher::kSetupClearMode);
	launcher.Show(CLauncher::ButtonIndex(2, 5));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(1, 3));
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	launcher.Show(CLauncher::ButtonIndex(2, 5));
	launcher.SetSetup(CLauncher::SetupForClipEditing(4, 7));
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 5));
}

// The shown clip is not saved: a song opens with what is playing.
void TestOpeningShowsTheLeftmostActiveClip() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 4, true);
	launcher.SetClipPresent(5, 1, true);
	launcher.SetSelection(5, 1);
	launcher.SetSelection(2, 4);
	launcher.SetSelection(0, 6);
	launcher.Open();
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 4));
	launcher.Advance(Stopped());
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(2, 4));

	CLauncher silent;
	silent.Open();
	CHECK(silent.GetShownButton() == -1);
}

// The value table of the big display, where the shown clip is being set up.
void TestValueTableShowsWhatIsSet() {
	CLauncher launcher;
	launcher.SetCVMode(2, 0, CLauncher::kCVModePattern);
	launcher.SetCVMode(2, 1, CLauncher::kCVModeUnipolar);
	launcher.SetCVMode(2, 2, CLauncher::kCVModeBipolar);
	launcher.SetClipPresent(2, 4, true);
	launcher.SetClipPattern(2, 4, 0, 6);
	launcher.SetClipUnipolar(2, 4, 1, 1 * kStep);
	launcher.SetClipBipolar(2, 4, 2, 1 * kStep);
	launcher.SetClipTransition(2, 4, 1, CLauncher::kTransitionB);
	launcher.SetLandingPresent(2, 4, true);
	launcher.SetLandingPattern(2, 4, 0, 2);
	launcher.SetLandingOneBarPattern(2, 4, true);
	launcher.SetLandingUnipolar(2, 4, 1, 5 * kStep);
	launcher.SetLandingBipolar(2, 4, 2, 5 * kStep);
	launcher.SetLandingTransition(2, 4, 2, CLauncher::kTransitionD);
	launcher.SetSetup(CLauncher::SetupForLandingEditing(2, 4));

	const CLauncher::TValueTable pattern = launcher.GetValueTable(0);
	CHECK(pattern.fCVMode == CLauncher::kCVModePattern);
	CHECK(pattern.fColumns[0].fPresent && pattern.fColumns[0].fValue == 7 && pattern.fColumns[0].fMark == 0);
	CHECK(pattern.fColumns[2].fPresent && pattern.fColumns[2].fValue == 3 && pattern.fColumns[2].fMark == 1);
	// A fill-in, intro or outro that is not there leaves its column blank.
	CHECK(!pattern.fColumns[1].fPresent && !pattern.fColumns[3].fPresent && !pattern.fColumns[4].fPresent);
	// The column being set up is inverted.
	CHECK(pattern.fColumns[2].fInverted && !pattern.fColumns[0].fInverted);

	// Values are tenths of what the labels say, cut off: 16.6 and 83.3.
	const CLauncher::TValueTable unipolar = launcher.GetValueTable(1);
	CHECK(unipolar.fCVMode == CLauncher::kCVModeUnipolar);
	CHECK(unipolar.fColumns[0].fValue == 166 && unipolar.fColumns[0].fMark == CLauncher::kTransitionB);
	CHECK(unipolar.fColumns[2].fValue == 833 && unipolar.fColumns[2].fMark == CLauncher::kTransitionOff);

	// -66.6 and +66.6.
	const CLauncher::TValueTable bipolar = launcher.GetValueTable(2);
	CHECK(bipolar.fCVMode == CLauncher::kCVModeBipolar);
	CHECK(bipolar.fColumns[0].fValue == -666);
	CHECK(bipolar.fColumns[2].fValue == 666 && bipolar.fColumns[2].fMark == CLauncher::kTransitionD);

	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 4));
	CHECK(launcher.GetValueTable(0).fColumns[0].fInverted && !launcher.GetValueTable(0).fColumns[2].fInverted);

	// Quarter steps: 16.6 becomes 20.8, 25 and 29.1; +66.6 becomes +75; -66.6
	// becomes -58.3, all cut off.
	launcher.SetClipUnipolar(2, 4, 1, 1 * kStep + 1);
	CHECK(launcher.GetValueTable(1).fColumns[0].fValue == 208);
	launcher.SetClipUnipolar(2, 4, 1, 1 * kStep + 2);
	CHECK(launcher.GetValueTable(1).fColumns[0].fValue == 250);
	launcher.SetClipUnipolar(2, 4, 1, 1 * kStep + 3);
	CHECK(launcher.GetValueTable(1).fColumns[0].fValue == 291);
	launcher.SetLandingBipolar(2, 4, 2, 5 * kStep + 1);
	CHECK(launcher.GetValueTable(2).fColumns[2].fValue == 750);
	launcher.SetClipBipolar(2, 4, 2, 1 * kStep + 1);
	CHECK(launcher.GetValueTable(2).fColumns[0].fValue == -583);
}

void TestValueTableOfAnEmptyLaunchButtonIsBlank() {
	CLauncher launcher;
	launcher.SetCVMode(0, 3, CLauncher::kCVModeBipolar);
	// No shown clip: the CV modes of the first track, and nothing else.
	CLauncher::TValueTable table = launcher.GetValueTable(3);
	CHECK(table.fCVMode == CLauncher::kCVModeBipolar);
	for (int column = 0; column < CLauncher::kTableColumnCount; ++column) {
		CHECK(!table.fColumns[column].fPresent && !table.fColumns[column].fInverted);
	}

	// A launch button keeps its fill-in while it is empty, but shows none.
	launcher.SetClipPresent(5, 2, true);
	launcher.SetFillInPresent(5, 2, true);
	launcher.SetClipPresent(5, 2, false);
	launcher.SetSetup(CLauncher::SetupForClipEditing(5, 2));
	table = launcher.GetValueTable(0);
	for (int column = 0; column < CLauncher::kTableColumnCount; ++column) {
		CHECK(!table.fColumns[column].fPresent && !table.fColumns[column].fInverted);
	}
}

// A clip that is shown without playing or being queued has the values set in
// every column, and none inverted.
void TestValueTableOfAClipThatIsOnlyShown() {
	CLauncher launcher;
	launcher.SetCVMode(0, 1, CLauncher::kCVModeUnipolar);
	launcher.SetCVMode(3, 1, CLauncher::kCVModeUnipolar);
	launcher.SetClipPresent(0, 1, true);
	launcher.SetClipUnipolar(0, 1, 1, 6 * kStep);
	launcher.SetClipPresent(0, 2, true);
	launcher.SetClipUnipolar(0, 2, 1, 3 * kStep);
	launcher.SetFillInPresent(0, 2, true);
	launcher.SetClipPresent(3, 4, true);
	launcher.SetClipUnipolar(3, 4, 1, 2 * kStep);
	launcher.SetSelection(0, 1);
	launcher.Open();
	launcher.Advance(Playing(0.0));
	PlayThrough(launcher, kBatch, kBar);
	CHECK(InvertedColumn(launcher, 1) == 0);
	CHECK(launcher.GetValueTable(1).fColumns[0].fValue == 1000);

	// Another clip of the playing track: its own value, not the 100 emitted.
	launcher.Show(CLauncher::ButtonIndex(0, 2));
	CHECK(InvertedColumn(launcher, 1) == -1);
	CHECK(launcher.GetValueTable(1).fColumns[0].fValue == 500);
	CHECK(launcher.GetValueTable(1).fColumns[1].fPresent);

	// A clip of a track that has played nothing: its own value, not the 0
	// emitted.
	launcher.Show(CLauncher::ButtonIndex(3, 4));
	CHECK(InvertedColumn(launcher, 1) == -1);
	CHECK(launcher.GetValueTable(1).fColumns[0].fValue == 333);

	// The playing clip, shown again, is inverted as after a launch.
	launcher.Show(CLauncher::ButtonIndex(0, 1));
	CHECK(InvertedColumn(launcher, 1) == 0);
	CHECK(launcher.GetValueTable(1).fColumns[0].fValue == 1000);
}

// In launch mode the inverted column is what the CV output emits, and shows
// the value emitted.
void TestValueTableFollowsWhatIsEmitted() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionA);
	launcher.Advance(Playing(0.0));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(0, 1));
	CHECK(InvertedColumn(launcher, 0) == 0);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 1);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[0].fValue == 0);

	// While row 2 is queued it is the shown clip, but row 1 is emitted:
	// nothing is inverted. Its clip column shows the value on its way there,
	// a third of the way after the second of four bars, and its own pattern.
	PlayThrough(launcher, kBatch, kBar);
	launcher.SetSelection(0, 2);
	PlayOnTo(launcher, kBar, kInterval / 2);
	CHECK(launcher.GetButtonState(0, 2) == CLauncher::kQueued);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(0, 2));
	CHECK(InvertedColumn(launcher, 0) == -1);
	CHECK(InvertedColumn(launcher, kOutputB) == -1);
	const int moving = launcher.GetValueTable(kOutputB).fColumns[0].fValue;
	CHECK(moving > 300 && moving < 370);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 2);

	// Once row 2 is active, its clip column is inverted.
	PlayOnTo(launcher, kInterval / 2, kInterval + kBatch);
	CHECK(InvertedColumn(launcher, 0) == 0);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[0].fValue == 1000);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 2);

	// A stopped track emits nothing of the shown clip, but goes on emitting
	// its last value.
	launcher.SetSelection(0, CLauncher::kSelectionStop);
	PlayOnTo(launcher, kInterval + kBatch, 2 * kInterval + kBatch);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(0, 2));
	CHECK(InvertedColumn(launcher, 0) == -1);
	CHECK(InvertedColumn(launcher, kOutputB) == -1);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[0].fValue == 1000);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 2);
}

void TestValueTableDuringAFillIn() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetFillInUnipolar(0, 1, kOutputB, 6 * kStep);
	launcher.SetFillInTransition(0, 1, kOutputB, CLauncher::kTransitionA);
	launcher.SetFillInUnipolar(0, 1, 2, 6 * kStep);
	launcher.SetFillInTransition(0, 1, 2, CLauncher::kTransitionC);
	PlayThrough(launcher, 0.0, kBar);
	CHECK(InvertedColumn(launcher, 0) == 0);
	Press(launcher);
	launcher.Advance(Playing(kBar));
	CHECK(InvertedColumn(launcher, 0) == 1);
	CHECK(launcher.GetValueTable(0).fColumns[1].fValue == 6);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 3);
	// Transition A has the CV output from the press, C only in the last bar.
	CHECK(InvertedColumn(launcher, kOutputB) == 1);
	CHECK(InvertedColumn(launcher, 2) == 0);
	PlayOnTo(launcher, kBar, kBar * 2.5);
	// Half way from the press to the switch point: between the values set.
	const int moving = launcher.GetValueTable(kOutputB).fColumns[1].fValue;
	CHECK(moving > 450 && moving < 550);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[0].fValue == 0);
	CHECK(InvertedColumn(launcher, 2) == 0);
	PlayOnTo(launcher, kBar * 2.5, kBar * 3.5);
	CHECK(InvertedColumn(launcher, 2) == 1);
	const int late = launcher.GetValueTable(2).fColumns[1].fValue;
	CHECK(late > 450 && late < 550);
	// Over at the switch point.
	PlayOnTo(launcher, kBar * 3.5, kInterval + kBatch);
	CHECK(InvertedColumn(launcher, 0) == 0);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
}

void TestValueTableWithAOneBarPatternFillIn() {
	CLauncher launcher;
	SetUpFillIns(launcher);
	launcher.SetFillInOneBarPattern(0, 1, true);
	PlayThrough(launcher, 0.0, kBar);
	Press(launcher);
	launcher.Advance(Playing(kBar));
	// The pattern output stays with the clip until the last bar, while the
	// other outputs are the fill-in's from the press.
	CHECK(InvertedColumn(launcher, 0) == 0);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 3);
	CHECK(InvertedColumn(launcher, kOutputB) == 1);
	launcher.Advance(Playing(kBar * 3));
	CHECK(InvertedColumn(launcher, 0) == 1);
	CHECK(launcher.GetValueTable(0).fColumns[1].fValue == 6);
}

void TestValueTableDuringALanding() {
	CLauncher launcher;
	SetUpLanding(launcher, CLauncher::kTransitionC);
	LandOnRow2(launcher);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(0, 2));
	CHECK(InvertedColumn(launcher, 0) == 2);
	CHECK(launcher.GetValueTable(0).fColumns[2].fValue == 8);
	CHECK(InvertedColumn(launcher, kOutputB) == 2);
	// Transition C gives the CV output back to the clip after the first bar.
	PlayOnTo(launcher, kInterval + kBatch, kInterval + kBar * 1.5);
	CHECK(InvertedColumn(launcher, 0) == 2);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[0].fValue == 1000);
	PlayOnTo(launcher, kInterval + kBar * 1.5, 2 * kInterval + kBatch);
	CHECK(InvertedColumn(launcher, 0) == 0);
}

void TestValueTableDuringAnIntro() {
	CLauncher launcher;
	SetUpIntro(launcher, CLauncher::kTransitionOff);
	launcher.SetIntroOneBarPattern(0, 2, true);
	QueueRow2(launcher);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(0, 2));
	CHECK(InvertedColumn(launcher, kOutputB) == 3);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[3].fValue == 0);
	// The one-bar pattern waits for the last bar; until then no pattern is
	// emitted, which the clip column says.
	CHECK(InvertedColumn(launcher, 0) == 0);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 0);
	PlayOnTo(launcher, kBar, kBar * 3);
	CHECK(InvertedColumn(launcher, 0) == 3);
	CHECK(launcher.GetValueTable(0).fColumns[3].fValue == 8);
	PlayOnTo(launcher, kBar * 3, kInterval + kBatch);
	CHECK(InvertedColumn(launcher, 0) == 0);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 2);
}

void TestValueTableDuringAnOutro() {
	CLauncher launcher;
	SetUpOutro(launcher, CLauncher::kTransitionC);
	StopRow2(launcher);
	PlayOnTo(launcher, kInterval, kInterval + kBar / 2);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(0, 2));
	CHECK(InvertedColumn(launcher, 0) == 4);
	CHECK(launcher.GetValueTable(0).fColumns[4].fValue == 8);
	CHECK(InvertedColumn(launcher, kOutputB) == 4);
	const int moving = launcher.GetValueTable(kOutputB).fColumns[4].fValue;
	CHECK(moving > 450 && moving < 550);
	PlayOnTo(launcher, kInterval + kBar / 2, kInterval + 2 * kBar);
	CHECK(InvertedColumn(launcher, 0) == 4);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
	// Once the outro is over, nothing of the clip is emitted.
	PlayOnTo(launcher, kInterval + 2 * kBar, 2 * kInterval + kBatch);
	CHECK(InvertedColumn(launcher, 0) == -1);
	CHECK(InvertedColumn(launcher, kOutputB) == -1);
}

// Clip picking, clear mode and duplicate mode show what launch mode shows.
void TestValueTableOutsideTheEditingSteps() {
	CLauncher launcher;
	SetUpTransition(launcher, 3, CLauncher::kTransitionOff);
	launcher.Advance(Playing(0.0));
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
	launcher.SetSetup(CLauncher::kSetupClearMode);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
	launcher.SetSetup(CLauncher::kSetupSourcePicking);
	CHECK(InvertedColumn(launcher, kOutputB) == 0);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[0].fValue == 500);
	// A muted track emits no pattern.
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	launcher.SetMutePressed(0, true);
	launcher.Advance(Playing(kBatch));
	CHECK(InvertedColumn(launcher, 0) == 0);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 0);
	CHECK(launcher.GetValueTable(kOutputB).fColumns[0].fValue == 500);
}

const int kGraphLast = CLauncher::kGraphColumnCount - 1;

// The output graph of a CV output of the shown clip's track.
struct TGraph {
	unsigned char fLevels[CLauncher::kGraphColumnCount];
};

TGraph Graph(const CLauncher& iLauncher, int iOutput) {
	TGraph graph;
	iLauncher.GetOutputGraph(iOutput, graph.fLevels);
	return graph;
}

void TestGraphLevels() {
	// Pattern and unipolar: 12 pixels above the line for 0.
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeUnipolar, 0.0) == 0);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeUnipolar, 0.5) == 6);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeUnipolar, 1.0) == 12);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModePattern, 0.0) == 0);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModePattern, 1.0 / 8) == 2);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModePattern, 8.0 / 8) == 12);
	// Bipolar: 6 pixels each way from the line in the middle.
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeBipolar, 0.0) == 6);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeBipolar, 1.0) == 12);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeBipolar, -1.0) == 0);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeBipolar, -1.0 / 3) == 4);
	CHECK(CLauncher::GraphLevel(CLauncher::kCVModeBipolar, 1.0 / 3) == 8);
}

// The graph covers two switch intervals and moves with the song.
void TestGraphRecordsWhatIsEmitted() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionOff);
	// Nothing is known of the time before the song was opened.
	CHECK(Graph(launcher, kOutputB).fLevels[0] == CLauncher::kGraphEmpty);
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast] == CLauncher::kGraphEmpty);

	launcher.Advance(Playing(0.0));
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast] == 0);
	CHECK(Graph(launcher, 0).fLevels[kGraphLast] == 2);
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 1] == CLauncher::kGraphEmpty);

	// Row 2, at 100, takes over after one switch interval: half the graph.
	PlayThrough(launcher, kBatch, kBar);
	launcher.SetSelection(0, 2);
	PlayOnTo(launcher, kBar, 2 * kInterval - kBatch);
	const TGraph graph = Graph(launcher, kOutputB);
	CHECK(graph.fLevels[kGraphLast] == 12);
	CHECK(graph.fLevels[kGraphLast - 50] == 12);
	CHECK(graph.fLevels[kGraphLast - 65] == 0);
	CHECK(graph.fLevels[1] == 0);
	CHECK(Graph(launcher, 0).fLevels[kGraphLast] == 3);
	CHECK(Graph(launcher, 0).fLevels[1] == 2);

	// It goes on past its own width: the oldest columns fall off.
	PlayOnTo(launcher, 2 * kInterval - kBatch, 3 * kInterval - kBatch);
	CHECK(Graph(launcher, kOutputB).fLevels[0] == 12);
}

void TestGraphStandsStillWhileTheTransportIsStopped() {
	CLauncher launcher;
	SetUpTransition(launcher, 0, CLauncher::kTransitionOff);
	PlayOnTo(launcher, -kBatch, kInterval / 2);
	const TGraph before = Graph(launcher, kOutputB);
	for (int batch = 0; batch < 5000; ++batch) {
		launcher.Advance(Stopped(kInterval / 2));
	}
	// A clip chosen while the transport is stopped is emitted at once, and
	// the last column follows it.
	launcher.SetSelection(0, 2);
	launcher.Advance(Stopped(kInterval / 2));
	const TGraph after = Graph(launcher, kOutputB);
	CHECK(after.fLevels[kGraphLast] == 12);
	for (int column = 0; column < kGraphLast; ++column) {
		CHECK(after.fLevels[column] == before.fLevels[column]);
	}
}

// A jump does not empty the graph: it goes on from the right edge.
void TestGraphGoesOnAfterAJump() {
	CLauncher launcher;
	SetUpTransition(launcher, 3, CLauncher::kTransitionOff);
	PlayOnTo(launcher, -kBatch, kInterval);
	const TGraph before = Graph(launcher, kOutputB);
	launcher.Advance(Playing(40.0 * kInterval));
	const TGraph after = Graph(launcher, kOutputB);
	CHECK(after.fLevels[kGraphLast] == 6);
	for (int column = 0; column < kGraphLast; ++column) {
		CHECK(after.fLevels[column] == before.fLevels[column + 1]);
	}
}

void TestGraphStartsEmptyWhenTheLengthChanges() {
	CLauncher launcher;
	SetUpTransition(launcher, 3, CLauncher::kTransitionOff);
	PlayOnTo(launcher, -kBatch, kInterval);
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 10] == 6);
	launcher.SetLength(CLauncher::kLengthFirstBars);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast] == 6);
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 1] == CLauncher::kGraphEmpty);
	// One bar or less: two bars across.
	PlayOnTo(launcher, kInterval + kBatch, kInterval + kBar);
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 50] == 6);
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 65] == CLauncher::kGraphEmpty);
	// Half a bar is one bar or less too: nothing changes.
	launcher.SetLength(CLauncher::kLengthHalfBar);
	launcher.Advance(Playing(kInterval + kBar + kBatch));
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 50] == 6);
}

void TestChangingTheCVModeEmptiesOneGraph() {
	CLauncher launcher;
	SetUpTransition(launcher, 3, CLauncher::kTransitionOff);
	PlayOnTo(launcher, -kBatch, kInterval);
	launcher.SetCVMode(0, kOutputB, CLauncher::kCVModeBipolar);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 1] == CLauncher::kGraphEmpty);
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast] == 6);
	CHECK(Graph(launcher, 0).fLevels[kGraphLast - 10] == 2);
}

// Every track is recorded, so the graph is there when the shown clip moves.
void TestGraphShowsThePastOfAnotherTrack() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetClipUnipolar(4, 3, kOutputB, 6 * kStep);
	launcher.SetSelection(0, 1);
	launcher.SetSelection(4, 3);
	launcher.Open();
	PlayOnTo(launcher, -kBatch, kInterval);
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(0, 1));
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 10] == 0);
	launcher.SetRelaunchPressed(4, true);
	launcher.Advance(Playing(kInterval + kBatch));
	CHECK(launcher.GetShownButton() == CLauncher::ButtonIndex(4, 3));
	CHECK(Graph(launcher, kOutputB).fLevels[kGraphLast - 10] == 12);
	CHECK(Graph(launcher, 0).fLevels[kGraphLast - 10] == 5);
}

void TestOutputSettingsPackIntoOneNumber() {
	CHECK(CLauncher::kOutputSettingsCount == 62720);
	bool seen[CLauncher::kOutputSettingsCount] = {};
	for (int pattern = CLauncher::kNoPattern; pattern < CLauncher::kPatternCount; ++pattern) {
		for (int unipolar = 0; unipolar <= CLauncher::kTopValue; ++unipolar) {
			for (int bipolar = 0; bipolar <= CLauncher::kTopValue; ++bipolar) {
				for (int transition = 0; transition < CLauncher::kTransitionCount; ++transition) {
					const CLauncher::TOutputSettings settings = { pattern, unipolar, bipolar, transition };
					const int packed = CLauncher::PackOutputSettings(settings);
					CHECK(packed >= 0 && packed < CLauncher::kOutputSettingsCount && !seen[packed]);
					seen[packed] = true;
					const CLauncher::TOutputSettings unpacked = CLauncher::UnpackOutputSettings(packed);
					CHECK(unpacked.fPattern == pattern && unpacked.fUnipolar == unipolar && unpacked.fBipolar == bipolar && unpacked.fTransition == transition);
				}
			}
		}
	}
	// What a new clip has in row 1, as motherboard_def.lua defaults it.
	const CLauncher::TOutputSettings fresh = { 0, 0, CLauncher::kBipolarZeroValue, CLauncher::kTransitionOff };
	CHECK(CLauncher::PackOutputSettings(fresh) == 168);
	// A number saved before there were quarter steps reads as it did: the
	// pattern, plus 8 times the unipolar step, plus 56 times the bipolar
	// step, plus 392 times the transition.
	const CLauncher::TOutputSettings old = CLauncher::UnpackOutputSettings(5 + 8 * 2 + 56 * 6 + 392 * 4);
	CHECK(old.fPattern == 5 && old.fUnipolar == 2 * kStep && old.fBipolar == 6 * kStep && old.fTransition == 4);
	// The quarter steps lie above that: 1,960 times the unipolar value's,
	// plus 7,840 times the bipolar value's.
	const CLauncher::TOutputSettings raised = { 5, 2 * kStep + 3, 1 * kStep + 2, 4 };
	CHECK(CLauncher::PackOutputSettings(raised) == 5 + 8 * 2 + 56 * 1 + 392 * 4 + 1960 * 3 + 7840 * 2);
	// The top step cannot be raised.
	CHECK(CLauncher::UnpackOutputSettings(8 * 6 + 1960 * 3).fUnipolar == CLauncher::kTopValue);
	CHECK(CLauncher::UnpackOutputSettings(56 * 6 + 7840 * 3).fBipolar == CLauncher::kTopValue);
	// No pattern lies above that, 31,360 more, and leaves the rest as it was.
	const CLauncher::TOutputSettings none = CLauncher::UnpackOutputSettings(31360 + 5 + 8 * 2 + 56 * 6 + 392 * 4 + 1960 * 3);
	CHECK(none.fPattern == CLauncher::kNoPattern && none.fUnipolar == 2 * kStep + 3 && none.fBipolar == 6 * kStep && none.fTransition == 4);
	const CLauncher::TOutputSettings silent = { CLauncher::kNoPattern, 0, CLauncher::kBipolarZeroValue, CLauncher::kTransitionOff };
	CHECK(CLauncher::PackOutputSettings(silent) == 31360 + 168);
	// A number out of range counts as 0.
	CHECK(CLauncher::UnpackOutputSettings(-1).fPattern == 0);
	CHECK(CLauncher::UnpackOutputSettings(CLauncher::kOutputSettingsCount).fTransition == 0);
}

// A press of the button of another step sets that step; a press of the
// button of the value's own step raises it by a quarter step, three times,
// and then goes back to the step. The top step stays.
void TestAPressOfTheLitButtonRaisesByAQuarterStep() {
	CHECK(CLauncher::PressedValue(0, 2) == 2 * kStep);
	CHECK(CLauncher::PressedValue(2 * kStep, 2) == 2 * kStep + 1);
	CHECK(CLauncher::PressedValue(2 * kStep + 1, 2) == 2 * kStep + 2);
	CHECK(CLauncher::PressedValue(2 * kStep + 2, 2) == 2 * kStep + 3);
	CHECK(CLauncher::PressedValue(2 * kStep + 3, 2) == 2 * kStep);
	CHECK(CLauncher::PressedValue(2 * kStep + 3, 4) == 4 * kStep);
	CHECK(CLauncher::PressedValue(2 * kStep + 3, 1) == 1 * kStep);
	CHECK(CLauncher::PressedValue(0, 0) == 1);
	CHECK(CLauncher::PressedValue(6 * kStep, 6) == 6 * kStep);
	CHECK(CLauncher::ValueStep(2 * kStep + 3) == 2 && CLauncher::ValueStep(6 * kStep) == 6);
}

// Whether there is a clip, fill-in, landing, intro or outro, its colour, its
// one-bar pattern and whether it has been set up before are one number,
// every combination its own.
void TestSwitchesPackIntoOneNumber() {
	CHECK(CLauncher::kSwitchesCount == 112);
	bool seen[CLauncher::kSwitchesCount] = {};
	for (int present = 0; present < 2; ++present) {
		for (int colour = 0; colour < CLauncher::kColourCount; ++colour) {
			for (int oneBar = 0; oneBar < 2; ++oneBar) {
				for (int setUp = 0; setUp < 2; ++setUp) {
					const CLauncher::TSwitches switches = { present == 1, colour, oneBar == 1, setUp == 1 };
					const int packed = CLauncher::PackSwitches(switches);
					CHECK(packed >= 0 && packed < CLauncher::kSwitchesCount && !seen[packed]);
					seen[packed] = true;
					const CLauncher::TSwitches unpacked = CLauncher::UnpackSwitches(packed);
					CHECK(unpacked.fPresent == (present == 1) && unpacked.fColour == colour && unpacked.fOneBarPattern == (oneBar == 1) && unpacked.fSetUp == (setUp == 1));
				}
			}
		}
	}
	// What 1.0.0d21 saved, without the flag, reads as never set up.
	CHECK(!CLauncher::UnpackSwitches(55).fSetUp && CLauncher::UnpackSwitches(55).fOneBarPattern);
	// An empty launch button of track 1, in red, as motherboard_def.lua
	// defaults it.
	const CLauncher::TSwitches fresh = { false, CLauncher::DefaultColour(0), false, false };
	CHECK(CLauncher::PackSwitches(fresh) == 2);
}

void TestRecNRunModeEmitsThePatternOfTheRow() {
	CLauncher launcher;
	launcher.SetClipPresent(0, 3, true);
	launcher.SetClipPattern(0, 3, 0, 6);
	launcher.SetFillInPresent(0, 3, true);
	launcher.SetFillInPattern(0, 3, 0, 1);
	OpenWith(launcher, 0, 3);
	CHECK(launcher.GetCVValue(0, 0) == 7.0 / 8.0);
	// The change takes effect at once, and the clip keeps its own pattern.
	launcher.SetCVMode(0, 0, CLauncher::kCVModeRecNRun);
	CHECK(launcher.GetCVMode(0, 0) == CLauncher::kCVModeRecNRun);
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8.0);
	launcher.Advance(Stopped());
	CHECK(launcher.GetButtonState(0, 3) == CLauncher::kActive);
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8.0);
	// No pattern makes no difference.
	launcher.SetClipPattern(0, 3, 0, CLauncher::kNoPattern);
	launcher.Advance(Stopped());
	CHECK(launcher.GetCVValue(0, 0) == 3.0 / 8.0);
	// Nor does the value table: it shows the row's pattern.
	launcher.Show(CLauncher::ButtonIndex(0, 3));
	CHECK(launcher.GetValueTable(0).fCVMode == CLauncher::kCVModeRecNRun);
	CHECK(launcher.GetValueTable(0).fColumns[0].fValue == 3);
	CHECK(launcher.GetValueTable(0).fColumns[1].fValue == 3);
	launcher.SetCVMode(0, 0, CLauncher::kCVModePattern);
	CHECK(launcher.GetCVValue(0, 0) == 0.0);
	// Only output A has Rec'n'Run mode.
	launcher.SetCVMode(0, 1, CLauncher::kCVModeRecNRun);
	CHECK(launcher.GetCVMode(0, 1) == CLauncher::kCVModeUnipolar);
	CHECK(CLauncher::CVModeCount(0) == 4);
	CHECK(CLauncher::CVModeCount(1) == 3);
	CHECK(CLauncher::EmitsPatterns(CLauncher::kCVModeRecNRun));
	CHECK(!CLauncher::EmitsPatterns(CLauncher::kCVModeUnipolar));
}

void TestRecNRunModeLightsTheRowInYellow() {
	CLauncher launcher;
	launcher.SetClipPresent(2, 5, true);
	launcher.SetClipPattern(2, 5, 0, 1);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	launcher.SetSetup(CLauncher::SetupForClipEditing(2, 5));
	launcher.Advance(Stopped());
	// Output A's row is row 3 in clip editing.
	for (int column = 0; column < 8; ++column) {
		CHECK(IsLight(launcher.GetLight(column, 3), column == 4 ? CLauncher::kVibrant : CLauncher::kDim, CLauncher::kColourYellow));
	}
	launcher.SetSetup(CLauncher::SetupForFillInEditing(2, 5));
	launcher.SetFillInPresent(2, 5, true);
	launcher.Advance(Stopped());
	CHECK(IsLight(launcher.GetLight(4, 3), CLauncher::kVibrant, CLauncher::kColourYellow));
	CHECK(IsLight(launcher.GetLight(1, 3), CLauncher::kDim, CLauncher::kColourYellow));
	// Its labels are those of pattern mode.
	launcher.SetCVMode(2, 0, CLauncher::kCVModePattern);
	const int patternFrame = launcher.GetOutputLabelsFrame(0);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	CHECK(launcher.GetOutputLabelsFrame(0) == patternFrame);
}

void TestRecNRunSourceKeepsItsDuplicatesToItsTrack() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(3, 0, CLauncher::kCVModeRecNRun);
	launcher.SetSetup(CLauncher::SetupForClipDestinationPicking(3, 6));
	launcher.Advance(Stopped());
	CHECK(launcher.GetLight(3, 2).fBrightness == CLauncher::kFlashing);
	CHECK(IsUnlit(launcher.GetLight(2, 2)));
	CHECK(IsUnlit(launcher.GetLight(4, 6)));
	CHECK(CLauncher::CanDuplicateOnto(CLauncher::ButtonIndex(3, 6), CLauncher::kCVModeRecNRun, 3));
	CHECK(!CLauncher::CanDuplicateOnto(CLauncher::ButtonIndex(3, 6), CLauncher::kCVModeRecNRun, 4));
	CHECK(CLauncher::CanDuplicateOnto(CLauncher::ButtonIndex(3, 6), CLauncher::kCVModePattern, 4));
	// Another track's source may go anywhere.
	launcher.SetSetup(CLauncher::SetupForClipDestinationPicking(2, 6));
	launcher.Advance(Stopped());
	CHECK(launcher.GetLight(3, 2).fBrightness == CLauncher::kFlashing);
	CHECK(launcher.GetLight(4, 2).fBrightness == CLauncher::kFlashing);
}

void TestDuplicateMessages() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(3, 0, CLauncher::kCVModeRecNRun);
	launcher.SetCVMode(5, 0, CLauncher::kCVModeRecNRun);
	launcher.SetClipPresent(5, 6, false);
	launcher.Advance(Stopped());
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeDuplicateMessage(track) == 0);
	}
	// A launch button of a Rec'n'Run track: 8 times the source's pattern
	// less 8, plus the destination's.
	const int first = CLauncher::DuplicateOfButton(3, 6, 2, 0);
	launcher.SetDuplicate(first);
	CHECK(launcher.TakeDuplicateMessage(3) == 5 * 8 + 2);
	CHECK(launcher.TakeDuplicateMessage(3) == 0);
	CHECK(launcher.TakeDuplicateMessage(2) == 0);
	// The same copy again is a new duplicate.
	const int second = CLauncher::DuplicateOfButton(3, 6, 2, first);
	CHECK(second != first);
	launcher.SetDuplicate(second);
	CHECK(launcher.TakeDuplicateMessage(3) == 5 * 8 + 2);
	// Undo takes the count back, which copies nothing; redo copies again.
	launcher.SetDuplicate(first);
	CHECK(launcher.TakeDuplicateMessage(3) == 0);
	launcher.SetDuplicate(second);
	CHECK(launcher.TakeDuplicateMessage(3) == 5 * 8 + 2);
	launcher.SetDuplicate(first);
	launcher.SetDuplicate(0);
	CHECK(launcher.TakeDuplicateMessage(3) == 0);
	// A track not in Rec'n'Run mode sends nothing.
	launcher.SetDuplicate(CLauncher::DuplicateOfButton(2, 6, 2, 0));
	CHECK(launcher.TakeDuplicateMessage(2) == 0);
	// A scene: every Rec'n'Run track whose source launch button holds a
	// clip.
	const int scene = CLauncher::DuplicateOfScene(6, 1, CLauncher::DuplicateOfButton(2, 6, 2, 0));
	launcher.SetDuplicate(scene);
	CHECK(launcher.TakeDuplicateMessage(3) == 5 * 8 + 1);
	CHECK(launcher.TakeDuplicateMessage(5) == 0);
	CHECK(launcher.TakeDuplicateMessage(0) == 0);
	// Nonsense is ignored.
	launcher.SetDuplicate(CLauncher::kDuplicateCount);
	launcher.SetDuplicate(-1);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeDuplicateMessage(track) == 0);
	}
}

void TestClearMessages() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(3, 0, CLauncher::kCVModeRecNRun);
	launcher.SetCVMode(5, 0, CLauncher::kCVModeRecNRun);
	launcher.Advance(Stopped());
	// A clear is a duplicate of a launch button or scene onto itself, which
	// no duplicate can be.
	CHECK(CLauncher::ClearOfButton(3, 6, 0) == 1 + 3 * 64 + 5 * 8 + 5);
	CHECK(CLauncher::ClearOfScene(6, 0) == 1 + 8 * 64 + 5 * 8 + 5);
	// A launch button of a Rec'n'Run track: its pattern. The clear may
	// arrive before the launch button is emptied in the same batch...
	const int first = CLauncher::ClearOfButton(3, 6, 0);
	launcher.SetDuplicate(first);
	launcher.SetClipPresent(3, 6, false);
	CHECK(launcher.TakeClearMessage(3) == 6);
	CHECK(launcher.TakeClearMessage(3) == 0);
	CHECK(launcher.TakeDuplicateMessage(3) == 0);
	launcher.Advance(Stopped());
	// ...or after.
	launcher.SetClipPresent(3, 2, false);
	const int second = CLauncher::ClearOfButton(3, 2, first);
	launcher.SetDuplicate(second);
	CHECK(launcher.TakeClearMessage(3) == 2);
	launcher.Advance(Stopped());
	// Undo takes the count back, which erases nothing; redo erases again.
	launcher.SetDuplicate(first);
	launcher.SetClipPresent(3, 2, true);
	CHECK(launcher.TakeClearMessage(3) == 0);
	launcher.Advance(Stopped());
	launcher.SetClipPresent(3, 2, false);
	launcher.SetDuplicate(second);
	CHECK(launcher.TakeClearMessage(3) == 2);
	launcher.Advance(Stopped());
	// A launch button emptied before, with set/clear, has no clip to clear.
	launcher.SetClipPresent(3, 4, false);
	launcher.Advance(Stopped());
	const int third = CLauncher::ClearOfButton(3, 4, second);
	launcher.SetDuplicate(third);
	CHECK(launcher.TakeClearMessage(3) == 0);
	// A track not in Rec'n'Run mode sends nothing.
	const int fourth = CLauncher::ClearOfButton(2, 5, third);
	launcher.SetDuplicate(fourth);
	launcher.SetClipPresent(2, 5, false);
	CHECK(launcher.TakeClearMessage(2) == 0);
	launcher.Advance(Stopped());
	// A scene: every Rec'n'Run track whose launch button held a clip.
	launcher.SetClipPresent(5, 7, false);
	launcher.Advance(Stopped());
	launcher.SetDuplicate(CLauncher::ClearOfScene(7, fourth));
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		launcher.SetClipPresent(track, 7, false);
	}
	CHECK(launcher.TakeClearMessage(3) == 7);
	CHECK(launcher.TakeClearMessage(5) == 0);
	CHECK(launcher.TakeClearMessage(0) == 0);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeDuplicateMessage(track) == 0);
	}
}

void TestQuantiseModeLights() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(3, 0, CLauncher::kCVModeRecNRun);
	launcher.SetCVMode(5, 0, CLauncher::kCVModeRecNRun);
	launcher.SetCVMode(6, 0, CLauncher::kCVModeBipolar);
	launcher.SetCVMode(0, 0, CLauncher::kCVModeRecNRun);
	launcher.SetLive(3, true);
	launcher.SetLive(5, true);
	launcher.SetLive(1, true);
	launcher.SetLive(6, true);
	launcher.SetClipPattern(1, 4, 0, CLauncher::kNoPattern);
	launcher.SetClipPresent(5, 2, false);
	launcher.SetClipColour(3, 6, CLauncher::kColourBlue);
	launcher.Open();
	launcher.SetSetup(CLauncher::kSetupQuantiseMode);
	launcher.Advance(Playing(100));

	// Only the clips of live tracks with a Rec'n'Run pattern flash, in their
	// own colour: tracks 3 and 5 in Rec'n'Run mode, track 1 in pattern mode
	// but for its clip without a pattern; not track 6, whose output A is
	// bipolar, nor track 0, which is not live.
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		for (int row = 1; row <= CLauncher::kRowCount; ++row) {
			const bool quantisable = (track == 3 || track == 5 || track == 1) && !(track == 5 && row == 2) && !(track == 1 && row == 4);
			if (quantisable) {
				const int colour = track == 3 && row == 6 ? CLauncher::kColourBlue : CLauncher::DefaultColour(track);
				CHECK(IsLight(launcher.GetLight(track, row), CLauncher::kFlashing, colour));
			}
			else {
				CHECK(IsUnlit(launcher.GetLight(track, row)));
			}
		}
	}
	// Every scene holds a clip of track 3, so every scene button flashes
	// turquoise, the mode colour.
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		CHECK(IsLight(launcher.GetSceneLight(scene), CLauncher::kFlashing, CLauncher::kColourTurquoise));
	}
	CHECK(launcher.GetModeColour() == CLauncher::kModeTurquoise);
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourTurquoise);

	// A scene without a clip that can be quantised is unlit.
	launcher.SetClipPresent(3, 2, false);
	launcher.SetClipPresent(1, 2, false);
	CHECK(IsUnlit(launcher.GetSceneLight(2)));
	// With no live track nothing flashes.
	launcher.SetLive(1, false);
	launcher.SetLive(3, false);
	launcher.SetLive(5, false);
	launcher.SetLive(6, false);
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		CHECK(IsUnlit(launcher.GetSceneLight(scene)));
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			CHECK(IsUnlit(launcher.GetLight(track, scene)));
		}
	}
}

void TestQuantiseButtonLights() {
	CLauncher launcher;
	// Dark until a track is live.
	CHECK(IsUnlit(launcher.GetQuantiseLight()));
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(IsUnlit(launcher.GetQuantiseLight()));
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsElsewhere);
	launcher.SetSetup(CLauncher::kSetupLaunchMode);
	launcher.SetLive(6, true);
	CHECK(launcher.HasLiveTrack());
	CHECK(IsLight(launcher.GetQuantiseLight(), CLauncher::kDim, CLauncher::kColourWhite));

	// In quantise mode it is turquoise, the mode colour, like its caption; the
	// clear button, the duplicate button and the setup button are dark, the
	// back button white.
	launcher.SetSetup(CLauncher::kSetupQuantiseMode);
	CHECK(IsLight(launcher.GetQuantiseLight(), CLauncher::kVibrant, CLauncher::kColourTurquoise));
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsQuantiseMode);
	CHECK(IsUnlit(launcher.GetClearLight()));
	CHECK(IsUnlit(launcher.GetDuplicateLight()));
	CHECK(IsUnlit(launcher.GetSetupLight()));
	CHECK(launcher.GetSetupCaptionFrame() == 1);
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourWhite));
	CHECK(launcher.GetBackLabelFrame() == 1);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordOff);

	// In clip picking it is dim white, as it opens quantise setup.
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(IsLight(launcher.GetQuantiseLight(), CLauncher::kDim, CLauncher::kColourWhite));
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsClipPicking);

	// In the editing steps, clear mode and duplicate mode it
	// does nothing, so it is dark.
	const int steps[] = {
		CLauncher::SetupForClipEditing(2, 4), CLauncher::SetupForOutroEditing(2, 4), CLauncher::kSetupClearMode,
		CLauncher::kSetupSourcePicking, CLauncher::SetupForClipDestinationPicking(2, 4), CLauncher::SetupForSceneDestinationPicking(4),
	};
	for (int step : steps) {
		launcher.SetSetup(step);
		CHECK(IsUnlit(launcher.GetQuantiseLight()));
	}

	// It is not part of setup mode or duplicate mode.
	CHECK(!CLauncher::IsSetupMode(CLauncher::kSetupQuantiseMode));
	CHECK(!CLauncher::IsDuplicateMode(CLauncher::kSetupQuantiseMode));
	CHECK(CLauncher::PickedButton(CLauncher::kSetupQuantiseMode) == -1);
	CHECK(CLauncher::SourceScene(CLauncher::kSetupQuantiseMode) == 0);
}

void TestQuantiseSetupIsAStepOfSetupMode() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	launcher.SetSetup(CLauncher::kSetupQuantiseSetup);
	CHECK(CLauncher::IsSetupMode(CLauncher::kSetupQuantiseSetup));
	CHECK(!CLauncher::IsDuplicateMode(CLauncher::kSetupQuantiseSetup));
	CHECK(CLauncher::PickedButton(CLauncher::kSetupQuantiseSetup) == -1);
	// Cyan is its mode colour: the logo, the setup button and its caption, and
	// the quantise button and its caption.
	CHECK(launcher.GetModeColour() == CLauncher::kModeCyan);
	CHECK(launcher.GetLogoFrame() == CLauncher::kColourCyan);
	CHECK(IsLight(launcher.GetSetupLight(), CLauncher::kVibrant, CLauncher::kColourCyan));
	CHECK(launcher.GetSetupCaptionFrame() == 8);
	CHECK(IsLight(launcher.GetQuantiseLight(), CLauncher::kVibrant, CLauncher::kColourCyan));
	CHECK(launcher.GetSideButtonsFrame() == CLauncher::kSideButtonsQuantiseSetup);
	// The back button goes back to clip picking, in green; the forward
	// button, the clear and duplicate buttons and the scene buttons
	// are dark.
	CHECK(IsLight(launcher.GetBackButtonLight(), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(launcher.GetBackLabelFrame() == 2);
	CHECK(IsUnlit(launcher.GetForwardLight()));
	CHECK(IsUnlit(launcher.GetClearLight()));
	CHECK(IsUnlit(launcher.GetDuplicateLight()));
	CHECK(launcher.GetRecordState() == CLauncher::kRecordOff);
	for (int scene = 1; scene <= CLauncher::kRowCount; ++scene) {
		CHECK(IsUnlit(launcher.GetSceneLight(scene)));
	}
	for (int output = 0; output < CLauncher::kOutputCount; ++output) {
		CHECK(launcher.GetOutputLabelsFrame(output) == 0);
	}
	CHECK(launcher.GetTransitionDiagramsFrame() == 0);
}

void TestQuantiseSetupLights() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetSetup(CLauncher::kSetupQuantiseSetup);
	// OFF: dim red, and nothing else lit.
	CLauncher::TQuantisation off = CLauncher::UnpackQuantisation(CLauncher::kDefaultQuantisation);
	off.fSetting = CLauncher::kQuantiseOff;
	launcher.SetQuantisation(CLauncher::PackQuantisation(off));
	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kDim, CLauncher::kColourRed));
	for (int row = 1; row <= CLauncher::kRowCount; ++row) {
		for (int track = 0; track < CLauncher::kTrackCount; ++track) {
			if (track != 7 || row != 1) {
				CHECK(IsUnlit(launcher.GetLight(track, row)));
			}
		}
	}
	CHECK(launcher.GetLaunchLabelsFrame() == CLauncher::kLaunchLabelsQuantiseSetup);

	// ON: vibrant green; the grids dim cyan, 1/16 vibrant; TRIPLETS and
	// SHUFFLE dim red; the amounts unlit.
	CLauncher::TQuantisation quantisation = CLauncher::UnpackQuantisation(CLauncher::kDefaultQuantisation);
	quantisation.fSetting = CLauncher::kQuantiseOn;
	launcher.SetQuantisation(CLauncher::PackQuantisation(quantisation));
	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kDim, CLauncher::kColourRed));
	CHECK(IsLight(launcher.GetLight(1, 1), CLauncher::kDim, CLauncher::kColourCyan));
	CHECK(IsLight(launcher.GetLight(2, 1), CLauncher::kVibrant, CLauncher::kColourCyan));
	CHECK(IsLight(launcher.GetLight(6, 1), CLauncher::kDim, CLauncher::kColourCyan));
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kDim, CLauncher::kColourRed));
	for (int track = 0; track < 7; ++track) {
		CHECK(IsUnlit(launcher.GetLight(track, 2)));
	}
	CHECK(launcher.GetLaunchLabelsFrame() == CLauncher::kLaunchLabelsQuantiseSetup + 1);

	// AUTO, triplets and shuffle on, 70%.
	quantisation.fSetting = CLauncher::kQuantiseAuto;
	quantisation.fTriplets = true;
	quantisation.fShuffle = true;
	quantisation.fShuffleAmount = 4;
	launcher.SetQuantisation(CLauncher::PackQuantisation(quantisation));
	CHECK(IsLight(launcher.GetLight(7, 1), CLauncher::kVibrant, CLauncher::kColourOrange));
	CHECK(IsLight(launcher.GetLight(0, 1), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(IsLight(launcher.GetLight(7, 2), CLauncher::kVibrant, CLauncher::kColourGreen));
	CHECK(IsUnlit(launcher.GetLight(0, 2)));
	CHECK(IsLight(launcher.GetLight(1, 2), CLauncher::kDim, CLauncher::kColourPink));
	CHECK(IsLight(launcher.GetLight(5, 2), CLauncher::kVibrant, CLauncher::kColourPink));
	CHECK(launcher.GetLaunchLabelsFrame() == CLauncher::kLaunchLabelsQuantiseSetup + 2);
	CHECK(IsUnlit(launcher.GetLight(3, 3)));
}

void TestTheDefaultQuantisation() {
	typedef CLauncher::TQuantisation Q;
	const Q fresh = CLauncher::UnpackQuantisation(CLauncher::kDefaultQuantisation);
	// A new device has ON, 1/16, no triplets, shuffle off and 56%.
	CHECK(fresh.fSetting == CLauncher::kQuantiseOn && fresh.fGrid == 1 && !fresh.fTriplets && !fresh.fShuffle && fresh.fShuffleAmount == 1);
	CHECK(CLauncher::kQuantisationCount == 432);
	// Every value packs back to itself.
	for (int packed = 0; packed < CLauncher::kQuantisationCount; ++packed) {
		CHECK(CLauncher::PackQuantisation(CLauncher::UnpackQuantisation(packed)) == packed);
	}
	// OFF: neither the quantise message nor a record carries it, and the
	// launch labels show none of it.
	CLauncher launcher;
	Q q = fresh;
	q.fSetting = CLauncher::kQuantiseOff;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.GetQuantiseQuantisation() == 0);
	CHECK(launcher.GetRecordQuantisation() == 0);
	CHECK(launcher.GetLaunchLabelsFrame() == 0);
	// ON, as on a new device: the quantise message carries it, a record does
	// not.
	launcher.SetQuantisation(CLauncher::kDefaultQuantisation);
	CHECK(launcher.GetQuantiseQuantisation() == 2);
	CHECK(CLauncher().GetQuantiseQuantisation() == 2);
	q.fSetting = CLauncher::kQuantiseOn;
	CHECK(launcher.GetRecordQuantisation() == 0);
	// Launch mode lights 1/16 in white.
	CHECK(launcher.GetLaunchLabelsFrame() == CLauncher::kLaunchLabelsQuantised + 1);
	launcher.SetSetup(CLauncher::kSetupQuantiseMode);
	CHECK(launcher.GetLaunchLabelsFrame() == CLauncher::kLaunchLabelsQuantised + 1);
	launcher.SetSetup(CLauncher::kSetupClipPicking);
	CHECK(launcher.GetLaunchLabelsFrame() == 0);
	// AUTO: both carry it, as Rec'n'Run reads it: 1 + grid + 6 if triplets
	// + 12 times (amount + 1) with shuffle.
	q.fSetting = CLauncher::kQuantiseAuto;
	q.fGrid = 5;
	q.fTriplets = true;
	q.fShuffle = true;
	q.fShuffleAmount = 5;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.GetQuantiseQuantisation() == 1 + 5 + 6 + 12 * 6);
	CHECK(launcher.GetRecordQuantisation() == 84);
	CHECK(CLauncher::kLaunchLabelsQuantised + 83 == CLauncher::kLaunchLabelsFrameCount - 1);
	// Nonsense is ignored.
	launcher.SetQuantisation(432);
	launcher.SetQuantisation(-1);
	CHECK(launcher.GetRecordQuantisation() == 84);
}

// With AUTO, changing the default quantisation quantises the pattern that
// every live track is playing, in Rec'n'Run mode or pattern mode.
void TestAutoQuantisesThePatternsOfLiveTracks() {
	typedef CLauncher::TQuantisation Q;
	CLauncher launcher;
	FillGrid(launcher);
	for (int track = 1; track <= 3; ++track) {
		launcher.SetCVMode(track, 0, CLauncher::kCVModeRecNRun);
	}
	launcher.SetLive(1, true);
	launcher.SetLive(3, true);
	launcher.SetLive(4, true);
	launcher.SetCVMode(4, 0, CLauncher::kCVModeUnipolar);
	launcher.Advance(Stopped());
	// Track 1 is live and plays row 5, track 2 plays row 4 but is not live,
	// track 3 is live but stopped, track 4 is live but its output A emits no
	// pattern.
	launcher.SetSelection(1, 5);
	launcher.SetSelection(2, 4);
	launcher.SetSelection(4, 6);
	launcher.Advance(Stopped());
	Q q = CLauncher::UnpackQuantisation(CLauncher::kDefaultQuantisation);
	// Switching to AUTO quantises nothing.
	q.fSetting = CLauncher::kQuantiseAuto;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeQuantiseMessage(track) == 0);
	}
	// A new grid quantises the pattern of track 1 alone, with the new grid.
	q.fGrid = 2;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 5);
	CHECK(launcher.GetQuantiseQuantisation() == 1 + 2);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeQuantiseMessage(track) == 0);
	}
	// The same again is no change.
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 0);
	// Triplets and shuffle each quantise it again.
	q.fTriplets = true;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 5);
	q.fTriplets = false;
	q.fShuffle = true;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 5);
	q.fShuffleAmount = 4;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 5);
	// The amount while shuffle is off changes nothing that is heard.
	q.fShuffle = false;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 5);
	q.fShuffleAmount = 2;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 0);
	// A clip that track 1 launches next is quantised in its stead.
	launcher.SetSelection(1, 7);
	launcher.Advance(Stopped());
	q.fGrid = 3;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 7);
	// With ON or OFF, changes quantise nothing, nor does leaving AUTO.
	q.fSetting = CLauncher::kQuantiseOff;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	q.fSetting = CLauncher::kQuantiseOn;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	q.fGrid = 4;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(1) == 0);
	// A live track in pattern mode: the pattern its output A emits.
	launcher.SetCVMode(4, 0, CLauncher::kCVModePattern);
	launcher.SetClipPattern(4, 6, 0, 2);
	launcher.Advance(Stopped());
	q.fSetting = CLauncher::kQuantiseAuto;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	q.fGrid = 5;
	launcher.SetQuantisation(CLauncher::PackQuantisation(q));
	CHECK(launcher.TakeQuantiseMessage(4) == 3);
	CHECK(launcher.TakeQuantiseMessage(1) == 7);
}

void TestQuantiseMessages() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(3, 0, CLauncher::kCVModeRecNRun);
	launcher.SetCVMode(5, 0, CLauncher::kCVModeRecNRun);
	launcher.SetLive(3, true);
	launcher.SetLive(5, true);
	launcher.Advance(Stopped());
	// The quantises lie above the 576 pairs of duplicates and clears, and
	// the undo above them; the duplicates and clears with patterns, and the
	// picks refused for want of a pattern, above the bake.
	CHECK(CLauncher::kUndoPair == 648);
	CHECK(CLauncher::kRefusedRecordPair == 649);
	CHECK(CLauncher::kRefusedQuantisePair == 650);
	CHECK(CLauncher::kBakePair == 651);
	CHECK(CLauncher::kWithPatternsFirst == 652);
	CHECK(CLauncher::kDuplicatePairCount == 1231);
	CHECK(CLauncher::kDuplicateCount == 1 + 3 * 1231);
	CHECK(CLauncher::QuantiseOfButton(3, 6, 0) == 1 + 576 + 3 * 8 + 5);
	CHECK(CLauncher::QuantiseOfScene(6, 0) == 1 + 576 + 8 * 8 + 5);
	CHECK(CLauncher::QuantiseOfScene(8, CLauncher::kDuplicateCount - 1) == 1 + 576 + 8 * 8 + 7);
	// A launch button of a Rec'n'Run track that holds a clip: its pattern.
	const int first = CLauncher::QuantiseOfButton(3, 6, 0);
	launcher.SetDuplicate(first);
	CHECK(launcher.TakeQuantiseMessage(3) == 6);
	CHECK(launcher.TakeQuantiseMessage(3) == 0);
	CHECK(launcher.TakeClearMessage(3) == 0);
	CHECK(launcher.TakeDuplicateMessage(3) == 0);
	// Quantising the same again is a change.
	const int second = CLauncher::QuantiseOfButton(3, 6, first);
	CHECK(second != first);
	launcher.SetDuplicate(second);
	CHECK(launcher.TakeQuantiseMessage(3) == 6);
	// Undo takes the count back, which quantises nothing; redo quantises
	// again.
	launcher.SetDuplicate(first);
	CHECK(launcher.TakeQuantiseMessage(3) == 0);
	launcher.SetDuplicate(second);
	CHECK(launcher.TakeQuantiseMessage(3) == 6);
	// An empty launch button, and a track that is not live, send nothing.
	launcher.SetClipPresent(3, 4, false);
	const int third = CLauncher::QuantiseOfButton(3, 4, second);
	launcher.SetDuplicate(third);
	CHECK(launcher.TakeQuantiseMessage(3) == 0);
	const int fourth = CLauncher::QuantiseOfButton(2, 5, third);
	launcher.SetDuplicate(fourth);
	CHECK(launcher.TakeQuantiseMessage(2) == 0);
	// A live track in pattern mode sends the clip's pattern, none without
	// one; a live track in unipolar mode sends nothing.
	launcher.SetLive(2, true);
	launcher.SetClipPattern(2, 5, 0, 6);
	const int patternMode = CLauncher::QuantiseOfButton(2, 5, fourth);
	launcher.SetDuplicate(patternMode);
	CHECK(launcher.TakeQuantiseMessage(2) == 7);
	launcher.SetClipPattern(2, 5, 0, CLauncher::kNoPattern);
	const int noPattern = CLauncher::QuantiseOfButton(2, 5, patternMode);
	launcher.SetDuplicate(noPattern);
	CHECK(launcher.TakeQuantiseMessage(2) == 0);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeUnipolar);
	const int unipolar = CLauncher::QuantiseOfButton(2, 5, noPattern);
	launcher.SetDuplicate(unipolar);
	CHECK(launcher.TakeQuantiseMessage(2) == 0);
	launcher.SetLive(2, false);
	// A scene: every live track whose launch button holds a clip with a
	// Rec'n'Run pattern.
	launcher.SetClipPresent(5, 7, false);
	launcher.SetDuplicate(CLauncher::QuantiseOfScene(7, fourth));
	CHECK(launcher.TakeQuantiseMessage(3) == 7);
	CHECK(launcher.TakeQuantiseMessage(5) == 0);
	CHECK(launcher.TakeQuantiseMessage(0) == 0);
	launcher.SetDuplicate(CLauncher::QuantiseOfScene(2, CLauncher::QuantiseOfScene(7, fourth)));
	CHECK(launcher.TakeQuantiseMessage(3) == 2);
	CHECK(launcher.TakeQuantiseMessage(5) == 2);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeDuplicateMessage(track) == 0);
		CHECK(launcher.TakeClearMessage(track) == 0);
	}
}

void TestUndoMessages() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	CHECK(CLauncher::UndoOf(0) == 1 + 648);
	CHECK(CLauncher::UndoOf(CLauncher::kDuplicateCount - 1) == 1 + 648);
	// Before any record clip has recorded, a double-click sends nothing.
	int duplicate = CLauncher::UndoOf(0);
	launcher.SetDuplicate(duplicate);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeUndoMessage(track) == 0);
	}
	// Armed is not enough.
	PlayThrough(launcher, kBar, kBar + 100);
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 100));
	duplicate = CLauncher::UndoOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeUndoMessage(2) == 0);
	// Once it records, the undo goes to its track, whatever output A does,
	// also after recording ended.
	PlayThrough(launcher, kBar + 120, kInterval + kBatch / 2);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	duplicate = CLauncher::UndoOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeUndoMessage(2) == 1);
	CHECK(launcher.TakeUndoMessage(2) == 0);
	CHECK(launcher.TakeUndoMessage(1) == 0);
	CHECK(launcher.TakeClearMessage(2) == 0);
	CHECK(launcher.TakeQuantiseMessage(2) == 0);
	CHECK(launcher.TakeDuplicateMessage(2) == 0);
	PlayThrough(launcher, kInterval + 2 * kBatch, 2 * kInterval + kBatch);
	CHECK(launcher.GetRecordState() != CLauncher::kRecordRecording);
	const int before = duplicate;
	duplicate = CLauncher::UndoOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeUndoMessage(2) == 1);
	// Undoing the double-click in Reason sends nothing; redoing it sends
	// the undo message again.
	launcher.SetDuplicate(before);
	CHECK(launcher.TakeUndoMessage(2) == 0);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeUndoMessage(2) == 1);
}

void TestBakeMessages() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetLive(2, true);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	CHECK(CLauncher::BakeOf(0) == 1 + 651);
	CHECK(CLauncher::BakeOf(CLauncher::kDuplicateCount - 1) == 1 + 651);
	// Before any record clip has recorded, a double-click sends nothing.
	int duplicate = CLauncher::BakeOf(0);
	launcher.SetDuplicate(duplicate);
	for (int track = 0; track < CLauncher::kTrackCount; ++track) {
		CHECK(launcher.TakeBakeMessage(track) == 0);
	}
	// Armed is not enough.
	PlayThrough(launcher, kBar, kBar + 100);
	int pick = 0;
	PickRecordClip(launcher, 2, 4, pick);
	launcher.Advance(Playing(kBar + 100));
	duplicate = CLauncher::BakeOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(2) == 0);
	// Once it records, the bake goes to its track, with the pattern of its
	// row, also after recording ended.
	PlayThrough(launcher, kBar + 120, kInterval + kBatch / 2);
	CHECK(launcher.GetRecordState() == CLauncher::kRecordRecording);
	duplicate = CLauncher::BakeOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(2) == 4);
	CHECK(launcher.TakeBakeMessage(2) == 0);
	CHECK(launcher.TakeBakeMessage(1) == 0);
	CHECK(launcher.TakeUndoMessage(2) == 0);
	CHECK(launcher.TakeQuantiseMessage(2) == 0);
	PlayThrough(launcher, kInterval + 2 * kBatch, 2 * kInterval + kBatch);
	CHECK(launcher.GetRecordState() != CLauncher::kRecordRecording);
	const int before = duplicate;
	duplicate = CLauncher::BakeOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(2) == 4);
	// Undoing the double-click in Reason sends nothing; redoing it bakes
	// again.
	launcher.SetDuplicate(before);
	CHECK(launcher.TakeBakeMessage(2) == 0);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(2) == 4);
	// The bake names the record clip's pattern in pattern mode; without a
	// Rec'n'Run pattern it shows an alert and sends nothing.
	launcher.SetCVMode(2, 0, CLauncher::kCVModePattern);
	launcher.SetClipPattern(2, 4, 0, 6);
	duplicate = CLauncher::BakeOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(2) == 7);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeUnipolar);
	duplicate = CLauncher::BakeOf(duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeBakeMessage(2) == 0);
	CHECK(launcher.GetAlert() == CLauncher::kAlertQuantiseNoPattern);
}

// Clearing and duplicating with patterns also act on the patterns of tracks
// whose output A is in pattern mode, with the clip's pattern; Rec'n'Run
// tracks as without; other tracks send nothing (docs/adr/0023).
void TestClearAndDuplicateWithPatterns() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(1, 0, CLauncher::kCVModePattern);
	launcher.SetClipPattern(1, 3, 0, 5);
	launcher.SetClipPattern(1, 6, 0, CLauncher::kNoPattern);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	launcher.SetCVMode(4, 0, CLauncher::kCVModeUnipolar);
	launcher.Advance(Stopped());
	// The duplicates and clears with patterns lie above the bake, laid out
	// as the others.
	CHECK(CLauncher::ClearOfButton(1, 3, 0, true) == 1 + 652 + 1 * 64 + 2 * 8 + 2);
	CHECK(CLauncher::DuplicateOfScene(2, 5, 0, true) == 1 + 652 + 8 * 64 + 1 * 8 + 4);
	// Without patterns, a track in pattern mode sends nothing.
	int duplicate = CLauncher::ClearOfButton(1, 3, 0);
	launcher.SetClipPresent(1, 3, false);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeClearMessage(1) == 0);
	// With patterns, the pattern of the clip cleared, 1..8.
	duplicate = CLauncher::ClearOfButton(1, 3, duplicate, true);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeClearMessage(1) == 6);
	// A Rec'n'Run track as without patterns; a clip without a pattern and a
	// track in unipolar mode send nothing.
	duplicate = CLauncher::ClearOfScene(6, duplicate, true);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeClearMessage(2) == 6);
	CHECK(launcher.TakeClearMessage(1) == 0);
	CHECK(launcher.TakeClearMessage(4) == 0);
	// A duplicate with patterns: from the source's pattern to the
	// destination's row.
	launcher.SetClipPresent(1, 3, true);
	duplicate = CLauncher::DuplicateOfButton(1, 3, 7, duplicate, true);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeDuplicateMessage(1) == (6 - 1) * 8 + 7);
	duplicate = CLauncher::DuplicateOfButton(1, 3, 7, duplicate);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeDuplicateMessage(1) == 0);
	duplicate = CLauncher::DuplicateOfScene(3, 8, duplicate, true);
	launcher.SetDuplicate(duplicate);
	CHECK(launcher.TakeDuplicateMessage(1) == (6 - 1) * 8 + 8);
	CHECK(launcher.TakeDuplicateMessage(2) == (3 - 1) * 8 + 8);
	CHECK(launcher.TakeDuplicateMessage(4) == 0);
}

// With patterns, only clips with a Rec'n'Run pattern flash in clear mode and
// source picking, and a track in pattern mode keeps its duplicates to
// itself; the scene buttons are as without.
void TestModesWithPatternsLights() {
	CLauncher launcher;
	FillGrid(launcher);
	launcher.SetCVMode(1, 0, CLauncher::kCVModePattern);
	launcher.SetClipPattern(1, 6, 0, CLauncher::kNoPattern);
	launcher.SetCVMode(2, 0, CLauncher::kCVModeRecNRun);
	launcher.SetCVMode(4, 0, CLauncher::kCVModeBipolar);
	const int modes[] = { CLauncher::kSetupClearModeWithPatterns, CLauncher::kSetupSourcePickingWithPatterns };
	for (int mode : modes) {
		launcher.SetSetup(mode);
		launcher.Advance(Stopped());
		CHECK(IsLight(launcher.GetLight(1, 3), CLauncher::kFlashing, CLauncher::DefaultColour(1)));
		CHECK(IsUnlit(launcher.GetLight(1, 6)));
		CHECK(IsLight(launcher.GetLight(2, 6), CLauncher::kFlashing, CLauncher::DefaultColour(2)));
		CHECK(IsUnlit(launcher.GetLight(4, 3)));
		CHECK(!IsUnlit(launcher.GetSceneLight(3)));
		CHECK(IsUnlit(launcher.GetClearLight()) == (mode != CLauncher::kSetupClearModeWithPatterns));
	}
	CHECK(launcher.GetModeColour() == CLauncher::kModeFuchsia);
	launcher.SetSetup(CLauncher::SetupForClipDestinationPicking(1, 3, true));
	launcher.Advance(Stopped());
	CHECK(IsLight(launcher.GetLight(1, 5), CLauncher::kFlashing, CLauncher::DefaultColour(1)));
	CHECK(IsUnlit(launcher.GetLight(3, 5)));
	// Without patterns, a pattern track's duplicates go anywhere.
	launcher.SetSetup(CLauncher::SetupForClipDestinationPicking(1, 3));
	launcher.Advance(Stopped());
	CHECK(!IsUnlit(launcher.GetLight(3, 5)));
}

int main() {
	TestRecNRunModeEmitsThePatternOfTheRow();
	TestRecNRunModeLightsTheRowInYellow();
	TestRecNRunSourceKeepsItsDuplicatesToItsTrack();
	TestDuplicateMessages();
	TestClearMessages();
	TestQuantiseModeLights();
	TestQuantiseButtonLights();
	TestQuantiseMessages();
	TestUndoMessages();
	TestBakeMessages();
	TestClearAndDuplicateWithPatterns();
	TestModesWithPatternsLights();
	TestAutoQuantisesThePatternsOfLiveTracks();
	TestQuantiseSetupIsAStepOfSetupMode();
	TestQuantiseSetupLights();
	TestTheDefaultQuantisation();
	TestInitialState();
	TestRecordState();
	TestRecordPicks();
	TestAlerts();
	TestRecordModeLights();
	TestLightsWhileRecording();
	TestRecordLightsForSurfaces();
	TestRecordingSeveralTracks();
	TestTakesStartedOneBatchApartAreOne();
	TestTakesFollowEachOther();
	TestOnlyAPickRecords();
	TestClipRecording();
	TestRecordingPickedJustAfterASwitchPoint();
	TestRecordingCalledOff();
	TestRecordBars();
	TestRecordingEnded();
	TestRecordingGoesOnThroughALoop();
	TestRecordingWhileStopped();
	TestPickingTheActiveClipRelaunchesIt();
	TestClickWhileStoppedTakesEffectAtOnce();
	TestClickWhilePlayingQueuesUntilSwitchPoint();
	TestStopButtonQueuesLikeALaunchButton();
	TestLastClickWins();
	TestClickingQueuedButtonAgainIsIgnored();
	TestClickingActiveButtonCancelsQueue();
	TestStoppingTransportPromotesQueued();
	TestJumpOverSwitchPointDoesNotFire();
	TestLoopWithoutSwitchPointKeepsQueue();
	TestSelectionChangeOnSwitchPointIsImmediate();
	TestSwitchPointsFollowTimeSignature();
	TestQueuedButtonFlashesOnTheBeat();
	TestOpenMakesSelectionsActive();
	TestClipEmitsItsPatternNotItsRow();
	TestNewClipPlaysThePatternOfItsRow();
	TestSelectingEmptyLaunchButtonStopsTheTrack();
	TestLaunchModeLights();
	TestEditingActiveClipWaitsForSwitchPoint();
	TestSwitchingActiveClipOffStopsAtOnce();
	TestStopLights();
	TestDefaultColourFollowsTheTrack();
	TestClipPickingFlashesEveryLaunchButton();
	TestFlashingGoesOnWhileStopped();
	TestClipEditingOfEmptyLaunchButtonShowsOnlyToggle();
	TestClipEditingShowsColoursAndPatterns();
	TestPatternsAreOrangeInEveryStep();
	TestUnipolarValueLightsTheValuesBelowIt();
	TestBipolarValueLightsTheValuesBackToZero();
	TestTransitionButtonShowsTheColourOfItsTransition();
	TestEditingFollowsTheCVModesOfThePickedTrack();
	TestLeavingSetupModeShowsTheEditedClip();
	TestButtonIndexAndSetupNumbering();
	TestOutOfRangeClipSettingsAreIgnored();
	TestOneActiveAndAtMostOneQueuedPerTrack();
	TestOutOfRangeSelectionIsIgnored();
	TestIntervalMeterFillsFromTheBottom();
	TestIntervalMeterColours();
	TestIntervalMeterFollowsTheSongPositionWhileStopped();
	TestIntervalMeterIsUnlitBeforeTheSongStarts();
	TestIntervalMeterDividesAnyTimeSignatureIntoEight();
	TestIntervalMeterRunsInClipEditing();
	TestLengthsInFourFour();
	TestBeatAndHalfBarFollowTheTimeSignature();
	TestNewDeviceHasFourBars();
	TestShorterLengthSwitchesSooner();
	TestImmediateNeverQueues();
	TestChangingLengthMovesTheNextSwitchPoint();
	TestChangingToImmediateFiresWhatIsQueued();
	TestIntervalMeterFollowsTheLength();
	TestClipPickingShowsTheLengthOnTheSceneButtons();
	TestSceneButtonsFlashWithTheLaunchButtons();
	TestOutOfRangeLengthIsIgnored();
	TestModeColourFollowsTheSetupStep();
	TestLogoShowsTheModeColour();
	TestLaunchLabelsAreLitOnlyInClipEditing();
	TestBackButtonShowsTheStepItGoesBackFrom();
	TestSetupButtonShowsTheStepOfSetupMode();
	TestBackLabelHasTheColourOfTheBackButton();
	TestSceneLabelsShowTheLength();

	TestNewFillInHasThePatternOfItsClipInWhite();
	TestFillInPlaysUntilTheNextSwitchPoint();
	TestNoPatternEmitsZero();
	TestFillInGivesWayToWhatIsQueued();
	TestFillInDoesNotEndOneBatchAfterAPress();
	TestPressingDuringAFillInDoesNothing();
	TestHoldingTheButtonTriggersOnlyOnce();
	TestLettingGoWhileTheFillInPlaysDoesNothing();
	TestEveryChangeOfTheButtonIsAPress();
	TestNoFillInWithTheLengthImmediate();
	TestFillInWaitsWhileTheTransportIsStopped();
	TestChangesToTheFillInTakeEffectAtOnce();
	TestEmptyLaunchButtonHasNoFillInToPlay();
	TestFillInLights();
	TestClearModeLightsWhatThereIsToClear();
	TestClearModeLetsTracksPlayOn();
	TestClearingThePlayingClipStopsAtOnce();
	TestClearingThePlayingClipWhileStoppedEmitsZero();
	TestClearingTheClipThatFillsInStopsAtOnce();
	TestClearingTheClipThatLandsStopsAtOnce();
	TestClearingAQueuedClipLeavesTheActiveOne();
	TestClearedClipComesBackAtTheSwitchPoint();
	TestClearButtonLights();
	TestClearModeIsNotASetupStep();
	TestDuplicateModeStates();
	TestSourcePickingLightsWhatThereIsToCopy();
	TestClipDestinationPickingLightsTheDestinations();
	TestSceneDestinationPickingLightsTheDestinations();
	TestDuplicateModeWearsFuchsia();
	TestDuplicateButtonLights();
	TestForwardButtonIsLitWhileItLeadsSomewhere();
	TestFillInEditingWithoutFillInShowsOnlyToggle();
	TestFillInEditingShowsColoursAndPatterns();
	TestIntervalMeterRunsInFillInEditing();

	TestNewDeviceHasTheLiveFunction();
	TestTheStopFunction();
	TestFunctionSelectButtonsWorkLikeRadioButtons();
	TestInLiveFunctionNoFunctionSelectButtonIsLit();
	TestNewDeviceHasNoTrackLive();
	TestLiveButtonsAreCyanAlsoWithoutClips();
	TestATrackStaysLiveInEveryFunction();
	TestMuteSilencesATrackAtOnceUntilTheNextSwitchPoint();
	TestSecondPressUnmutes();
	TestSeveralTracksCanBeMuted();
	TestHoldingAMuteButtonTogglesOnlyOnce();
	TestMuteInTheBatchAfterASwitchPointLastsTheWholeInterval();
	TestMuteLastsWithTheLengthImmediate();
	TestMuteWaitsWhileTheTransportIsStopped();
	TestMutesAndSolosEndWhenTheSongPositionJumps();
	TestMuteAndSoloNeedClips();
	TestSoloSilencesTheOtherTracksUntilTheNextSwitchPoint();
	TestSoloAndMuteCombine();
	TestMutedTrackPlaysNoFillIn();
	TestFunctionLights();

	TestCVModesOfANewDevice();
	TestUnipolarAndBipolarSteps();
	TestOutputsEmitTheValueOfTheirCVMode();
	TestEditingAValueTakesEffectAtOnce();
	TestStoppedTrackHoldsItsValue();
	TestMuteAndSoloLeaveUnipolarAndBipolarOutputsAlone();
	TestWithoutTransitionTheValueJumpsAtTheSwitchPoint();
	TestTransitionAMovesInAStraightLine();
	TestTheIncomingClipsTransitionDoesNotCount();
	TestTransitionBFollowsAnExponentialCurve();
	TestTransitionCMovesOnlyInTheLastBar();
	TestTransitionCWithOneBarIsLikeA();
	TestNoTransitionWithTheLengthImmediate();
	TestQueueingAnotherClipStartsOverFromWhereItIs();
	TestEditingTheQueuedValueStartsOver();
	TestCancellingJumpsBack();
	TestChangingTheCVModeDropsTheTransition();
	TestFillInWithoutTransitionJumpsAtThePress();
	TestFillInTransitionRisesToTheSwitchPoint();
	TestFillInTransitionDWaitsForTheLastBar();
	TestFillInHidesTheClipsTransition();
	TestFillInStartsFromWhatIsEmitted();
	TestChangedPatternOnAnyOutputFlashes();
	TestOutputLabelsFollowTheCVModeAndTransition();

	TestNewLandingHasThePatternOfItsClipInWhite();
	TestLandingPlaysForTheFirstSwitchIntervalOnly();
	TestLandingPlaysAfterStop();
	TestEveryTrackOfASceneLandsOnItsOwn();
	TestNoLandingWithoutASwitchPoint();
	TestChoosingTheActiveClipAgainDoesNotLand();
	TestJumpingEndsALanding();
	TestLandingTransitionAMovesInAStraightLine();
	TestLandingTransitionBSettlesSlowly();
	TestLandingTransitionsCAndDMoveOnlyInTheFirstBar();
	TestLandingTransitionCWithLessThanTwoBarsIsLikeA();
	TestTransitionMovesTowardsTheQueuedClipsLanding();
	TestQueueingDuringALandingStartsOverFromWhatIsEmitted();
	TestFillInLiesOverALanding();
	TestChangesToTheLandingTakeEffectAtOnce();
	TestMutedTrackPlaysNoLandingPattern();
	TestLandingEditingShowsTheLanding();
	TestClipLandsAgainAfterItsFillIn();
	TestOneBarPatternPlaysTheLandingsPatternsForOneBar();
	TestOneBarPatternMakesNoDifferenceWithOneBarOrLess();
	TestOneBarPatternSwitchInLandingEditing();
	TestFillInOneBarPatternPlaysInTheLastBar();
	TestRelaunchedClipLandsAtTheNextSwitchPoint();
	TestRelaunchCancelsWhatIsQueued();
	TestQueueingTakesARelaunchBack();
	TestNoRelaunchWithoutALandingOrSwitchPoint();
	TestHoldingTheRelaunchPressRelaunchesOnlyOnce();
	TestNoLandingAfterAFillInWhenSomethingIsQueued();
	TestClipWithoutAFillInDoesNotLandAfterThePress();

	TestIntroPlaysFromTheQueueUntilTheSwitchPoint();
	TestNoIntroWhileAnotherClipIsActive();
	TestNoIntroWithoutASwitchPointToWaitFor();
	TestIntroTransitionAMovesFromTheQueue();
	TestIntroTransitionBStartsSlowly();
	TestIntroTransitionCMovesOnlyInTheLastBar();
	TestIntroMovesTowardsTheLanding();
	TestIntroOneBarPatternPlaysInTheLastBar();
	TestMutedTrackPlaysNoIntroPattern();
	TestTakingTheClipBackDropsTheIntro();
	TestQueueingAnotherClipPlaysItsIntroInstead();
	TestJumpingDropsTheIntro();
	TestChangesToTheIntroTakeEffectAtOnce();
	TestNewIntroAndOutroHaveThePatternOfTheirClipInWhite();
	TestOneBarPatternSwitchInIntroAndOutroEditing();
	TestOutroPlaysForOneSwitchIntervalAfterStop();
	TestOutroTransitionAMovesFromWhatWasEmitted();
	TestOutroTransitionBLeavesQuickly();
	TestOutroTransitionCMovesOnlyInTheFirstBar();
	TestOutroOneBarPatternPlaysInTheFirstBar();
	TestOneBarPatternsChangeInTheBatchThatReachesTheBarLine();
	TestNoOutroWhenAnotherClipTakesOver();
	TestNoOutroWithoutASwitchPoint();
	TestOutroWaitsWhileTheTransportIsStopped();
	TestLaunchingDuringAnOutro();
	TestJumpingDropsTheOutro();
	TestOutroLiesOverAFillInAndALanding();
	TestOutputSettingsPackIntoOneNumber();
	TestAPressOfTheLitButtonRaisesByAQuarterStep();
	TestShownClipIsTheClipLaunchedLast();
	TestSceneButtonShowsTheLeftmostClip();
	TestShownClipInSetupMode();
	TestAShowPressShowsAClipWithoutLaunchingIt();
	TestValueTableOfAClipThatIsOnlyShown();
	TestOpeningShowsTheLeftmostActiveClip();
	TestValueTableShowsWhatIsSet();
	TestValueTableOfAnEmptyLaunchButtonIsBlank();
	TestValueTableFollowsWhatIsEmitted();
	TestValueTableDuringAFillIn();
	TestValueTableWithAOneBarPatternFillIn();
	TestValueTableDuringALanding();
	TestValueTableDuringAnIntro();
	TestValueTableDuringAnOutro();
	TestValueTableOutsideTheEditingSteps();
	TestGraphLevels();
	TestGraphRecordsWhatIsEmitted();
	TestGraphStandsStillWhileTheTransportIsStopped();
	TestGraphGoesOnAfterAJump();
	TestGraphStartsEmptyWhenTheLengthChanges();
	TestChangingTheCVModeEmptiesOneGraph();
	TestGraphShowsThePastOfAnotherTrack();
	TestSwitchesPackIntoOneNumber();

	return ReportChecks("Launcher");
}
