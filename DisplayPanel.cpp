#include "DisplayPanel.h"

#include <cmath>

#include "Lanes.h"
#include "LoopClock.h"
#include "Lupo.h"
#include "Playhead.h"

namespace {

// The places of the values in the displays' lists in hdgui_2D.lua.
const TJBox_UInt32 kParam_Info = 0;
const TJBox_UInt32 kParam_Kept = 1;
const TJBox_UInt32 kParam_Step = 2;
const TJBox_UInt32 kParam_Lanes = 3;
const TJBox_UInt32 kParam_Moonwalk = 4;
const TJBox_UInt32 kParamCount = 5;
const TJBox_UInt32 kPlayheadParam_Position = 0;
const TJBox_UInt32 kPlayheadParam_Duration = 1;
const TJBox_UInt32 kPlayheadParam_Object = 2;
const TJBox_UInt32 kPlayheadParam_Lanes = 3;
const TJBox_UInt32 kPlayheadParam_Info = 4;
// Of lane 1; those of the others follow.
const TJBox_UInt32 kPlayheadParam_Markers = 5;
// Of lanes 2 and 3.
const TJBox_UInt32 kPlayheadParam_MorePositions = 8;
// Of the loop itself.
const TJBox_UInt32 kPlayheadParam_LoopPosition = 10;
const TJBox_UInt32 kPlayheadParam_Moonwalk = 11;
// Of lane 1; those of the others follow.
const TJBox_UInt32 kPlayheadParam_Stretch = 12;
const TJBox_UInt32 kPlayheadParamCount = 15;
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
const TJBox_Float32 kButtonLeft = 2250.0f;
const TJBox_Float32 kWaveRight = kButtonLeft - 30.0f;
const TJBox_Float32 kButtonHeight = 115.0f;
const TJBox_Float32 kButtonPitch = 145.0f;
// Reverse and moonwalk share a row, side by side, this far apart.
const TJBox_Float32 kButtonGap = 10.0f;
const TJBox_Float32 kReverseWidth = 150.0f;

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
// The moonwalk has a row along the bottom of a lane that holds audio, with the
// stretches that play backwards. It shows time, not audio, so a playhead of its own goes
// along it, always forwards.
const TJBox_Color kReversedStretch = JBOX_COLOR(0xff, 0x7a, 0xd8, 0xc0);
// One that was switched off.
const TJBox_Color kStretchOff = JBOX_COLOR(0xff, 0x7a, 0xd8, 0x38);
const TJBox_Color kMoonwalkRow = JBOX_COLOR_O(0x24, 0x14, 0x22);
const TJBox_Float32 kRowHeight = 60.0f;
// How near to a stretch narrower than twice this a click may be.
const TJBox_Float32 kStretchDistance = 15.0f;
// Between stretches that meet.
const TJBox_Float32 kStretchGap = 4.0f;
const TJBox_Float32 kRowPlayheadWidth = 14.0f;
const TJBox_Color kMuteOn = JBOX_COLOR_O(0xff, 0xd2, 0x3c);
const TJBox_Color kSoloOn = JBOX_COLOR_O(0x5a, 0xa8, 0xff);
// The start and end markers, and how near a click must be to grab one.
const TJBox_Color kMarker = JBOX_COLOR_O(0xff, 0xd2, 0x3c);
// A marker being dragged, and the part it will make.
const TJBox_Color kDragged = JBOX_COLOR_O(0xff, 0xff, 0xff);
const TJBox_Color kDraggedPart = JBOX_COLOR(0xff, 0xd2, 0x3c, 0x30);
const TJBox_Float32 kMarkerWidth = 8.0f;
const TJBox_Float32 kMarkerTab = 36.0f;
const TJBox_Float32 kGrabDistance = 65.0f;
// Laid over a lane that is not heard, and over what is outside the markers.
const TJBox_Color kUnheard = JBOX_COLOR(0x04, 0x10, 0x06, 0xb0);
const TJBox_Color kOutside = JBOX_COLOR(0x04, 0x10, 0x06, 0x90);
// Behind the waveforms, the lines of the grid, and buttons that are off.
const TJBox_Color kLaneBack = JBOX_COLOR(0x62, 0xfe, 0x66, 0x0e);
const TJBox_Color kGridLine = JBOX_COLOR(0x62, 0xfe, 0x66, 0x16);
const TJBox_Color kButtonOff = JBOX_COLOR(0x62, 0xfe, 0x66, 0x18);
const TJBox_Color kQuietText = JBOX_COLOR(0x62, 0xfe, 0x66, 0xa0);
// More grid lines than this are not drawn: they would be a haze.
const int kMostGridLines = 64;
// The names of GRID's settings.
const char* const kGridNames[Lanes::kGrids] = { "GRID 1 BAR", "GRID 1/2", "GRID 1/4", "GRID 1/8", "GRID 1/16", "GRID 1/32" };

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
	const TJBox_Float32 middle = LaneTop(iLane) + kLaneHeight / 2.0f;
	// Clear of the markers' tabs and the moonwalk's row.
	const TJBox_Float32 half = kLaneHeight / 2.0f - kRowHeight;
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
	bool fMoonwalk = false;
	bool fListening = false;
	bool fMuted = false;
	bool fSoloed = false;
	bool fHeard = false;
	bool fEmpty = true;
	bool fRecording = false;
	bool fHoldsStep = false;
	bool fNext = false;
	Lanes::SMarkers fMarkers;
	LoopClock::SPart fPart;
};

