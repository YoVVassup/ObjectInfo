#pragma once

// ============================================================================
// StringRules.h - Rules of a string that comes from the INI or the engine
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <cstring>

/// True when the text can be used: not null, not empty, and not one of the
/// engine's "no value" texts, "none" and "<none>", in any case. A value of
/// spaces is usable text: the engine does not trim a key, so this rule does
/// not trim one either.
inline bool IsUsableString(const char* text)
{
	if (!text || *text == '\0')
		return false;

	return _stricmp(text, "none") != 0 && _stricmp(text, "<none>") != 0;
}
