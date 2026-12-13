#pragma once

// ============================================================================
// TextFormat.h - String formatting, narrow and wide
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <cstdarg>
#include <cstdio>
#include <string>

/// Size of the stack buffer of the fast path in each appender below. The INI
/// preset buffer in ObjectInfo.cpp has the same size.
constexpr std::size_t TEXT_BUFFER_SIZE = 0x1000;

/// Appends a message formatted with an argument list to a string. Short text,
/// which is nearly all of it, takes one pass through a stack buffer. The text
/// is measured only when it did not fit, and then written whole: it is never
/// cut.
inline void AppendFormatV(std::string& out, const char* pFormat, va_list args)
{
	char buf[TEXT_BUFFER_SIZE];
	va_list size;
	va_copy(size, args);
	const int written = std::vsnprintf(buf, _countof(buf), pFormat, size);
	va_end(size);
	// A non-positive result means there is nothing to append: either an
	// encoding error or an empty result.
	if (written <= 0)
		return;
	if ((std::size_t)written < _countof(buf))
	{
		out.append(buf, (std::size_t)written);
		return;
	}

	// The text did not fit; written is the exact length it needs.
	const std::size_t oldSize = out.size();
	out.resize(oldSize + (std::size_t)written);
	std::vsnprintf(out.data() + oldSize, (std::size_t)written + 1, pFormat, args);
}

/// Wide twin of AppendFormatV, with the same rule: one pass while the text fits
/// the stack buffer, exact sizing only for longer text.
inline void AppendFormatVW(std::wstring& out, const wchar_t* pFormat, va_list args)
{
	wchar_t buf[TEXT_BUFFER_SIZE];
	va_list size;
	va_copy(size, args);
	const int written = _vsnwprintf_s(buf, _countof(buf), _TRUNCATE, pFormat, size);
	va_end(size);
	if (written > 0)
	{
		out.append(buf, (std::size_t)written);
		return;
	}

	// _TRUNCATE gives -1 when the text did not fit. Measure it exactly and write
	// it whole; a non-positive result means there is nothing to append.
	const int needed = _vscwprintf(pFormat, args);
	if (needed <= 0)
		return;

	const std::size_t oldSize = out.size();
	out.resize(oldSize + (std::size_t)needed);
	std::vswprintf(out.data() + oldSize, (std::size_t)needed + 1, pFormat, args);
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

/// Returns a formatted wide string.
inline std::wstring FormatW(const wchar_t* pFormat, ...)
{
	std::wstring text;
	va_list args;
	va_start(args, pFormat);
	AppendFormatVW(text, pFormat, args);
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
