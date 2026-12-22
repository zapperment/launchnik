// Command-line tests for the live outputs. Run with tests/run.sh.
//
// What CLive emits is read back with Blamsoft's reference receiver, the way a
// Poly CV instrument, or Launchnik Rec'n'Run, would read it.

#include "../Live.h"

#include "Check.h"

namespace {

// Reads one track's three live outputs, as a receiver at the other end of
// the cables would.
class CListener {
	public: explicit CListener(int iTrack) : fTrack(iTrack), fNotesValid(false), fControlValid(false), fEventCount(0) {
		for (int& value : fControllers) {
			value = -1;
		}
		for (int& velocity : fVelocities) {
			velocity = 0;
		}
	}

	// Reads one batch.
	public: void Listen(const CLive& iLive) {
		const float gate = iLive.GetGateValue(fTrack);
		const float note = iLive.GetNoteValue(fTrack);
		const float control = iLive.GetControlValue(fTrack);
		CHECK(gate < 0.0f && gate >= -1.0f);
		CHECK(note < 0.0f && note >= -1.0f);
		CHECK(control < 0.0f && control >= -1.0f);
		if (!fNotesValid) {
			const bool gateValid = fNotes.gate_handshake(gate) == 1;
			fNotesValid = fNotes.note_handshake(note) == 1 && gateValid;
		}
		else {
			fNotes.receive_values(note, gate);
			PolyCV_event_t event;
			while (fNotes.pop_event(&event)) {
				fVelocities[event.note] = event.gate;
				++fEventCount;
			}
		}
		if (!fControlValid) {
			fControlValid = fControl.note_handshake(control) == 1;
		}
		else {
			fControl.receive_note_value(control);
			// A batch carries a controller's number and its value; an event
			// comes only for whichever of the two has changed.
			bool changed = false;
			PolyCV_event_t event;
			while (fControl.pop_event(&event)) {
				if (event.channel == CLive::kNumberChannel) {
					fNumber = event.note;
				}
				else if (event.channel == CLive::kValueChannel) {
					fValue = event.note;
				}
				changed = true;
			}
			if (changed) {
				fControllers[fNumber] = fValue;
				if (fNumber == CLive::kPitchBendMSBNumber) {
					fAppliedBend = GetPitchBend();
				}
			}
		}
	}

	public: bool IsReady() const { return fNotesValid && fControlValid; }
	public: int GetVelocity(int iNote) const { return fVelocities[iNote]; }
	public: int GetController(int iNumber) const { return fControllers[iNumber]; }
	public: int GetEventCount() const { return fEventCount; }
	public: int GetPitchBend() const {
		return fControllers[CLive::kPitchBendMSBNumber] * 128 + fControllers[CLive::kPitchBendLSBNumber];
	}

	public: int GetAppliedBend() const { return fAppliedBend; }

