#include "DisplayPanel.h"

#include "Lupo.h"
#include "Playhead.h"

namespace {

// The places of the values in the displays' lists in hdgui_2D.lua.
const TJBox_UInt32 kParam_Info = 0;
const TJBox_UInt32 kParam_Kept = 1;
const TJBox_UInt32 kParam_Step = 2;
const TJBox_UInt32 kParamCount = 3;
const TJBox_UInt32 kPlayheadParam_Position = 0;
const TJBox_UInt32 kPlayheadParam_Duration = 1;
const TJBox_UInt32 kPlayheadParam_Object = 2;
const TJBox_UInt32 kPlayheadParamCount = 3;
const int kLastPosition = 4096;

// The layout, in pixels of the panel from the top left corner of the
// display's image (Rec'n'Run's); the display counts in units of five
// pixels, which Rect() converts to. What is drawn of the image starts 11
// pixels in and 6 down, and is 2789 x 1483 pixels; the content keeps 50
// pixels from its edges.
const TJBox_Float32 kPixelsPerUnit = 5.0f;
const TJBox_Float32 kPadding = 50.0f;
const TJBox_Float32 kContentLeft = 11.0f + kPadding;
const TJBox_Float32 kContentTop = 6.0f + kPadding;
const TJBox_Float32 kContentRight = 11.0f + 2789.0f - kPadding;
const TJBox_Float32 kContentBottom = 6.0f + 1483.0f - kPadding;
// The line of text at the top, and the waveform below it.
const TJBox_Float32 kTextHeight = 80.0f;
const TJBox_Float32 kWaveTop = kContentTop + kTextHeight + 30.0f;
const TJBox_Float32 kPlayheadWidth = 8.0f;

// The green of the display, dimmer for bar lines, and red for the step,
// the recording that undo would take back.
const TJBox_Color kGreen = JBOX_COLOR_O(0x62, 0xfe, 0x66);
const TJBox_Color kDim = JBOX_COLOR(0x62, 0xfe, 0x66, 0x40);
const TJBox_Color kFaint = JBOX_COLOR(0x62, 0xfe, 0x66, 0x20);
const TJBox_Color kRed = JBOX_COLOR(0xff, 0x5a, 0x3c, 0xd8);
const TJBox_Color kPlayhead = JBOX_COLOR_O(0xe8, 0xff, 0xe8);

TJBox_Rect Rect(TJBox_Float32 iLeft, TJBox_Float32 iTop, TJBox_Float32 iRight, TJBox_Float32 iBottom) {
	TJBox_Rect rect;
	rect.fLeft = iLeft / kPixelsPerUnit;
	rect.fTop = iTop / kPixelsPerUnit;
	rect.fRight = iRight / kPixelsPerUnit;
	rect.fBottom = iBottom / kPixelsPerUnit;
	return rect;
}

void Fill(TJBox_Float32 iLeft, TJBox_Float32 iTop, TJBox_Float32 iRight, TJBox_Float32 iBottom, TJBox_Color iColor) {
	const TJBox_Rect rect = Rect(iLeft, iTop, iRight, iBottom);
	TJBox_PathStyle fill;
	fill.fThickness = 0.0f;
	fill.fCap = kJBox_Cap_Butt;
	fill.fJoin = kJBox_Join_Miter;
	JBox_DrawRect(&rect, iColor, &fill, nullptr);
}

void Text(const char* iText, TJBox_Float32 iLeft, TJBox_Float32 iRight, TJBox_HAlign iAlign) {
	TJBox_Text text;
	text.fRect = Rect(iLeft, kContentTop, iRight, kContentTop + kTextHeight);
	text.fHAlign = iAlign;
	text.fText = iText;
	text.fFont = kJBox_Font_LCD;
	JBox_DrawText(&text, kGreen, nullptr);
}

// Up to iSize characters of a string value into oText, zero-terminated;
// returns how many.
int Load(const TJBox_Value& iValue, char oText[], int iSize) {
	TJBox_UInt32 size = JBox_GetStringLength(iValue);
	if (size > static_cast<TJBox_UInt32>(iSize)) {
		size = static_cast<TJBox_UInt32>(iSize);
	}
	JBox_GetSubstring(iValue, 0, size, oText);
	oText[size] = 0;
	return static_cast<int>(size);
}

void Append(const char* iText, char oText[], int& ioAt) {
	for (int i = 0; iText[i] != 0; ++i) {
		oText[ioAt++] = iText[i];
	}
}

// The overview's columns as bars mirrored around the middle of the
// waveform's area.
void DrawOverview(const char iPeaks[], int iCount, TJBox_Color iColor) {
	const TJBox_Float32 middle = (kWaveTop + kContentBottom) / 2.0f;
	const TJBox_Float32 half = (kContentBottom - kWaveTop) / 2.0f;
	const TJBox_Float32 width = (kContentRight - kContentLeft) / CLupo::kColumns;
	for (int column = 0; column < iCount && column < CLupo::kColumns; ++column) {
		int peak = iPeaks[column] - '0';
		if (peak <= 0) {
			continue;
		}
		if (peak > CLupo::kPeakTop) {
			peak = CLupo::kPeakTop;
		}
		const TJBox_Float32 height = half * static_cast<TJBox_Float32>(peak) / CLupo::kPeakTop;
		const TJBox_Float32 left = kContentLeft + column * width;
		Fill(left, middle - height, left + width, middle + height, iColor);
	}
}

}

