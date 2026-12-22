#pragma once

#include "PolyCV.h"

// Vocabulary follows CONTEXT.md: keyboard, live, live outputs, pedals,
// keyboard controls and keyboard switches.
//
// Passes on what the keyboard plays through the live outputs of every live
// track, one batch at a time: notes through the gate and note outputs in Poly
// CV (Blamsoft's PolyCV.h), controllers through the control output in
// Launchnik's own extension of Poly CV (see docs/adr/0014). Knows nothing of
// the host, so that it can be tested on the command line.
class CLive {
	public: static const int kTrackCount = 8;
	public: static const int kNoteCount = 128;
	public: static const int kControlCount = 8;
	public: static const int kSwitchCount = 8;

	// The controller numbers on the control output (see docs/adr/0014). Mod
	// wheel, pedals, controls and switches are their MIDI control change numbers;
	// pitch bend and channel aftertouch take numbers MIDI leaves undefined.
	public: static const int kModWheelNumber = 1;
	public: static const int kExpressionNumber = 11;
	public: static const int kPitchBendMSBNumber = 14;
	public: static const int kAftertouchNumber = 15;
	public: static const int kPitchBendLSBNumber = 46;
	public: static const int kSustainNumber = 64;
	public: static const int kFootSwitchNumber = 68;
	// The record message for Launchnik Rec'n'Run: 0 stop, 64 armed, 127
	// record.
	public: static const int kRecordNumber = 102;
	// The duplicate message for Launchnik Rec'n'Run: 0 for none, 1..64 for
	// a copy, 8 times the source pattern less 8, plus the destination
	// pattern.
	public: static const int kDuplicateNumber = 103;
	// The clear message for Launchnik Rec'n'Run: 0 for none, 1..8 for the
	// pattern to erase.
	public: static const int kClearNumber = 104;
	// The quantise message for Launchnik Rec'n'Run: 0 for none, 1..8 for the
	// pattern to quantise.
	public: static const int kQuantiseNumber = 105;
	// The length message for Launchnik Rec'n'Run: the length of the switch
	// intervals in bars, 1, 2, 4, 8 or 16, sent before each record.
	public: static const int kLengthNumber = 106;
	// The quantisation message for Launchnik Rec'n'Run: 0 for off, 1..84 for
	// a quantisation (see CLauncher::QuantisationMessage), sent before each
	// record and each quantise message, and not followed by 0 (see
	// docs/adr/0019).
	public: static const int kQuantisationNumber = 107;
	// The undo message for Launchnik Rec'n'Run: 0 for none, 1 to undo its
	// newest step not yet kept (see docs/adr/0020).
	public: static const int kUndoNumber = 108;
	// The bake message for Launchnik Rec'n'Run: 0 for none, 1..8 for the
	// pattern to bake (see docs/adr/0022).
	public: static const int kBakeNumber = 109;
	public: static int ControlNumber(int iControl);
	public: static int SwitchNumber(int iSwitch);

	// The Poly CV channels of the control output: a controller's number, then
	// its value, in one batch.
	public: static const int kNumberChannel = 0;
	public: static const int kValueChannel = 1;

	public: CLive();

	// A note of the keyboard: a velocity of 1..127 starts it, 0 ends it.
	public: void SetNote(int iNote, int iVelocity);
	// Pitch bend from 0 (down) to 1 (up), 0.5 at rest; mod wheel and channel
	// aftertouch from 0 to 1.
	public: void SetPitchBend(double iValue);
	public: void SetModWheel(double iValue);
	public: void SetAftertouch(double iValue);
	// The pedals: sustain and expression from 0 to 1, sustain being on from
	// 0.5, and the foot switch.
	public: void SetSustain(double iValue);
	public: void SetExpression(double iValue);
	public: void SetFootSwitch(bool iOn);
	// A keyboard control from 0 to 127, a keyboard switch on or off; both
	// counted from 0.
	public: void SetControl(int iControl, int iValue);
	public: void SetSwitch(int iSwitch, bool iOn);

