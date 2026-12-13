#pragma once

// ============================================================================
// DrawingUtils.h - Drawing and text conversion helpers for ObjectInfo
// ============================================================================

#include <YRPP.h>
#include "OverlayConstants.h"
#include "TextFormat.h"

// Drawing Utilities
// ============================================================================

/// Draws text with a black outline for readability against any background.
/// Renders 18 offset copies in black, then the original text in the specified color.
inline void DrawTextOutline(const wchar_t* text, int x, int y, int color)
{
	if (!text)
		return;

	static constexpr int offsets[][2] = {
		{-2,0},{2,0},{0,-2},{0,2},{-2,-2},{2,-2},{-2,2},{2,2},
		{-1,-2},{0,-2},{1,-2},{-2,-1},{2,-1},{-2,1},{2,1},{-1,2},{0,2},{1,2}
	};
	for (auto& off : offsets)
		DSurface::Composite->DrawText(text, x + off[0], y + off[1], COLOR_BLACK);
	DSurface::Composite->DrawText(text, x, y, color);
}

// ============================================================================

// Utility Functions
// ============================================================================

/// Wrapper for Drawing::GetTextDimensions with default parameters.
inline RectangleStruct GetTextDimensionsCompat(const wchar_t* text)
{
	if (!text)
		return { 0, 0, 0, 0 };

	return Drawing::GetTextDimensions(text, { 0, 0 }, 0);
}

/// Measures one overlay text line. The height is fixed to one line.
inline RectangleStruct MeasureOverlayText(const wchar_t* text)
{
	RectangleStruct rect = GetTextDimensionsCompat(text);
	rect.Height = TEXT_LINE_HEIGHT;
	return rect;
}

/// Draws one text line at x and moves y by one line height: down normally,
/// up when bottomUp is set. Returns the rectangle the text occupies.
inline RectangleStruct DrawOverlayLine(const wchar_t* text, int x, int& y, int color, bool bottomUp = false)
{
	RectangleStruct rect = MeasureOverlayText(text);
	rect.X = x;
	rect.Y = y;

	DrawTextOutline(text, rect.X, rect.Y, color);
	y += bottomUp ? -rect.Height : rect.Height;
	return rect;
}

/// Draws a text button with outline and returns the right edge X coordinate.
/// Stores the clickable rectangle in outRect for mouse hit-testing.
inline int DrawTextButton(const wchar_t* text, int x, int y, int color, RectangleStruct& outRect)
{
	RectangleStruct rect = MeasureOverlayText(text);
	rect.X = x;
	rect.Y = y;
	outRect = rect;

	DrawTextOutline(text, rect.X, rect.Y, color);
	return rect.X + rect.Width;
}

/// Converts a narrow string (ANSI codepage) into a wide buffer, reusing the
/// storage the buffer already has.
inline void ToWide(const char* str, std::wstring& out)
{
	out.clear();
	if (!str || !*str)
		return;

	// The count includes the terminating null, so make room for it, write the
	// text, then drop the null from the size.
	const int len = MultiByteToWideChar(CP_ACP, 0, str, -1, nullptr, 0);
	if (len <= 1)
		return;

	out.resize(len);
	MultiByteToWideChar(CP_ACP, 0, str, -1, out.data(), len);
	out.resize(len - 1);
}

/// Converts a narrow string (ANSI codepage) to a wide string.
inline std::wstring A2W(const char* str)
{
	std::wstring result;
	ToWide(str, result);
	return result;
}

/// Writes a formatted message to the game's log file (gamemd.log).
inline void LogGame(const char* pFormat, ...)
{
	JMP_STD(0x4068E0);
}

/// Formats and writes a message to the game log.
inline void Log(const char* pFormat, ...)
{
	std::string text;
	va_list args;
	va_start(args, pFormat);
	AppendFormatV(text, pFormat, args);
	va_end(args);
	LogGame("%s", text.c_str());
}

/// Displays a formatted message in the in-game message list.
inline void Message(const wchar_t* pFormat, ...)
{
	MessageListClass::Instance.PrintMessage(FormatW(pFormat).c_str());
}

// ============================================================================