struct SLanes {
	SLaneState fLanes[Lanes::kCount];
	// How long the loop is and what the markers snap to, in 32nd notes, and
	// GRID.
	int fUnits = 1;
	int fGridUnits = 1;
	int fGrid = 0;
};

int LoadPair(const char iText[]) {
	return (iText[0] - '0') * 64 + iText[1] - '0';
}

// Returns whether there are lanes to show: a loop is selected.
bool LoadLanes(const TJBox_Value& iValue, SLanes& oLanes) {
	const int size = CLupo::kLanesCharacters;
	char text[size + 1];
	if (Load(iValue, text, size) < size) {
		return false;
	}
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		const char* from = text + CLupo::kLaneCharacters * lane;
		const int buttons = from[0] - '0';
		const int state = from[1] - '0';
		SLaneState& each = oLanes.fLanes[lane];
		each.fReverseOn = (buttons & 1) != 0;
		each.fMuted = (buttons & 2) != 0;
		each.fSoloed = (buttons & 4) != 0;
		each.fHeard = (buttons & 8) != 0;
		each.fMoonwalk = (buttons & 16) != 0;
		each.fListening = (buttons & 32) != 0;
		each.fEmpty = (state & 1) != 0;
		each.fRecording = (state & 2) != 0;
		each.fHoldsStep = (state & 4) != 0;
		each.fNext = (state & 8) != 0;
		each.fPart.fReversed = (state & 16) != 0;
		each.fMarkers.fStart = LoadPair(from + 2);
		each.fMarkers.fEnd = LoadPair(from + 4);
		each.fPart.fStart = LoadPair(from + 6);
		each.fPart.fEnd = LoadPair(from + 8);
	}
	const char* tail = text + CLupo::kLaneCharacters * Lanes::kCount;
	oLanes.fUnits = LoadPair(tail) > 0 ? LoadPair(tail) : 1;
	oLanes.fGridUnits = LoadPair(tail + 2) > 0 ? LoadPair(tail + 2) : 1;
	const int grid = tail[4] - '0';
	oLanes.fGrid = grid >= 0 && grid < Lanes::kGrids ? grid : 0;
	return true;
}

// Where 32nd note iUnit of a loop of iUnits is across the display.
TJBox_Float32 UnitX(int iUnit, int iUnits) {
	return kWaveLeft + (kWaveRight - kWaveLeft) * iUnit / iUnits;
}

// The selected loop, 0 to 7, from "loop;bars;..." (motherboard_def.lua), or -1.
int LoadLoop(const TJBox_Value& iValue) {
	char text[2];
	return Load(iValue, text, 1) == 1 && text[0] >= '1' && text[0] <= '8' ? text[0] - '1' : -1;
}