	// Makes a track live or not. Becoming live, it sends every controller as
	// it is, but no note already held; no longer live, it ends every note it
	// is sounding and sends the sustain pedal and the foot switch as off.
	public: void SetLive(int iTrack, bool iLive);
	// The record message of a track's control output (see CLauncher::
	// GetRecordMessage). Each change is sent once, before any controller,
	// also while the track is not live, so that a stop always arrives. A
	// change to record is sent after the quantisation message and the length
	// message, in the batches before it, which carry iQuantisation (see
	// CLauncher::GetRecordQuantisation) and iBars (see
	// CLauncher::GetRecordBars). A new take, iNewTake, sends record again,
	// also right after another take, without a stop between them.
	public: void SetRecord(int iTrack, int iValue, int iBars, int iQuantisation, bool iNewTake = false);
	// Sends a duplicate message, 1..64, on a track's control output, then 0
	// in the next batch, so that the same copy again is a change. It goes
	// right after the record message, also while the track is not live, and
	// is never sent again; messages wait their turn.
	public: void Duplicate(int iTrack, int iMessage);
	// Sends a clear message, 1..8, in the same way, in turn with the
	// duplicate messages.
	public: void Clear(int iTrack, int iMessage);
	// Sends a quantise message, 1..8, in the same way, in turn with the
	// duplicate and clear messages, right after a quantisation message that
	// carries iQuantisation (see CLauncher::GetQuantiseQuantisation).
	public: void Quantise(int iTrack, int iMessage, int iQuantisation);
	// Sends the undo message, if iMessage is 1 (see
	// CLauncher::TakeUndoMessage), followed by 0.
	public: void Undo(int iTrack, int iMessage);
	// Sends a bake message, 1..8, followed by 0, in turn with the others
	// (see CLauncher::TakeBakeMessage).
	public: void Bake(int iTrack, int iMessage);
	public: bool IsLive(int iTrack) const;

	// Moves on by one batch: works out what the live outputs emit.
	public: void Advance();

	// What a track's live outputs emit in this batch.
	public: float GetGateValue(int iTrack) const;
	public: float GetNoteValue(int iTrack) const;
	public: float GetControlValue(int iTrack) const;

	// The controllers in the order the control output sends them, the least
	// significant bits of pitch bend right before the most significant ones;
	// sustain goes before all others.
	private: enum EController {
		kPitchBendLSB,
		kPitchBendMSB,
		kModWheel,
		kAftertouch,
		kSustain,
		kExpression,
		kFootSwitch,
		kFirstControl,
		kFirstSwitch = kFirstControl + kControlCount,
		kControllerCount = kFirstSwitch + kSwitchCount
	};
	private: static int ControllerNumber(int iController);
	private: void QueueMessage(int iTrack, int iNumber, int iValue, bool iFollowedByZero = true);
	private: static bool GoesOffWhenNotLive(int iController);
	private: void SetController(int iController, int iValue);

	// Note events waiting for the gate and note outputs, which take two a
	// batch; plenty for every key of a keyboard being pressed and let go.
	private: static const int kQueueSize = 512;
	// Duplicate, clear and quantise messages waiting for the control
	// output; far more than a user can make in the few milliseconds each
	// takes.
	private: static const int kMessageQueueSize = 16;
	private: struct TMessage {
		int fNumber;
		int fValue;
		bool fFollowedByZero;
	};
	private: struct TNoteEvent {
		unsigned char fNote;
		unsigned char fVelocity;
	};
	private: struct TTrack {
		bool fLive;
		bool fSounding[kNoteCount];
		TNoteEvent fQueue[kQueueSize];
		int fQueueStart;
		int fQueueCount;
		// Which controllers are still to be sent, and where to look first.
		bool fDirty[kControllerCount];
		int fNextController;
		int fRecord;
		bool fRecordDirty;
		int fRecordBars;
		bool fLengthDirty;
		int fRecordQuantisation;
		bool fQuantisationDirty;
		// Duplicate, clear and quantise messages waiting to be sent, and the
		// number of the last one sent while it still needs its 0, otherwise
		// 0.
		TMessage fMessages[kMessageQueueSize];
		int fMessageCount;
		int fMessageSent;
		PolyCV_sender_t fNoteSender;
		PolyCV_sender_t fControlSender;
		float fGateValue;
		float fNoteValue;
		float fControlValue;
	};
	private: void Queue(TTrack& ioTrack, int iNote, int iVelocity);
	private: int NextDirtyController(const TTrack& iTrack) const;
	private: void AdvanceTrack(TTrack& ioTrack);

	private: int fControllers[kControllerCount];
	private: TTrack fTracks[kTrackCount];
};
