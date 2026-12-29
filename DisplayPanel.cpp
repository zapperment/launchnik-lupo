#include "DisplayPanel.h"

#include "Lanes.h"
#include "Lupo.h"
#include "Playhead.h"

namespace {

// The places of the values in the displays' lists in hdgui_2D.lua.
const TJBox_UInt32 kParam_Info = 0;
const TJBox_UInt32 kParam_Kept = 1;
const TJBox_UInt32 kParam_Step = 2;
const TJBox_UInt32 kParam_Lanes = 3;
const TJBox_UInt32 kParamCount = 4;
const TJBox_UInt32 kPlayheadParam_Position = 0;
const TJBox_UInt32 kPlayheadParam_Duration = 1;
const TJBox_UInt32 kPlayheadParam_Object = 2;
const TJBox_UInt32 kPlayheadParam_Lanes = 3;
const TJBox_UInt32 kPlayheadParamCount = 4;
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
// The line of text at the top, and the waveform below it.
const TJBox_Float32 kTextHeight = 80.0f;
const TJBox_Float32 kWaveTop = kContentTop + kTextHeight + 30.0f;
const TJBox_Float32 kPlayheadWidth = 8.0f;
// The lanes, one below the other: each its number on the left, its waveform,
// and its buttons on the right. device_2D.lua lays the click areas on them.
const TJBox_Float32 kLaneHeight = 405.0f;
const TJBox_Float32 kLanePitch = 434.0f;
const TJBox_Float32 kNumberWidth = 100.0f;
const TJBox_Float32 kWaveLeft = kContentLeft + kNumberWidth + 30.0f;
const TJBox_Float32 kButtonLeft = 2480.0f;
const TJBox_Float32 kWaveRight = kButtonLeft - 30.0f;
const TJBox_Float32 kButtonHeight = 115.0f;
const TJBox_Float32 kButtonPitch = 145.0f;

// The green of the display, dimmer for bar lines, and red for the step,
// the recording that undo would take back.
const TJBox_Color kGreen = JBOX_COLOR_O(0x62, 0xfe, 0x66);
const TJBox_Color kDim = JBOX_COLOR(0x62, 0xfe, 0x66, 0x40);
const TJBox_Color kFaint = JBOX_COLOR(0x62, 0xfe, 0x66, 0x20);
const TJBox_Color kRed = JBOX_COLOR(0xff, 0x5a, 0x3c, 0xd8);
const TJBox_Color kPlayhead = JBOX_COLOR_O(0xe8, 0xff, 0xe8);
const TJBox_Color kRecording = JBOX_COLOR_O(0xff, 0x5a, 0x3c);
const TJBox_Color kDark = JBOX_COLOR_O(0x08, 0x14, 0x08);
// The buttons while on; mute and solo as Launchnik's.
const TJBox_Color kReverseOn = JBOX_COLOR_O(0xff, 0x7a, 0xd8);
const TJBox_Color kMuteOn = JBOX_COLOR_O(0xff, 0xd2, 0x3c);
const TJBox_Color kSoloOn = JBOX_COLOR_O(0x5a, 0xa8, 0xff);
// Laid over a lane that is not heard.
const TJBox_Color kShade = JBOX_COLOR(0x00, 0x00, 0x00, 0xa0);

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

void Text(const char* iText, TJBox_Float32 iLeft, TJBox_Float32 iTop, TJBox_Float32 iRight, TJBox_HAlign iAlign, TJBox_Color iColor) {
	TJBox_Text text;
	text.fRect = Rect(iLeft, iTop, iRight, iTop + kTextHeight);
	text.fHAlign = iAlign;
	text.fText = iText;
	text.fFont = kJBox_Font_LCD;
	JBox_DrawText(&text, iColor, nullptr);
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

TJBox_Float32 LaneTop(int iLane) {
	return kWaveTop + iLane * kLanePitch;
}

// The overview's columns as bars mirrored around the middle of the lane.
void DrawOverview(const char iPeaks[], int iCount, int iLane, TJBox_Color iColor) {
	const TJBox_Float32 half = kLaneHeight / 2.0f;
	const TJBox_Float32 middle = LaneTop(iLane) + half;
	const TJBox_Float32 width = (kWaveRight - kWaveLeft) / CLupo::kColumns;
	for (int column = 0; column < iCount && column < CLupo::kColumns; ++column) {
		int peak = iPeaks[column] - '0';
		if (peak <= 0) {
			continue;
		}
		if (peak > CLupo::kPeakTop) {
			peak = CLupo::kPeakTop;
		}
		const TJBox_Float32 height = half * static_cast<TJBox_Float32>(peak) / CLupo::kPeakTop;
		const TJBox_Float32 left = kWaveLeft + column * width;
		Fill(left, middle - height, left + width, middle + height, iColor);
	}
}

// What the display shows of a lane, from display_lanes (motherboard_def.lua).
struct SLaneState {
	bool fReverseOn = false;
	bool fMuted = false;
	bool fSoloed = false;
	bool fHeard = false;
	bool fEmpty = true;
	bool fRecording = false;
	bool fHoldsStep = false;
	bool fNext = false;
	bool fBackwards = false;
};

// Returns whether there are lanes to show: a loop is selected.
bool LoadLanes(const TJBox_Value& iValue, SLaneState oLanes[Lanes::kCount]) {
	char text[2 * Lanes::kCount + 1];
	if (Load(iValue, text, 2 * Lanes::kCount) < 2 * Lanes::kCount) {
		return false;
	}
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		const int buttons = text[2 * lane] - '0';
		const int state = text[2 * lane + 1] - '0';
		SLaneState& each = oLanes[lane];
		each.fReverseOn = (buttons & 1) != 0;
		each.fMuted = (buttons & 2) != 0;
		each.fSoloed = (buttons & 4) != 0;
		each.fHeard = (buttons & 8) != 0;
		each.fEmpty = (state & 1) != 0;
		each.fRecording = (state & 2) != 0;
		each.fHoldsStep = (state & 4) != 0;
		each.fNext = (state & 8) != 0;
		each.fBackwards = (state & 16) != 0;
	}
	return true;
}

void DrawButton(const char* iText, int iLane, int iPlace, bool iOn, TJBox_Color iColor) {
	const TJBox_Float32 top = LaneTop(iLane) + iPlace * kButtonPitch;
	Fill(kButtonLeft, top, kContentRight, top + kButtonHeight, iOn ? iColor : kFaint);
	Text(iText, kButtonLeft, top + (kButtonHeight - kTextHeight) / 2.0f, kContentRight, kJBox_HAlign_Center, iOn ? kDark : kGreen);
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
		case 'T': Append("RECORDING", line, at); break;
		case 'O': Append("OVERDUBBING", line, at); break;
		default: break;
		}
	}
	else {
		Append("NO LOOP SELECTED", line, at);
	}
	line[at] = 0;
	Text(line, kContentLeft, kContentTop, kContentRight, kJBox_HAlign_Left, kGreen);
	if (undo == 'U') {
		Text("UNDO", kContentLeft, kContentTop, kContentRight, kJBox_HAlign_Right, kGreen);
	}

	SLaneState lanes[Lanes::kCount];
	if (!LoadLanes(iArgs.fParams[kParam_Lanes], lanes)) {
		return;
	}
	char kept[Lanes::kCount * CLupo::kColumns + 1];
	const int keptCount = Load(iArgs.fParams[kParam_Kept], kept, Lanes::kCount * CLupo::kColumns);
	char step[CLupo::kColumns + 1];
	const int stepCount = Load(iArgs.fParams[kParam_Step], step, CLupo::kColumns);
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		const SLaneState& state = lanes[lane];
		const TJBox_Float32 top = LaneTop(lane);
		const TJBox_Float32 bottom = top + kLaneHeight;
		const TJBox_Float32 middle = (top + bottom) / 2.0f;

		// The number: lit in the lane the next recording goes into, red in
		// the one being recorded into.
		const char number[2] = { static_cast<char>('1' + lane), 0 };
		const bool lit = state.fRecording || state.fNext;
		Fill(kContentLeft, top, kContentLeft + kNumberWidth, bottom, state.fRecording ? kRecording : (lit ? kGreen : kFaint));
		Text(number, kContentLeft, middle - kTextHeight / 2.0f, kContentLeft + kNumberWidth, kJBox_HAlign_Center, lit ? kDark : kGreen);

		// The middle line, and a line at every bar, stronger every fourth.
		Fill(kWaveLeft, middle - 2.0f, kWaveRight, middle + 2.0f, kFaint);
		for (int bar = 1; bar < bars; ++bar) {
			const TJBox_Float32 x = kWaveLeft + (kWaveRight - kWaveLeft) * bar / bars;
			const TJBox_Float32 width = bar % 4 == 0 ? 6.0f : 3.0f;
			Fill(x - width / 2.0f, top, x + width / 2.0f, bottom, bar % 4 == 0 ? kDim : kFaint);
		}
		if (state.fEmpty) {
			Text("EMPTY", kWaveLeft, middle - kTextHeight / 2.0f, kWaveRight, kJBox_HAlign_Center, kDim);
		}
		else {
			if (keptCount >= (lane + 1) * CLupo::kColumns) {
				DrawOverview(kept + lane * CLupo::kColumns, CLupo::kColumns, lane, kGreen);
			}
			if (state.fHoldsStep) {
				DrawOverview(step, stepCount, lane, kRed);
			}
			if (!state.fHeard) {
				Fill(kWaveLeft, top, kWaveRight, bottom, kShade);
			}
		}

		DrawButton("REV", lane, 0, state.fReverseOn, kReverseOn);
		DrawButton("MUTE", lane, 1, state.fMuted, kMuteOn);
		DrawButton("SOLO", lane, 2, state.fSoloed, kSoloOn);
	}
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
	// One in each lane that holds audio, from right to left if it plays
	// backwards.
	SLaneState lanes[Lanes::kCount];
	if (!LoadLanes(iArgs.fParams[kPlayheadParam_Lanes], lanes)) {
		return;
	}
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		if (lanes[lane].fEmpty) {
			continue;
		}
		const double across = lanes[lane].fBackwards ? 1.0 - at : at;
		TJBox_Float32 left = kWaveLeft + (kWaveRight - kWaveLeft) * static_cast<TJBox_Float32>(across) - kPlayheadWidth / 2.0f;
		if (left < kWaveLeft) {
			left = kWaveLeft;
		}
		if (left > kWaveRight - kPlayheadWidth) {
			left = kWaveRight - kPlayheadWidth;
		}
		Fill(left, LaneTop(lane), left + kPlayheadWidth, LaneTop(lane) + kLaneHeight, kPlayhead);
	}
}