// The marker that a click at iPoint, in the display's units, grabs: false if
// none.
bool FindMarker(const TJBox_Point& iPoint, const SLanes& iLanes, int& oLane, bool& oEnd) {
	const TJBox_Float32 x = iPoint.fX * kPixelsPerUnit;
	const TJBox_Float32 y = iPoint.fY * kPixelsPerUnit;
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		if (iLanes.fLanes[lane].fEmpty || y < LaneTop(lane) || y > LaneTop(lane) + kLaneHeight) {
			continue;
		}
		const TJBox_Float32 toStart = std::fabs(x - UnitX(iLanes.fLanes[lane].fMarkers.fStart, iLanes.fUnits));
		const TJBox_Float32 toEnd = std::fabs(x - UnitX(iLanes.fLanes[lane].fMarkers.fEnd, iLanes.fUnits));
		oLane = lane;
		oEnd = toEnd < toStart;
		return (oEnd ? toEnd : toStart) <= kGrabDistance;
	}
	return false;
}

// The turns of lane iLane's moonwalk in the iSize characters of display_moonwalk
// (motherboard_def.lua), two characters each, or nullptr if there are none.
const char* FindTurns(const char iText[], int iSize, int iLane, int& oCount) {
	int at = 0;
	for (int lane = 0; at < iSize; ++lane) {
		const int turns = iText[at] - '0';
		if (turns < 0 || at + 1 + 2 * turns > iSize) {
			break;
		}
		if (lane == iLane) {
			oCount = turns;
			return iText + at + 1;
		}
		at += 1 + 2 * turns;
	}
	oCount = 0;
	return nullptr;
}

// Stretch iStretch of a moonwalk's iCount turns, in 32nd notes; an odd last
// turn starts one that lasts to the loop's end. Returns whether it is on.
bool LoadStretch(const char iTurns[], int iCount, int iStretch, int iUnits, int& oFrom, int& oTo) {
	const int turn = 2 * iStretch;
	oFrom = LoadPair(iTurns + 2 * turn);
	oTo = turn + 1 < iCount ? LoadPair(iTurns + 2 * turn + 2) : iUnits;
	const bool off = iTurns[2 * turn] - '0' >= CLupo::kStretchOff;
	if (off) {
		oFrom -= CLupo::kStretchOff * 64;
	}
	return !off;
}

// Where in a lane's moonwalk a click at iPoint, in the display's units, is: in a
// stretch it is on or near, or else where there is none. False if it is not on
// a moonwalk's row.
bool FindInMoonwalk(const TJBox_Point& iPoint, const SLanes& iLanes, const TJBox_Value& iMoonwalk, int& oLane, int& oUnit) {
	const TJBox_Float32 x = iPoint.fX * kPixelsPerUnit;
	const TJBox_Float32 y = iPoint.fY * kPixelsPerUnit;
	char text[CLupo::kMoonwalkCharacters + 1];
	const int size = Load(iMoonwalk, text, CLupo::kMoonwalkCharacters);
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		const TJBox_Float32 bottom = LaneTop(lane) + kLaneHeight;
		if (iLanes.fLanes[lane].fEmpty || x < kWaveLeft || x > kWaveRight || y < bottom - kRowHeight || y > bottom) {
			continue;
		}
		int count = 0;
		const char* turns = FindTurns(text, size, lane, count);
		oLane = lane;
		oUnit = static_cast<int>((x - kWaveLeft) / (kWaveRight - kWaveLeft) * iLanes.fUnits);
		if (oUnit >= iLanes.fUnits) {
			oUnit = iLanes.fUnits - 1;
		}
		TJBox_Float32 nearest = kStretchDistance;
		for (int stretch = 0; turns != nullptr && 2 * stretch < count; ++stretch) {
			int from = 0;
			int to = 0;
			LoadStretch(turns, count, stretch, iLanes.fUnits, from, to);
			const TJBox_Float32 left = UnitX(from, iLanes.fUnits);
			const TJBox_Float32 right = UnitX(to, iLanes.fUnits);
			const TJBox_Float32 distance = x < left ? left - x : (x > right ? x - right : 0.0f);
			if (distance < nearest && (distance <= 0.0f || right - left < 2.0f * kStretchDistance)) {
				nearest = distance;
				oUnit = from;
			}
		}
		return true;
	}
	return false;
}

