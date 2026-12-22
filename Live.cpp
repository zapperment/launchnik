#include "Live.h"

namespace {

const int kControlNumbers[CLive::kControlCount] = { 71, 72, 73, 74, 89, 90, 91, 92 };
const int kSwitchNumbers[CLive::kSwitchCount] = { 75, 76, 77, 78, 93, 94, 95, 96 };

// Pitch bend in 14 bits, 8192 at rest, as in MIDI.
const int kPitchBendRange = 16384;
const int kPitchBendRest = 8192;

int Clamp(int iValue, int iMin, int iMax) {
	return iValue < iMin ? iMin : (iValue > iMax ? iMax : iValue);
}

// A value from 0 to 1 in 7 bits, rounded.
int SevenBits(double iValue) {
	return Clamp(static_cast<int>(iValue * 127.0 + 0.5), 0, 127);
}

} // namespace

int CLive::ControlNumber(int iControl) {
	return iControl >= 0 && iControl < kControlCount ? kControlNumbers[iControl] : -1;
}

int CLive::SwitchNumber(int iSwitch) {
	return iSwitch >= 0 && iSwitch < kSwitchCount ? kSwitchNumbers[iSwitch] : -1;
}

int CLive::ControllerNumber(int iController) {
	switch (iController) {
		case kPitchBendLSB: return kPitchBendLSBNumber;
		case kPitchBendMSB: return kPitchBendMSBNumber;
		case kModWheel: return kModWheelNumber;
		case kAftertouch: return kAftertouchNumber;
		case kSustain: return kSustainNumber;
		case kExpression: return kExpressionNumber;
		case kFootSwitch: return kFootSwitchNumber;
		default: break;
	}
	if (iController < kFirstSwitch) {
		return ControlNumber(iController - kFirstControl);
	}
	return SwitchNumber(iController - kFirstSwitch);
}

bool CLive::GoesOffWhenNotLive(int iController) {
	return iController == kSustain || iController == kFootSwitch;
}

CLive::CLive() {
	for (int& value : fControllers) {
		value = 0;
	}
	fControllers[kPitchBendLSB] = kPitchBendRest % 128;
	fControllers[kPitchBendMSB] = kPitchBendRest / 128;
	for (TTrack& track : fTracks) {
		track.fLive = false;
		for (bool& sounding : track.fSounding) {
			sounding = false;
		}
		track.fQueueStart = 0;
		track.fQueueCount = 0;
		for (bool& dirty : track.fDirty) {
			dirty = false;
		}
		track.fNextController = 0;
		track.fRecord = 0;
		track.fRecordDirty = false;
		track.fRecordBars = 4;
		track.fLengthDirty = false;
		track.fRecordQuantisation = 0;
		track.fQuantisationDirty = false;
		track.fMessageCount = 0;
		track.fMessageSent = 0;
		track.fGateValue = 0.0f;
		track.fNoteValue = 0.0f;
		track.fControlValue = 0.0f;
	}
}

void CLive::Queue(TTrack& ioTrack, int iNote, int iVelocity) {
	if (ioTrack.fQueueCount == kQueueSize) {
		return;
	}
	TNoteEvent& event = ioTrack.fQueue[(ioTrack.fQueueStart + ioTrack.fQueueCount) % kQueueSize];
	event.fNote = static_cast<unsigned char>(iNote);
	event.fVelocity = static_cast<unsigned char>(iVelocity);
	++ioTrack.fQueueCount;
}

void CLive::SetNote(int iNote, int iVelocity) {
	if (iNote < 0 || iNote >= kNoteCount) {
		return;
	}
	const int velocity = Clamp(iVelocity, 0, 127);
	for (TTrack& track : fTracks) {
		if (velocity > 0) {
			if (track.fLive && !track.fSounding[iNote]) {
				track.fSounding[iNote] = true;
				Queue(track, iNote, velocity);
			}
		}
		else if (track.fSounding[iNote]) {
			track.fSounding[iNote] = false;
			Queue(track, iNote, 0);
		}
	}
}

void CLive::SetController(int iController, int iValue) {
	if (fControllers[iController] == iValue) {
		return;
	}
	fControllers[iController] = iValue;
	for (TTrack& track : fTracks) {
		if (track.fLive) {
			track.fDirty[iController] = true;
		}
	}
}

void CLive::SetPitchBend(double iValue) {
	const int bend = Clamp(static_cast<int>(iValue * kPitchBendRange), 0, kPitchBendRange - 1);
	SetController(kPitchBendLSB, bend % 128);
	SetController(kPitchBendMSB, bend / 128);
}

void CLive::SetModWheel(double iValue) {
	SetController(kModWheel, SevenBits(iValue));
}

void CLive::SetAftertouch(double iValue) {
	SetController(kAftertouch, SevenBits(iValue));
}

