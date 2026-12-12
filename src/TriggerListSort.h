#pragma once

// ============================================================================
// TriggerListSort.h - Text ordering of the Trigger Debug list
//
// The list sorts by ID and by name. Both keys live in the engine's
// TriggerTypeClass as char arrays, so a plain pointer compare would order the
// rows by memory address. This header has no YRpp dependency on purpose: the
// unit tests include it without the game headers.
// ============================================================================

#include <string_view>

/// True when the text of lhs sorts before the text of rhs.
/// The arguments accept char arrays and char pointers. The text is compared,
/// never the addresses.
inline bool TriggerTextLess(std::string_view lhs, std::string_view rhs)
{
	return lhs < rhs;
}