// The stretches of a lane that its moonwalk plays backwards, over the lines of
// the grid, whose steps a click adds.
void DrawMoonwalk(const char iTurns[], int iCount, int iLane, int iUnits, int iGridUnits) {
	const TJBox_Float32 bottom = LaneTop(iLane) + kLaneHeight;
	Fill(kWaveLeft, bottom - kRowHeight, kWaveRight, bottom, kMoonwalkRow);
	if (iUnits / iGridUnits <= kMostGridLines) {
		for (int unit = iGridUnits; unit < iUnits; unit += iGridUnits) {
			const TJBox_Float32 x = UnitX(unit, iUnits);
			Fill(x - 1.5f, bottom - kRowHeight, x + 1.5f, bottom, kStretchOff);
		}
	}
	for (int stretch = 0; 2 * stretch < iCount; ++stretch) {
		int from = 0;
		int to = 0;
		const bool on = LoadStretch(iTurns, iCount, stretch, iUnits, from, to);
		const TJBox_Float32 left = UnitX(from, iUnits);
		const TJBox_Float32 right = UnitX(to, iUnits);
		const TJBox_Float32 gap = right - left > 3.0f * kStretchGap ? kStretchGap : 0.0f;
		Fill(left, bottom - kRowHeight, right - gap, bottom, on ? kReversedStretch : kStretchOff);
	}
}

// A marker at iX, with a tab at the top pointing into the part.
void DrawMarker(TJBox_Float32 iX, TJBox_Float32 iTop, bool iEnd, TJBox_Color iColor) {
	const TJBox_Float32 left = iEnd ? iX - kMarkerWidth : iX;
	const TJBox_Float32 tab = iEnd ? iX - kMarkerTab : iX;
	Fill(left, iTop, left + kMarkerWidth, iTop + kLaneHeight, iColor);
	Fill(tab, iTop, tab + kMarkerTab, iTop + kMarkerTab, iColor);
}

// A button in row iRow of a lane's three, from iLeft to iRight.
void DrawButton(const char* iText, int iLane, int iRow, TJBox_Float32 iLeft, TJBox_Float32 iRight, bool iOn, TJBox_Color iColor) {
	const TJBox_Float32 top = LaneTop(iLane) + iRow * kButtonPitch;
	Fill(iLeft, top, iRight, top + kButtonHeight, iOn ? iColor : kButtonOff);
	Text(iText, iLeft, top + (kButtonHeight - kTextHeight) / 2.0f, iRight, kJBox_HAlign_Center, iOn ? kDark : kQuietText);
}

}

