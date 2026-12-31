#pragma once

#include "PolyCV.h"

// Vocabulary follows GLOSSARY.md: control input, record message, length
// message, duplicate message, clear message, undo message.
//
// Reads the control input once a batch: Launchnik's control output, which
// extends Poly CV with pairs of a controller number and a value (Launchnik's
// ADR 0014). Lupo follows the record, length, duplicate, clear and undo
// messages and ignores everything else on it (docs/adr/0007). Knows nothing
// of the host but its types, so that it can be tested on the command line.
class CControlInput {
public:
	// Controller numbers of Launchnik's messages (ADR 0014 and 0020).
	static const int kRecordNumber = 102;
	static const int kDuplicateNumber = 103;
	static const int kClearNumber = 104;
	static const int kLengthNumber = 106;
	static const int kUndoNumber = 108;
	static const int kNumberChannel = 0;
	static const int kValueChannel = 1;
	// A take started without a length message is four bars long.
	static const int kDefaultBars = 4;

	enum ERecordMessage {
		kNoRecordMessage = -1,
		kRecordStop = 0,
		kRecordArmed = 1,
		kRecord = 2
	};

	// One batch of the control input: whether it is connected, and its value.
	void Receive(bool iConnected, float iValue);

	// What arrived in the last batch.
	ERecordMessage RecordMessage() const { return fRecordMessage; }
	// The loops of a duplicate message, 0 to 7, or -1 for none.
	int DuplicateSource() const { return fDuplicateSource; }
	int DuplicateDestination() const { return fDuplicateDestination; }
	// The loop of a clear message, 0 to 7, or -1 for none.
	int LoopToClear() const { return fLoopToClear; }
	bool UndoRequested() const { return fUndoRequested; }
	// The length the last length message brought, in bars: 1, 2, 4, 8 or 16.
	int RecordBars() const { return fRecordBars; }

private:
	void Apply(int iNumber, int iValue);

	PolyCV_receiver_t fPoly;
	bool fValid = false;
	int fNumber = 0;
	int fValue = 0;
	ERecordMessage fRecordMessage = kNoRecordMessage;
	int fDuplicateValue = 0;
	int fDuplicateSource = -1;
	int fDuplicateDestination = -1;
	int fClearValue = 0;
	int fLoopToClear = -1;
	int fUndoValue = 0;
	bool fUndoRequested = false;
	int fRecordBars = kDefaultBars;
};
