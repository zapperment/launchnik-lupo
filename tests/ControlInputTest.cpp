// Command-line tests for reading the control input. Run with tests/run.sh.
//
// Launchnik's control output is sent with Blamsoft's reference sender, as
// Launchnik sends it: pairs of a controller number and a value (Launchnik's
// ADR 0014).

#include "../ControlInput.h"

#include "Check.h"

namespace {

class CSender {
	public: void Controller(int iNumber, int iValue) {
		fControl.push_note_event(CControlInput::kNumberChannel, static_cast<TJBox_UInt8>(iNumber));
		fControl.push_note_event(CControlInput::kValueChannel, static_cast<TJBox_UInt8>(iValue));
	}
	public: void Send(CControlInput& ioInput) {
		ioInput.Receive(true, fControl.pop_polynote_value());
	}
	private: PolyCV_sender_t fControl;
};

void Connect(CSender& ioSender, CControlInput& ioInput) {
	for (int i = 0; i < 10; ++i) {
		ioSender.Send(ioInput);
	}
}

// Sends batches until iArrived says something came; returns whether it did.
template <typename F>
bool SendUntil(CSender& ioSender, CControlInput& ioInput, F iArrived) {
	for (int i = 0; i < 4; ++i) {
		ioSender.Send(ioInput);
		if (iArrived()) {
			return true;
		}
	}
	return false;
}

CControlInput::ERecordMessage NextRecordMessage(CSender& ioSender, CControlInput& ioInput) {
	SendUntil(ioSender, ioInput, [&] { return ioInput.RecordMessage() != CControlInput::kNoRecordMessage; });
	return ioInput.RecordMessage();
}

void TestNothingArrivesWithoutACable() {
	CControlInput input;
	input.Receive(false, 0.0f);
	CHECK(input.RecordMessage() == CControlInput::kNoRecordMessage);
	CHECK(input.LoopToClear() == -1);
	CHECK(input.DuplicateSource() == -1);
	CHECK(!input.UndoRequested());
	CHECK(input.RecordBars() == 4);
}

void TestRecordMessagesArrive() {
	CSender sender;
	CControlInput input;
	Connect(sender, input);
	sender.Controller(CControlInput::kRecordNumber, 64);
	CHECK(NextRecordMessage(sender, input) == CControlInput::kRecordArmed);
	sender.Controller(CControlInput::kRecordNumber, 127);
	CHECK(NextRecordMessage(sender, input) == CControlInput::kRecord);
	sender.Controller(CControlInput::kRecordNumber, 0);
	CHECK(NextRecordMessage(sender, input) == CControlInput::kRecordStop);
	CHECK(NextRecordMessage(sender, input) == CControlInput::kNoRecordMessage);
	// Unplugging stops recording, once.
	sender.Controller(CControlInput::kRecordNumber, 127);
	CHECK(NextRecordMessage(sender, input) == CControlInput::kRecord);
	input.Receive(false, 0.0f);
	CHECK(input.RecordMessage() == CControlInput::kRecordStop);
	input.Receive(false, 0.0f);
	CHECK(input.RecordMessage() == CControlInput::kNoRecordMessage);
}

void TestLengthMessages() {
	CSender sender;
	CControlInput input;
	Connect(sender, input);
	sender.Controller(CControlInput::kLengthNumber, 2);
	SendUntil(sender, input, [&] { return input.RecordBars() == 2; });
	CHECK(input.RecordBars() == 2);
	sender.Controller(CControlInput::kLengthNumber, 16);
	SendUntil(sender, input, [&] { return input.RecordBars() == 16; });
	CHECK(input.RecordBars() == 16);
	// A length that is not one of the five changes nothing.
	sender.Controller(CControlInput::kLengthNumber, 3);
	SendUntil(sender, input, [] { return false; });
	CHECK(input.RecordBars() == 16);
	// Unplugging makes it four bars again.
	input.Receive(false, 0.0f);
	CHECK(input.RecordBars() == 4);
}

void TestClearDuplicateAndUndoArriveOnce() {
	CSender sender;
	CControlInput input;
	Connect(sender, input);
	sender.Controller(CControlInput::kClearNumber, 3);
	CHECK(SendUntil(sender, input, [&] { return input.LoopToClear() >= 0; }));
	CHECK(input.LoopToClear() == 2);
	sender.Controller(CControlInput::kClearNumber, 0);
	CHECK(!SendUntil(sender, input, [&] { return input.LoopToClear() >= 0; }));

	// Loop 2 onto loop 5: 8 x 2 - 8 + 5 = 13.
	sender.Controller(CControlInput::kDuplicateNumber, 13);
	CHECK(SendUntil(sender, input, [&] { return input.DuplicateSource() >= 0; }));
	CHECK(input.DuplicateSource() == 1);
	CHECK(input.DuplicateDestination() == 4);
	sender.Controller(CControlInput::kDuplicateNumber, 0);
	CHECK(!SendUntil(sender, input, [&] { return input.DuplicateSource() >= 0; }));

	sender.Controller(CControlInput::kUndoNumber, 1);
	CHECK(SendUntil(sender, input, [&] { return input.UndoRequested(); }));
	sender.Controller(CControlInput::kUndoNumber, 0);
	CHECK(!SendUntil(sender, input, [&] { return input.UndoRequested(); }));
}

// Rec'n'Run's quantise and bake messages and the notes' controllers mean
// nothing to Lupo (docs/adr/0007).
void TestOtherMessagesAreIgnored() {
	CSender sender;
	CControlInput input;
	Connect(sender, input);
	sender.Controller(105, 3);
	sender.Controller(109, 3);
	sender.Controller(64, 127);
	CHECK(!SendUntil(sender, input, [&] {
		return input.RecordMessage() != CControlInput::kNoRecordMessage || input.LoopToClear() >= 0 ||
			input.DuplicateSource() >= 0 || input.UndoRequested();
	}));
}

} // namespace

int main() {
	TestNothingArrivesWithoutACable();
	TestRecordMessagesArrive();
	TestLengthMessages();
	TestClearDuplicateAndUndoArriveOnce();
	TestOtherMessagesAreIgnored();
	return ReportChecks("ControlInputTest");
}