void CLive::SetSustain(double iValue) {
	SetController(kSustain, iValue >= 0.5 ? 127 : 0);
}

void CLive::SetExpression(double iValue) {
	SetController(kExpression, SevenBits(iValue));
}

void CLive::SetFootSwitch(bool iOn) {
	SetController(kFootSwitch, iOn ? 127 : 0);
}

void CLive::SetControl(int iControl, int iValue) {
	if (iControl >= 0 && iControl < kControlCount) {
		SetController(kFirstControl + iControl, Clamp(iValue, 0, 127));
	}
}

void CLive::SetSwitch(int iSwitch, bool iOn) {
	if (iSwitch >= 0 && iSwitch < kSwitchCount) {
		SetController(kFirstSwitch + iSwitch, iOn ? 127 : 0);
	}
}

void CLive::SetLive(int iTrack, bool iLive) {
	if (iTrack < 0 || iTrack >= kTrackCount || fTracks[iTrack].fLive == iLive) {
		return;
	}
	TTrack& track = fTracks[iTrack];
	track.fLive = iLive;
	for (int controller = 0; controller < kControllerCount; ++controller) {
		track.fDirty[controller] = iLive || GoesOffWhenNotLive(controller);
	}
	track.fNextController = 0;
	if (!iLive) {
		for (int note = 0; note < kNoteCount; ++note) {
			if (track.fSounding[note]) {
				track.fSounding[note] = false;
				Queue(track, note, 0);
			}
		}
	}
}

void CLive::SetRecord(int iTrack, int iValue, int iBars, int iQuantisation, bool iNewTake) {
	if (iTrack < 0 || iTrack >= kTrackCount) {
		return;
	}
	const int value = Clamp(iValue, 0, 127);
	if (fTracks[iTrack].fRecord != value || iNewTake) {
		fTracks[iTrack].fRecord = value;
		fTracks[iTrack].fRecordDirty = true;
		// A receiver reads 96 and above as record.
		if (value >= 96) {
			fTracks[iTrack].fRecordBars = Clamp(iBars, 1, 16);
			fTracks[iTrack].fLengthDirty = true;
			fTracks[iTrack].fRecordQuantisation = Clamp(iQuantisation, 0, 84);
			fTracks[iTrack].fQuantisationDirty = true;
		}
	}
}

void CLive::Duplicate(int iTrack, int iMessage) {
	if (iMessage >= 1 && iMessage <= 64) {
		QueueMessage(iTrack, kDuplicateNumber, iMessage);
	}
}

void CLive::Clear(int iTrack, int iMessage) {
	if (iMessage >= 1 && iMessage <= 8) {
		QueueMessage(iTrack, kClearNumber, iMessage);
	}
}

void CLive::Quantise(int iTrack, int iMessage, int iQuantisation) {
	if (iMessage >= 1 && iMessage <= 8) {
		QueueMessage(iTrack, kQuantisationNumber, Clamp(iQuantisation, 0, 84), false);
		QueueMessage(iTrack, kQuantiseNumber, iMessage);
	}
}

void CLive::Undo(int iTrack, int iMessage) {
	if (iMessage == 1) {
		QueueMessage(iTrack, kUndoNumber, 1);
	}
}

void CLive::Bake(int iTrack, int iMessage) {
	if (iMessage >= 1 && iMessage <= 8) {
		QueueMessage(iTrack, kBakeNumber, iMessage);
	}
}

void CLive::QueueMessage(int iTrack, int iNumber, int iValue, bool iFollowedByZero) {
	if (iTrack < 0 || iTrack >= kTrackCount) {
		return;
	}
	TTrack& track = fTracks[iTrack];
	if (track.fMessageCount < kMessageQueueSize) {
		TMessage& message = track.fMessages[track.fMessageCount++];
		message.fNumber = iNumber;
		message.fValue = iValue;
		message.fFollowedByZero = iFollowedByZero;
	}
}

bool CLive::IsLive(int iTrack) const {
	return iTrack >= 0 && iTrack < kTrackCount && fTracks[iTrack].fLive;
}

int CLive::NextDirtyController(const TTrack& iTrack) const {
	if (iTrack.fDirty[kSustain]) {
		return kSustain;
	}
	for (int i = 0; i < kControllerCount; ++i) {
		const int controller = (iTrack.fNextController + i) % kControllerCount;
		if (iTrack.fDirty[controller]) {
			return controller;
		}
	}
	return -1;
}

