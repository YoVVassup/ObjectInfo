#pragma once

// ============================================================================
// TextFormat.h - Narrow string formatting
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <cstdarg>
#include <cstdio>
#include <string>

/// Appends a message formatted with an argument list to a string. The text
/// goes through a stack buffer, so no temporary string is built.
inline void AppendFormatV(std::string& out, const char* pFormat, va_list args)
{
	char buf[0x1000];
	vsnprintf(buf, sizeof(buf), pFormat, args);
	out += buf;
}

/// Returns a formatted string.
inline std::string Format(const char* pFormat, ...)
{
	std::string text;
	va_list args;
	va_start(args, pFormat);
	AppendFormatV(text, pFormat, args);
	va_end(args);
	return text;
}

/// Appends a formatted message to a string.
inline void AppendFormat(std::string& out, const char* pFormat, ...)
{
	va_list args;
	va_start(args, pFormat);
	AppendFormatV(out, pFormat, args);
	va_end(args);
}
