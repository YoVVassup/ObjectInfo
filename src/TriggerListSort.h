#pragma once

// ============================================================================
// TriggerListSort.h - Text ordering of the Trigger Debug list
//
// The list sorts by ID and by name. Both keys live in the engine's
// TriggerTypeClass as char arrays, so a plain pointer compare would order the
// rows by memory address. The order ignores case, so mixed-case IDs form one
// alphabetical list. This header has no YRpp dependency on purpose: the unit
// tests include it without the game headers.
// ============================================================================

#include <algorithm>
#include <cctype>
#include <string_view>

/// True when the text of lhs sorts before the text of rhs, ignoring case.
/// The arguments accept char arrays and char pointers: the text is compared,
/// never the addresses. When the texts differ only in case, the plain
/// character order decides, so the answer is always one way only.
inline bool TriggerTextLess(std::string_view lhs, std::string_view rhs)
{
	const size_t common = std::min(lhs.size(), rhs.size());

	for (size_t i = 0; i < common; ++i)
	{
		const int left = std::tolower((unsigned char)lhs[i]);
		const int right = std::tolower((unsigned char)rhs[i]);

		if (left != right)
			return left < right;
	}

	if (lhs.size() != rhs.size())
		return lhs.size() < rhs.size();

	return lhs < rhs;
}
