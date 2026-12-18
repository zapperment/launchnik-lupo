#include "ControlInput.h"

void CControlInput::Receive(bool iConnected, float iValue) {
	fRecordMessage = kNoRecordMessage;
	fDuplicateSource = -1;
	fDuplicateDestination = -1;
	fLoopToClear = -1;
	fUndoRequested = false;

	// Unplugging, or a value that is not Poly CV, needs the handshake again,
	// and stops recording.
	if (!iConnected || iValue >= 0.0f) {
		fPoly.reset_note_handshake();
		if (fValid) {
			fRecordMessage = kRecordStop;
		}
		fValid = false;
		fDuplicateValue = 0;
		fClearValue = 0;
		fUndoValue = 0;
		fRecordBars = kDefaultBars;
		return;
	}
	if (!fValid) {
		fValid = fPoly.note_handshake(iValue) == POLYCV_VERSION;
		return;
	}
	// An event comes only for whichever of number and value changed, so any
	// event sets the controller numbered to the value.
	fPoly.receive_note_value(iValue);
	bool changed = false;
	PolyCV_event_t event;
	while (fPoly.pop_event(&event)) {
		if (event.channel == kNumberChannel) {
			fNumber = event.note;
			changed = true;
		}
		else if (event.channel == kValueChannel) {
			fValue = event.note;
			changed = true;
		}
	}
	if (changed) {
		Apply(fNumber, fValue);
	}
}

void CControlInput::Apply(int iNumber, int iValue) {
	if (iNumber == kRecordNumber) {
		fRecordMessage = iValue < 32 ? kRecordStop : (iValue < 96 ? kRecordArmed : kRecord);
	}
	else if (iNumber == kDuplicateNumber) {
		// 8 times the source loop less 8, plus the destination loop, then 0.
		if (iValue != fDuplicateValue && iValue >= 1 && iValue <= 64) {
			fDuplicateSource = (iValue - 1) / 8;
			fDuplicateDestination = (iValue - 1) % 8;
		}
		fDuplicateValue = iValue;
	}
	else if (iNumber == kClearNumber) {
		if (iValue != fClearValue && iValue >= 1 && iValue <= 8) {
			fLoopToClear = iValue - 1;
		}
		fClearValue = iValue;
	}
	else if (iNumber == kUndoNumber) {
		if (iValue != fUndoValue && iValue == 1) {
			fUndoRequested = true;
		}
		fUndoValue = iValue;
	}
	else if (iNumber == kLengthNumber) {
		if (iValue == 1 || iValue == 2 || iValue == 4 || iValue == 8 || iValue == 16) {
			fRecordBars = iValue;
		}
	}
}