void DrawDisplay(const TJBox_DisplayArgs& iArgs) {
	if (iArgs.fDisplayInfo.fParamCount < kParamCount) {
		return;
	}
	// "loop;bars;state;undo;wait" (motherboard_def.lua).
	char info[33];
	const int infoLength = Load(iArgs.fParams[kParam_Info], info, 32);
	int fields[2] = { 0, 0 };
	char state = 'N';
	char undo = '-';
	int wait = 0;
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
		else if (field == 4 && info[i] >= '0' && info[i] <= '9') {
			wait = wait * 10 + (info[i] - '0');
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
		// Counts down the bars while REC waits.
		if (wait > 0 && (state == 'A' || state == 'T' || state == 'O')) {
			Append(state == 'A' ? "REC IN " : "REC ENDS IN ", line, at);
			if (wait >= 10) {
				line[at++] = static_cast<char>('0' + wait / 10);
			}
			line[at++] = static_cast<char>('0' + wait % 10);
			state = 0;
		}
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

	SLanes lanes;
	if (!LoadLanes(iArgs.fParams[kParam_Lanes], lanes)) {
		return;
	}
	Text(kGridNames[lanes.fGrid], kWaveLeft, kContentTop, kWaveRight, kJBox_HAlign_Right, kQuietText);
	char kept[Lanes::kCount * CLupo::kColumns + 1];
	const int keptCount = Load(iArgs.fParams[kParam_Kept], kept, Lanes::kCount * CLupo::kColumns);
	char step[CLupo::kColumns + 1];
	const int stepCount = Load(iArgs.fParams[kParam_Step], step, CLupo::kColumns);
	char moonwalks[CLupo::kMoonwalkCharacters + 1];
	const int moonwalksCount = Load(iArgs.fParams[kParam_Moonwalk], moonwalks, CLupo::kMoonwalkCharacters);
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		const SLaneState& state = lanes.fLanes[lane];
		const TJBox_Float32 top = LaneTop(lane);
		const TJBox_Float32 bottom = top + kLaneHeight;
		const TJBox_Float32 middle = (top + bottom) / 2.0f;

		// The number: lit in the lane the next recording goes into, red in
		// the one being recorded into.
		const char number[2] = { static_cast<char>('1' + lane), 0 };
		const bool lit = state.fRecording || state.fNext;
		Fill(kContentLeft, top, kContentLeft + kNumberWidth, bottom, state.fRecording ? kRecording : (lit ? kGreen : kFaint));
		Text(number, kContentLeft, middle - kTextHeight / 2.0f, kContentLeft + kNumberWidth, kJBox_HAlign_Center, lit ? kDark : kQuietText);

		// The middle line, the grid, and a line at every bar, stronger every
		// fourth.
		Fill(kWaveLeft, top, kWaveRight, bottom, kLaneBack);
		Fill(kWaveLeft, middle - 2.0f, kWaveRight, middle + 2.0f, kFaint);
		if (bars > 0 && lanes.fUnits / lanes.fGridUnits <= kMostGridLines) {
			for (int unit = lanes.fGridUnits; unit < lanes.fUnits; unit += lanes.fGridUnits) {
				const TJBox_Float32 x = UnitX(unit, lanes.fUnits);
				Fill(x - 1.5f, top, x + 1.5f, bottom, kGridLine);
			}
		}
		for (int bar = 1; bar < bars; ++bar) {
			const TJBox_Float32 x = kWaveLeft + (kWaveRight - kWaveLeft) * bar / bars;
			const TJBox_Float32 width = bar % 4 == 0 ? 8.0f : 5.0f;
			Fill(x - width / 2.0f, top, x + width / 2.0f, bottom, kDim);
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
				Fill(kWaveLeft, top, kWaveRight, bottom, kUnheard);
			}
			// Only the part between the markers plays. Markers that were moved
			// wait for it to finish, in white over the ones that still count.
			const TJBox_Float32 left = UnitX(state.fPart.fStart, lanes.fUnits);
			const TJBox_Float32 right = UnitX(state.fPart.fEnd, lanes.fUnits);
			if (left > kWaveLeft) {
				Fill(kWaveLeft, top, left, bottom, kOutside);
			}
			if (right < kWaveRight) {
				Fill(right, top, kWaveRight, bottom, kOutside);
			}
			DrawMarker(left, top, false, kMarker);
			DrawMarker(right, top, true, kMarker);
			if (state.fMarkers.fStart != state.fPart.fStart || state.fMarkers.fEnd != state.fPart.fEnd) {
				const TJBox_Float32 newLeft = UnitX(state.fMarkers.fStart, lanes.fUnits);
				const TJBox_Float32 newRight = UnitX(state.fMarkers.fEnd, lanes.fUnits);
				Fill(newLeft, top, newRight, bottom, kDraggedPart);
				DrawMarker(newLeft, top, false, kDragged);
				DrawMarker(newRight, top, true, kDragged);
			}
		}

		int turnCount = 0;
		const char* turns = FindTurns(moonwalks, moonwalksCount, lane, turnCount);
		if (turns != nullptr && !state.fEmpty) {
			DrawMoonwalk(turns, turnCount, lane, lanes.fUnits, lanes.fGridUnits);
		}

		// MOONWALK works REV, so they are joined; it is red while it listens.
		const TJBox_Float32 reverseRight = kButtonLeft + kReverseWidth;
		const TJBox_Float32 moonwalkLeft = reverseRight + kButtonGap;
		const TJBox_Color moonwalkColor = state.fListening ? kRecording : kReverseOn;
		DrawButton("REV", lane, 0, kButtonLeft, reverseRight, state.fReverseOn, kReverseOn);
		DrawButton("MOONWALK", lane, 0, moonwalkLeft, kContentRight, state.fMoonwalk, moonwalkColor);
		Fill(reverseRight, top + kButtonHeight / 2.0f - 15.0f, moonwalkLeft, top + kButtonHeight / 2.0f + 15.0f,
			state.fMoonwalk ? moonwalkColor : kButtonOff);
		const TJBox_Float32 half = (kContentRight - kButtonLeft - kButtonGap) / 2.0f;
		DrawButton("MUTE", lane, 1, kButtonLeft, kButtonLeft + half, state.fMuted, kMuteOn);
		DrawButton("SOLO", lane, 1, kContentRight - half, kContentRight, state.fSoloed, kSoloOn);
		DrawButton("CLEAR", lane, 2, kButtonLeft, kContentRight, false, kButtonOff);
		if (state.fEmpty) {
			// Nothing to clear.
			Fill(kButtonLeft, top + 2.0f * kButtonPitch, kContentRight, top + 2.0f * kButtonPitch + kButtonHeight, kUnheard);
		}
	}
}