void DrawDisplay(const TJBox_DisplayArgs& iArgs) {
	if (iArgs.fDisplayInfo.fParamCount < kParamCount) {
		return;
	}
	// "loop;bars;state;undo" (motherboard_def.lua).
	char info[33];
	const int infoLength = Load(iArgs.fParams[kParam_Info], info, 32);
	int fields[2] = { 0, 0 };
	char state = 'N';
	char undo = '-';
	int field = 0;
	for (int i = 0; i < infoLength; ++i) {
		if (info[i] == ';') {
			++field;
		}
		else if (field < 2 && info[i] >= '0' && info[i] <= '9') {
			fields[field] = fields[field] * 10 + (info[i] - '0');
		}
		else if (field == 2) {
			state = info[i];
		}
		else if (field == 3) {
			undo = info[i];
		}
	}
	const int loop = fields[0];
	const int bars = fields[1];

	char line[64];
	int at = 0;
	if (loop >= 1 && loop <= 8) {
		Append("LOOP ", line, at);
		line[at++] = static_cast<char>('0' + loop);
		if (bars > 0) {
			Append("   ", line, at);
			if (bars >= 10) {
				line[at++] = static_cast<char>('0' + bars / 10);
			}
			line[at++] = static_cast<char>('0' + bars % 10);
			Append(bars == 1 ? " BAR" : " BARS", line, at);
		}
		Append("   ", line, at);
		switch (state) {
		case 'E': Append("EMPTY", line, at); break;
		case 'P': Append("PLAYING", line, at); break;
		case 'S': Append("STOPPED", line, at); break;
		case 'A': Append("ARMED", line, at); break;
		case 'T': Append("RECORDING TAKE", line, at); break;
		case 'O': Append("RECORDING OVERDUB", line, at); break;
		default: break;
		}
	}
	else {
		Append("NO LOOP SELECTED", line, at);
	}
	line[at] = 0;
	Text(line, kContentLeft, kContentRight, kJBox_HAlign_Left);
	if (undo == 'U') {
		Text("UNDO", kContentLeft, kContentRight, kJBox_HAlign_Right);
	}

	// The middle line, and a line at every bar, stronger every fourth.
	const TJBox_Float32 middle = (kWaveTop + kContentBottom) / 2.0f;
	Fill(kContentLeft, middle - 2.0f, kContentRight, middle + 2.0f, kFaint);
	for (int bar = 1; bar < bars; ++bar) {
		const TJBox_Float32 x = kContentLeft + (kContentRight - kContentLeft) * bar / bars;
		const TJBox_Float32 width = bar % 4 == 0 ? 6.0f : 3.0f;
		Fill(x - width / 2.0f, kWaveTop, x + width / 2.0f, kContentBottom, bar % 4 == 0 ? kDim : kFaint);
	}

	char peaks[CLupo::kColumns + 1];
	int count = Load(iArgs.fParams[kParam_Kept], peaks, CLupo::kColumns);
	DrawOverview(peaks, count, kGreen);
	count = Load(iArgs.fParams[kParam_Step], peaks, CLupo::kColumns);
	DrawOverview(peaks, count, kRed);
}

bool IsPlayheadMoving(const TJBox_DisplayArgs& iArgs) {
	return iArgs.fDisplayInfo.fParamCount >= kPlayheadParamCount && JBox_GetNumber(iArgs.fParams[kPlayheadParam_Position]) >= 0.5;
}

void DrawPlayhead(const TJBox_DisplayArgs& iArgs) {
	if (iArgs.fDisplayInfo.fParamCount < kPlayheadParamCount) {
		return;
	}
	const int position = static_cast<int>(JBox_GetNumber(iArgs.fParams[kPlayheadParam_Position]) + 0.5);
	const double reported = position >= 1 && position <= kLastPosition
		? static_cast<double>(position - 1) / static_cast<double>(kLastPosition - 1) : -1.0;
	char digits[25];
	const int size = Load(iArgs.fParams[kPlayheadParam_Duration], digits, 24);
	long long duration = 0;
	for (int i = 0; i < size; ++i) {
		if (digits[i] < '0' || digits[i] > '9') {
			duration = 0;
			break;
		}
		duration = duration * 10 + (digits[i] - '0');
	}
	const double speed = duration > 0 ? 1e6 / static_cast<double>(duration) : 0.0;
	CPlayhead* playhead = static_cast<CPlayhead*>(JBox_GetNativeObjectRW(iArgs.fParams[kPlayheadParam_Object]));
	if (playhead == nullptr) {
		return;
	}
	const double at = playhead->Update(reported, speed, iArgs.fTimeStamp.fSystemClockUS);
	if (at < 0.0) {
		return;
	}
	const TJBox_Float32 x = kContentLeft + (kContentRight - kContentLeft) * static_cast<TJBox_Float32>(at);
	TJBox_Float32 left = x - kPlayheadWidth / 2.0f;
	if (left < kContentLeft) {
		left = kContentLeft;
	}
	if (left > kContentRight - kPlayheadWidth) {
		left = kContentRight - kPlayheadWidth;
	}
	Fill(left, kWaveTop, left + kPlayheadWidth, kContentBottom, kPlayhead);
}