	private: int fTrack;
	private: PolyCV_receiver_t fNotes;
	private: PolyCV_receiver_t fControl;
	private: bool fNotesValid;
	private: bool fControlValid;
	private: int fVelocities[CLive::kNoteCount];
	private: int fControllers[128];
	private: int fNumber = 0;
	private: int fValue = 0;
	private: int fAppliedBend = -1;
	private: int fEventCount;
};

void Run(CLive& ioLive, CListener& ioListener, int iBatches) {
	for (int i = 0; i < iBatches; ++i) {
		ioLive.Advance();
		ioListener.Listen(ioLive);
	}
}

// Until the receiver has had the handshake.
void Connect(CLive& ioLive, CListener& ioListener) {
	for (int i = 0; i < 300 && !ioListener.IsReady(); ++i) {
		ioLive.Advance();
		ioListener.Listen(ioLive);
	}
	CHECK(ioListener.IsReady());
}

void TestNewDeviceHasNoTrackLive() {
	CLive live;
	for (int track = 0; track < CLive::kTrackCount; ++track) {
		CHECK(!live.IsLive(track));
	}
}

void TestOutputsSendTheHandshake() {
	CLive live;
	CListener listener(4);
	Connect(live, listener);
}

void TestALiveTrackPassesNotesOn() {
	CLive live;
	CListener listener(2);
	Connect(live, listener);
	live.SetLive(2, true);
	live.SetNote(60, 100);
	Run(live, listener, 2);
	CHECK(listener.GetVelocity(60) == 100);
	live.SetNote(60, 0);
	Run(live, listener, 2);
	CHECK(listener.GetVelocity(60) == 0);
}

void TestATrackThatIsNotLivePassesNothing() {
	CLive live;
	CListener listener(3);
	Connect(live, listener);
	live.SetLive(2, true);
	live.SetNote(60, 100);
	Run(live, listener, 4);
	CHECK(listener.GetVelocity(60) == 0);
	CHECK(listener.GetEventCount() == 0);
}

void TestAChordReachesEveryLiveTrack() {
	CLive live;
	CListener first(0);
	CListener last(7);
	Connect(live, first);
	Connect(live, last);
	live.SetLive(0, true);
	live.SetLive(7, true);
	const int chord[] = { 48, 52, 55, 59, 62, 64, 67 };
	for (int note : chord) {
		live.SetNote(note, 90);
	}
	// Two notes a batch.
	for (int i = 0; i < 4; ++i) {
		live.Advance();
		first.Listen(live);
		last.Listen(live);
	}
	for (int note : chord) {
		CHECK(first.GetVelocity(note) == 90);
		CHECK(last.GetVelocity(note) == 90);
	}
	for (int note : chord) {
		live.SetNote(note, 0);
	}
	for (int i = 0; i < 4; ++i) {
		live.Advance();
		first.Listen(live);
		last.Listen(live);
	}
	for (int note : chord) {
		CHECK(first.GetVelocity(note) == 0);
		CHECK(last.GetVelocity(note) == 0);
	}
}

void TestANoteHeldWhenATrackBecomesLiveDoesNotSound() {
	CLive live;
	CListener listener(1);
	Connect(live, listener);
	live.SetNote(60, 100);
	live.SetLive(1, true);
	Run(live, listener, 4);
	CHECK(listener.GetVelocity(60) == 0);
	// Nor does letting go of it send anything.
	live.SetNote(60, 0);
	Run(live, listener, 4);
	CHECK(listener.GetEventCount() == 0);
	// The next one does.
	live.SetNote(62, 80);
	Run(live, listener, 2);
	CHECK(listener.GetVelocity(62) == 80);
}

void TestATrackNoLongerLiveEndsItsNotes() {
	CLive live;
	CListener listener(5);
	Connect(live, listener);
	live.SetLive(5, true);
	live.SetNote(60, 100);
	live.SetNote(64, 100);
	Run(live, listener, 2);
	CHECK(listener.GetVelocity(60) == 100);
	CHECK(listener.GetVelocity(64) == 100);
	live.SetLive(5, false);
	Run(live, listener, 2);
	CHECK(listener.GetVelocity(60) == 0);
	CHECK(listener.GetVelocity(64) == 0);
	// Letting go of the keys later sends nothing more.
	const int events = listener.GetEventCount();
	live.SetNote(60, 0);
	live.SetNote(64, 0);
	Run(live, listener, 4);
	CHECK(listener.GetEventCount() == events);
}

void TestEveryKeyAtOnceGetsThrough() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	live.SetLive(0, true);
	for (int note = 0; note < CLive::kNoteCount; ++note) {
		live.SetNote(note, 1 + note % 127);
	}
	Run(live, listener, CLive::kNoteCount / 2);
	for (int note = 0; note < CLive::kNoteCount; ++note) {
		CHECK(listener.GetVelocity(note) == 1 + note % 127);
	}
	live.SetLive(0, false);
	Run(live, listener, CLive::kNoteCount / 2);
	for (int note = 0; note < CLive::kNoteCount; ++note) {
		CHECK(listener.GetVelocity(note) == 0);
	}
}

void TestALiveTrackPassesControllersOn() {
	CLive live;
	CListener listener(6);
	Connect(live, listener);
	live.SetLive(6, true);
	Run(live, listener, 30);
	live.SetModWheel(1.0);
	live.SetAftertouch(0.5);
	live.SetPitchBend(0.75);
	live.SetControl(0, 10);
	live.SetControl(7, 127);
	live.SetSwitch(3, true);
	Run(live, listener, 30);
	CHECK(listener.GetController(CLive::kModWheelNumber) == 127);
	CHECK(listener.GetController(CLive::kAftertouchNumber) == 64);
	CHECK(listener.GetPitchBend() == 12288);
	CHECK(listener.GetController(71) == 10);
	CHECK(listener.GetController(92) == 127);
	CHECK(listener.GetController(78) == 127);
	CHECK(listener.GetController(75) == 0);
	live.SetSwitch(3, false);
	Run(live, listener, 2);
	CHECK(listener.GetController(78) == 0);
}