// The place of a lane's position.
static TJBox_UInt32 PositionParam(int iLane) {
	return iLane == 0 ? kPlayheadParam_Position : kPlayheadParam_MorePositions + iLane - 1;
}

bool IsPlayheadMoving(const TJBox_DisplayArgs& iArgs) {
	if (iArgs.fDisplayInfo.fParamCount < kPlayheadParamCount) {
		return false;
	}
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		if (JBox_GetNumber(iArgs.fParams[PositionParam(lane)]) >= 0.5) {
			return true;
		}
	}
	return false;
}

void DrawPlayhead(const TJBox_DisplayArgs& iArgs) {
	if (iArgs.fDisplayInfo.fParamCount < kPlayheadParamCount) {
		return;
	}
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
	SPlayheads* playheads = static_cast<SPlayheads*>(JBox_GetNativeObjectRW(iArgs.fParams[kPlayheadParam_Object]));
	SLanes lanes;
	if (playheads == nullptr || !LoadLanes(iArgs.fParams[kPlayheadParam_Lanes], lanes)) {
		return;
	}
	// A marker being dragged: the part as it will be once it is dropped, over
	// the markers as they are.
	const SMarkerDrag& drag = playheads->fDrag;
	if (drag.fActive && drag.fLoop == LoadLoop(iArgs.fParams[kPlayheadParam_Info])) {
		const TJBox_Float32 top = LaneTop(drag.fLane);
		const TJBox_Float32 bottom = top + kLaneHeight;
		const TJBox_Float32 left = UnitX(drag.fEnd ? drag.fMarkers.fStart : drag.fTo, lanes.fUnits);
		const TJBox_Float32 right = UnitX(drag.fEnd ? drag.fTo : drag.fMarkers.fEnd, lanes.fUnits);
		Fill(left, top, right, bottom, kDraggedPart);
		DrawMarker(drag.fEnd ? right : left, top, drag.fEnd, kDragged);
	}
	// Along the moonwalks' rows, the loop's own.
	const int loopPosition = static_cast<int>(JBox_GetNumber(iArgs.fParams[kPlayheadParam_LoopPosition]) + 0.5);
	const double loopAt = playheads->fLoop.Update(loopPosition >= 1 && loopPosition <= kLastPosition
		? static_cast<double>(loopPosition - 1) / static_cast<double>(kLastPosition - 1) : -1.0, speed, iArgs.fTimeStamp.fSystemClockUS);
	for (int lane = 0; lane < Lanes::kCount && loopAt >= 0.0; ++lane) {
		if (!lanes.fLanes[lane].fEmpty) {
			const TJBox_Float32 left = kWaveLeft + (kWaveRight - kWaveLeft - kRowPlayheadWidth) * static_cast<TJBox_Float32>(loopAt);
			Fill(left, LaneTop(lane) + kLaneHeight - kRowHeight, left + kRowPlayheadWidth, LaneTop(lane) + kLaneHeight, kPlayhead);
		}
	}
	// One in each lane that holds audio, going round the part that plays,
	// from right to left if that is backwards.
	for (int lane = 0; lane < Lanes::kCount; ++lane) {
		const LoopClock::SPart& part = lanes.fLanes[lane].fPart;
		const int position = static_cast<int>(JBox_GetNumber(iArgs.fParams[PositionParam(lane)]) + 0.5);
		const double reported = position >= 1 && position <= kLastPosition
			? static_cast<double>(position - 1) / static_cast<double>(kLastPosition - 1) : -1.0;
		const int units = part.fEnd > part.fStart ? part.fEnd - part.fStart : lanes.fUnits;
		if (part != playheads->fParts[lane]) {
			// Another part: start afresh rather than glide over to it.
			playheads->fLanes[lane].Update(-1.0, 0.0, iArgs.fTimeStamp.fSystemClockUS);
			playheads->fParts[lane] = part;
		}
		const double at = playheads->fLanes[lane].Update(reported, speed * lanes.fUnits / units, iArgs.fTimeStamp.fSystemClockUS);
		if (at < 0.0 || lanes.fLanes[lane].fEmpty) {
			continue;
		}
		const double across = (part.fStart + units * (part.fReversed ? 1.0 - at : at)) / lanes.fUnits;
		TJBox_Float32 left = kWaveLeft + (kWaveRight - kWaveLeft) * static_cast<TJBox_Float32>(across) - kPlayheadWidth / 2.0f;
		if (left < kWaveLeft) {
			left = kWaveLeft;
		}
		if (left > kWaveRight - kPlayheadWidth) {
			left = kWaveRight - kPlayheadWidth;
		}
		// It keeps out of the moonwalk's row, which is not about where it is.
		Fill(left, LaneTop(lane), left + kPlayheadWidth, LaneTop(lane) + kLaneHeight - kRowHeight, kPlayhead);
	}
}