void CLive::AdvanceTrack(TTrack& ioTrack) {
	// The gate and note outputs take two events a batch.
	for (int i = 0; i < 2 && ioTrack.fQueueCount > 0; ++i) {
		const TNoteEvent& event = ioTrack.fQueue[ioTrack.fQueueStart];
		ioTrack.fNoteSender.push_event(0, event.fNote, event.fVelocity);
		ioTrack.fQueueStart = (ioTrack.fQueueStart + 1) % kQueueSize;
		--ioTrack.fQueueCount;
	}
	ioTrack.fNoteValue = ioTrack.fNoteSender.pop_polynote_value();
	ioTrack.fGateValue = ioTrack.fNoteSender.pop_polygate_value();

	// The control output takes one controller a batch, its number and its
	// value as the two events, taking turns so that a pitch bend that keeps
	// moving does not hold up the others. Only sustain goes first, since
	// Rec'n'Run holds notes with it. The record message goes before all of
	// them, since it starts recording at a switch point, and the quantisation
	// message and the length message before a record.
	if (ioTrack.fQuantisationDirty) {
		ioTrack.fQuantisationDirty = false;
		ioTrack.fControlSender.push_note_event(kNumberChannel, static_cast<TJBox_UInt8>(kQuantisationNumber));
		ioTrack.fControlSender.push_note_event(kValueChannel, static_cast<TJBox_UInt8>(ioTrack.fRecordQuantisation));
		ioTrack.fControlValue = ioTrack.fControlSender.pop_polynote_value();
		return;
	}
	if (ioTrack.fLengthDirty) {
		ioTrack.fLengthDirty = false;
		ioTrack.fControlSender.push_note_event(kNumberChannel, static_cast<TJBox_UInt8>(kLengthNumber));
		ioTrack.fControlSender.push_note_event(kValueChannel, static_cast<TJBox_UInt8>(ioTrack.fRecordBars));
		ioTrack.fControlValue = ioTrack.fControlSender.pop_polynote_value();
		return;
	}
	if (ioTrack.fRecordDirty) {
		ioTrack.fRecordDirty = false;
		ioTrack.fControlSender.push_note_event(kNumberChannel, static_cast<TJBox_UInt8>(kRecordNumber));
		ioTrack.fControlSender.push_note_event(kValueChannel, static_cast<TJBox_UInt8>(ioTrack.fRecord));
		ioTrack.fControlValue = ioTrack.fControlSender.pop_polynote_value();
		return;
	}
	// The duplicate, clear, quantisation and quantise messages follow, each
	// but the quantisation message followed by its 0.
	if (ioTrack.fMessageSent != 0 || ioTrack.fMessageCount > 0) {
		int number = ioTrack.fMessageSent;
		int value = 0;
		if (ioTrack.fMessageSent != 0) {
			ioTrack.fMessageSent = 0;
		}
		else {
			number = ioTrack.fMessages[0].fNumber;
			value = ioTrack.fMessages[0].fValue;
			const bool followedByZero = ioTrack.fMessages[0].fFollowedByZero;
			for (int i = 1; i < ioTrack.fMessageCount; ++i) {
				ioTrack.fMessages[i - 1] = ioTrack.fMessages[i];
			}
			--ioTrack.fMessageCount;
			ioTrack.fMessageSent = followedByZero ? number : 0;
		}
		ioTrack.fControlSender.push_note_event(kNumberChannel, static_cast<TJBox_UInt8>(number));
		ioTrack.fControlSender.push_note_event(kValueChannel, static_cast<TJBox_UInt8>(value));
		ioTrack.fControlValue = ioTrack.fControlSender.pop_polynote_value();
		return;
	}
	const int controller = NextDirtyController(ioTrack);
	if (controller >= 0) {
		const int value = !ioTrack.fLive && GoesOffWhenNotLive(controller) ? 0 : fControllers[controller];
		ioTrack.fDirty[controller] = false;
		ioTrack.fControlSender.push_note_event(kNumberChannel, static_cast<TJBox_UInt8>(ControllerNumber(controller)));
		ioTrack.fControlSender.push_note_event(kValueChannel, static_cast<TJBox_UInt8>(value));
		if (controller != kSustain) {
			ioTrack.fNextController = (controller + 1) % kControllerCount;
		}
		// A receiver applies the bend when the most significant bits arrive,
		// so they follow also when only the least significant ones changed.
		if (controller == kPitchBendLSB) {
			ioTrack.fDirty[kPitchBendMSB] = true;
		}
	}
	ioTrack.fControlValue = ioTrack.fControlSender.pop_polynote_value();
}

void CLive::Advance() {
	for (TTrack& track : fTracks) {
		AdvanceTrack(track);
	}
}

float CLive::GetGateValue(int iTrack) const {
	return iTrack >= 0 && iTrack < kTrackCount ? fTracks[iTrack].fGateValue : 0.0f;
}

float CLive::GetNoteValue(int iTrack) const {
	return iTrack >= 0 && iTrack < kTrackCount ? fTracks[iTrack].fNoteValue : 0.0f;
}

float CLive::GetControlValue(int iTrack) const {
	return iTrack >= 0 && iTrack < kTrackCount ? fTracks[iTrack].fControlValue : 0.0f;
}