void TestATrackThatBecomesLiveSendsEveryController() {
	CLive live;
	CListener listener(4);
	Connect(live, listener);
	live.SetModWheel(0.5);
	live.SetControl(2, 33);
	live.SetLive(4, true);
	Run(live, listener, 30);
	CHECK(listener.GetController(CLive::kModWheelNumber) == 64);
	CHECK(listener.GetController(73) == 33);
	CHECK(listener.GetController(CLive::kAftertouchNumber) == 0);
	CHECK(listener.GetPitchBend() == 8192);
	for (int control = 0; control < CLive::kControlCount; ++control) {
		CHECK(listener.GetController(CLive::ControlNumber(control)) >= 0);
		CHECK(listener.GetController(CLive::SwitchNumber(control)) == 0);
	}
}

void TestALiveTrackPassesPedalsOn() {
	CLive live;
	CListener listener(6);
	Connect(live, listener);
	live.SetLive(6, true);
	Run(live, listener, 30);
	CHECK(listener.GetController(64) == 0);
	CHECK(listener.GetController(11) == 0);
	CHECK(listener.GetController(68) == 0);
	live.SetSustain(0.5);
	live.SetExpression(0.5);
	live.SetFootSwitch(true);
	Run(live, listener, 4);
	CHECK(listener.GetController(64) == 127);
	CHECK(listener.GetController(11) == 64);
	CHECK(listener.GetController(68) == 127);
	live.SetSustain(0.49);
	live.SetExpression(1.0);
	live.SetFootSwitch(false);
	Run(live, listener, 4);
	CHECK(listener.GetController(64) == 0);
	CHECK(listener.GetController(11) == 127);
	CHECK(listener.GetController(68) == 0);
}

void TestATrackNoLongerLivePutsItsPedalsOff() {
	CLive live;
	CListener listener(3);
	Connect(live, listener);
	live.SetLive(3, true);
	live.SetSustain(1.0);
	live.SetExpression(1.0);
	live.SetFootSwitch(true);
	live.SetModWheel(1.0);
	Run(live, listener, 30);
	live.SetLive(3, false);
	Run(live, listener, 4);
	CHECK(listener.GetController(64) == 0);
	CHECK(listener.GetController(68) == 0);
	CHECK(listener.GetController(11) == 127);
	CHECK(listener.GetController(CLive::kModWheelNumber) == 127);
	// Live again with the pedals still down, they are sent as down.
	live.SetLive(3, true);
	Run(live, listener, 30);
	CHECK(listener.GetController(64) == 127);
	CHECK(listener.GetController(68) == 127);
}

void TestSustainGoesFirst() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	live.SetLive(0, true);
	Run(live, listener, 30);
	live.SetPitchBend(1.0);
	live.SetModWheel(1.0);
	live.SetControl(0, 99);
	live.SetSustain(1.0);
	Run(live, listener, 1);
	CHECK(listener.GetController(64) == 127);
	CHECK(listener.GetController(CLive::kModWheelNumber) == 0);
	Run(live, listener, 4);
	CHECK(listener.GetPitchBend() == 16383);
	CHECK(listener.GetController(CLive::kModWheelNumber) == 127);
	CHECK(listener.GetController(71) == 99);
}

// A receiver that, like Rec'n'Run, applies the bend when the most significant
// bits arrive gets a bend that changes only the least significant ones.
void TestTheMostSignificantBitsAlwaysFollow() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	live.SetLive(0, true);
	Run(live, listener, 30);
	live.SetPitchBend(0.5 + 8.0 / 16384);
	Run(live, listener, 4);
	CHECK(listener.GetAppliedBend() == 8200);
	live.SetPitchBend(0.5);
	Run(live, listener, 4);
	CHECK(listener.GetAppliedBend() == 8192);
}

void TestAMovingPitchBendHoldsNothingUp() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	live.SetLive(0, true);
	Run(live, listener, 30);
	live.SetModWheel(1.0);
	for (int i = 0; i < 6; ++i) {
		live.SetPitchBend(0.5 + 0.05 * i);
		live.Advance();
		listener.Listen(live);
	}
	CHECK(listener.GetController(CLive::kModWheelNumber) == 127);
}