// The part that plays stays as it is while a marker is dragged, and changes
// when it is dropped: only then is the realtime code, which keeps the
// markers, asked to move it (Lanes::Request). A click on a moonwalk switches a
// stretch off or on, or adds one, at once.
void DragMarkers(TJBox_GestureArgs& ioArgs) {
	if (ioArgs.fDisplayInfo.fParamCount < kPlayheadParamCount || ioArgs.fTap != kJBox_TapRegular || ioArgs.fCall == kJBox_OnMenu) {
		return;
	}
	SPlayheads* playheads = static_cast<SPlayheads*>(JBox_GetNativeObjectRW(ioArgs.fParams[kPlayheadParam_Object]));
	SLanes lanes;
	if (playheads == nullptr || !LoadLanes(ioArgs.fParams[kPlayheadParam_Lanes], lanes)) {
		return;
	}
	SMarkerDrag& drag = playheads->fDrag;
	if (ioArgs.fCall == kJBox_OnTap) {
		drag.fActive = false;
		drag.fLoop = LoadLoop(ioArgs.fParams[kPlayheadParam_Info]);
		int lane = 0;
		int unit = 0;
		if (drag.fLoop >= 0 && FindInMoonwalk(ioArgs.fStartState.fPoint, lanes, ioArgs.fParams[kPlayheadParam_Moonwalk], lane, unit)) {
			const TJBox_UInt32 param = kPlayheadParam_Stretch + lane;
			const int previous = static_cast<int>(JBox_GetNumber(ioArgs.fParams[param]) + 0.5);
			ioArgs.fParams[param] = JBox_MakeNumber(Lanes::Request(drag.fLoop, false, unit, previous));
			ioArgs.fGestureNameKey = "text_switch_stretch";
			ioArgs.fConsumeFlag = true;
			return;
		}
		drag.fActive = drag.fLoop >= 0 && FindMarker(ioArgs.fStartState.fPoint, lanes, drag.fLane, drag.fEnd);
		if (drag.fActive) {
			drag.fMarkers = lanes.fLanes[drag.fLane].fMarkers;
			drag.fFrom = drag.fEnd ? drag.fMarkers.fEnd : drag.fMarkers.fStart;
			drag.fTo = drag.fFrom;
			ioArgs.fConsumeFlag = true;
			ioArgs.fPointingType = kJBox_PointingResizeLeftRight;
		}
		return;
	}
	if (!drag.fActive) {
		return;
	}
	ioArgs.fPointingType = kJBox_PointingResizeLeftRight;
	const double moved = (ioArgs.fCurrentState.fPoint.fX - ioArgs.fStartState.fPoint.fX) * kPixelsPerUnit / (kWaveRight - kWaveLeft) * lanes.fUnits;
	// A marker that is off the grid stays there until it is really moved.
	if (moved <= -0.5 || moved >= 0.5 || drag.fTo != drag.fFrom) {
		drag.fTo = Lanes::Snap(drag.fMarkers, drag.fEnd, drag.fFrom + moved, lanes.fGridUnits, lanes.fUnits);
	}
	ioArgs.fDrawFlag = true;
	if (ioArgs.fCall == kJBox_OnUpdate) {
		return;
	}
	drag.fActive = false;
	if (ioArgs.fCall == kJBox_OnRelease && drag.fTo != drag.fFrom) {
		const TJBox_UInt32 param = kPlayheadParam_Markers + drag.fLane;
		const int previous = static_cast<int>(JBox_GetNumber(ioArgs.fParams[param]) + 0.5);
		ioArgs.fParams[param] = JBox_MakeNumber(Lanes::Request(drag.fLoop, drag.fEnd, drag.fTo, previous));
		ioArgs.fGestureNameKey = "text_move_marker";
	}
}
