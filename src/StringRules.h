#pragma once

// ============================================================================
// StringRules.h - Rules of a string that comes from the INI or the engine
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>

/// Returns the text without leading and trailing spaces. A null pointer gives
/// an empty result, so callers can trim first and test the result.
inline std::string TrimSpaces(const char* text)
{
	if (!text)
		return {};

	std::string value(text);
	auto isSpace = [](unsigned char ch) { return std::isspace(ch) != 0; };
	auto first = std::find_if_not(value.begin(), value.end(), isSpace);
	if (first == value.end())
		return {};
	auto last = std::find_if_not(value.rbegin(), value.rend(), isSpace).base();
	return std::string(first, last);
}

/// True when the text can be used: not null, not only spaces, and not one of
/// the engine's "no value" texts, "none" and "<none>", in any case. Spaces
/// around the text are ignored, the same as at the point of use.
inline bool IsUsableString(const char* text)
{
	const std::string trimmed = TrimSpaces(text);
	return !trimmed.empty() &&
		_stricmp(trimmed.c_str(), "none") != 0 &&
		_stricmp(trimmed.c_str(), "<none>") != 0;
}