void TestPitchBendIsSentInFourteenBits() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	live.SetLive(0, true);
	Run(live, listener, 30);
	live.SetPitchBend(0.0);
	Run(live, listener, 4);
	CHECK(listener.GetPitchBend() == 0);
	live.SetPitchBend(1.0);
	Run(live, listener, 4);
	CHECK(listener.GetPitchBend() == 16383);
	live.SetPitchBend(0.5 + 1.0 / 16384);
	Run(live, listener, 4);
	CHECK(listener.GetPitchBend() == 8193);
}

void TestControllerNumbers() {
	CHECK(CLive::ControlNumber(0) == 71);
	CHECK(CLive::ControlNumber(3) == 74);
	CHECK(CLive::ControlNumber(4) == 89);
	CHECK(CLive::ControlNumber(7) == 92);
	CHECK(CLive::SwitchNumber(0) == 75);
	CHECK(CLive::SwitchNumber(3) == 78);
	CHECK(CLive::SwitchNumber(4) == 93);
	CHECK(CLive::SwitchNumber(7) == 96);
	CHECK(CLive::ControlNumber(8) == -1);
	CHECK(CLive::SwitchNumber(-1) == -1);
}

// The record message goes before every controller, sustain included, and
// reaches the other end also from a track that is not live.
void TestTheRecordMessageGoesFirst() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	live.SetLive(0, true);
	Run(live, listener, 30);
	live.SetSustain(1.0);
	live.SetRecord(0, 64, 4, 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kRecordNumber) == 64);
	CHECK(listener.GetController(64) != 127);
	Run(live, listener, 1);
	CHECK(listener.GetController(64) == 127);
	live.SetRecord(0, 127, 4, 0);
	// After the quantisation message and the length message.
	Run(live, listener, 3);
	CHECK(listener.GetController(CLive::kRecordNumber) == 127);
	// The same value again is no new message.
	live.SetRecord(0, 127, 4, 0);
	live.SetModWheel(1.0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kModWheelNumber) == 127);
	live.SetLive(0, false);
	live.SetRecord(0, 0, 4, 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kRecordNumber) == 0);
}

// Each record that starts recording follows the quantisation message and the
// length message, in the batches before it; armed and stop do not.
void TestTheLengthMessageGoesBeforeRecord() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	Run(live, listener, 30);
	live.SetRecord(0, 64, 2, 17);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kRecordNumber) == 64);
	CHECK(listener.GetController(CLive::kLengthNumber) == -1);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == -1);
	live.SetRecord(0, 127, 2, 17);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 17);
	CHECK(listener.GetController(CLive::kLengthNumber) == -1);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kLengthNumber) == 2);
	CHECK(listener.GetController(CLive::kRecordNumber) == 64);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kRecordNumber) == 127);
	// A new take right after another sends all three again, without a stop.
	live.SetRecord(0, 127, 8, 21, true);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 21);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kLengthNumber) == 8);
	CHECK(listener.GetController(CLive::kRecordNumber) == 127);
	live.SetRecord(0, 127, 2, 17, true);
	Run(live, listener, 3);
	live.SetRecord(0, 0, 16, 5);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kRecordNumber) == 0);
	CHECK(listener.GetController(CLive::kLengthNumber) == 2);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 17);
	live.SetRecord(0, 127, 16, 0);
	Run(live, listener, 3);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 0);
	CHECK(listener.GetController(CLive::kLengthNumber) == 16);
	CHECK(listener.GetController(CLive::kRecordNumber) == 127);
}

// A duplicate message follows the record message, and is followed by 0, so
// that the same copy twice is two messages; it reaches the other end also
// from a track that is not live, and messages wait their turn.
void TestDuplicateMessages() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	Run(live, listener, 30);
	live.SetRecord(0, 64, 4, 0);
	live.Duplicate(0, 42);
	live.Duplicate(0, 42);
	live.Duplicate(0, 0);
	live.Duplicate(0, 65);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kRecordNumber) == 64);
	CHECK(listener.GetController(CLive::kDuplicateNumber) != 42);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 42);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 42);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 0);
	// Nonsense was ignored, and becoming live sends no message again.
	live.SetLive(0, true);
	Run(live, listener, 40);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 0);
}

void TestClearMessages() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	Run(live, listener, 30);
	// Clear messages wait their turn with duplicate messages, in order.
	live.Duplicate(0, 42);
	live.Clear(0, 6);
	live.Clear(0, 0);
	live.Clear(0, 9);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 42);
	CHECK(listener.GetController(CLive::kClearNumber) != 6);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kClearNumber) == 6);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kClearNumber) == 0);
	// Nonsense was ignored, and becoming live sends no message again.
	live.SetLive(0, true);
	Run(live, listener, 40);
	CHECK(listener.GetController(CLive::kClearNumber) == 0);
	CHECK(listener.GetController(CLive::kDuplicateNumber) == 0);
}

void TestUndoMessages() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	Run(live, listener, 30);
	// Undo messages wait their turn with clear messages, in order.
	live.Clear(0, 3);
	live.Undo(0, 1);
	live.Undo(0, 0);
	live.Undo(0, 2);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kClearNumber) == 3);
	CHECK(listener.GetController(CLive::kUndoNumber) != 1);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kClearNumber) == 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kUndoNumber) == 1);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kUndoNumber) == 0);
	// Nonsense was ignored, and becoming live sends no message again.
	live.SetLive(0, true);
	Run(live, listener, 40);
	CHECK(listener.GetController(CLive::kUndoNumber) == 0);
}

void TestBakeMessages() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	Run(live, listener, 30);
	// Bake messages wait their turn with the others, in order.
	live.Undo(0, 1);
	live.Bake(0, 6);
	live.Bake(0, 0);
	live.Bake(0, 9);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kUndoNumber) == 1);
	CHECK(listener.GetController(CLive::kBakeNumber) != 6);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kUndoNumber) == 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kBakeNumber) == 6);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kBakeNumber) == 0);
	// Nonsense was ignored.
	Run(live, listener, 40);
	CHECK(listener.GetController(CLive::kBakeNumber) == 0);
}

void TestQuantiseMessages() {
	CLive live;
	CListener listener(0);
	Connect(live, listener);
	Run(live, listener, 30);
	// Quantise messages wait their turn with clear messages, in order, each
	// after a quantisation message, which no 0 follows.
	live.Clear(0, 3);
	live.Quantise(0, 5, 84);
	live.Quantise(0, 0, 1);
	live.Quantise(0, 9, 1);
	live.Quantise(0, 2, 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kClearNumber) == 3);
	CHECK(listener.GetController(CLive::kQuantiseNumber) != 5);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kClearNumber) == 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 84);
	CHECK(listener.GetController(CLive::kQuantiseNumber) != 5);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantiseNumber) == 5);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 84);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantiseNumber) == 0);
	// Turning quantisation off is a quantisation of 0.
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 0);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantiseNumber) == 2);
	Run(live, listener, 1);
	CHECK(listener.GetController(CLive::kQuantiseNumber) == 0);
	// Nonsense was ignored.
	live.SetLive(0, true);
	Run(live, listener, 40);
	CHECK(listener.GetController(CLive::kQuantiseNumber) == 0);
	CHECK(listener.GetController(CLive::kQuantisationNumber) == 0);
}

} // namespace

int main() {
	TestDuplicateMessages();
	TestClearMessages();
	TestUndoMessages();
	TestBakeMessages();
	TestQuantiseMessages();
	TestNewDeviceHasNoTrackLive();
	TestOutputsSendTheHandshake();
	TestALiveTrackPassesNotesOn();
	TestATrackThatIsNotLivePassesNothing();
	TestAChordReachesEveryLiveTrack();
	TestANoteHeldWhenATrackBecomesLiveDoesNotSound();
	TestATrackNoLongerLiveEndsItsNotes();
	TestEveryKeyAtOnceGetsThrough();
	TestALiveTrackPassesControllersOn();
	TestATrackThatBecomesLiveSendsEveryController();
	TestALiveTrackPassesPedalsOn();
	TestATrackNoLongerLivePutsItsPedalsOff();
	TestSustainGoesFirst();
	TestTheRecordMessageGoesFirst();
	TestTheLengthMessageGoesBeforeRecord();
	TestTheMostSignificantBitsAlwaysFollow();
	TestAMovingPitchBendHoldsNothingUp();
	TestPitchBendIsSentInFourteenBits();
	TestControllerNumbers();

	return ReportChecks("Live");
}
