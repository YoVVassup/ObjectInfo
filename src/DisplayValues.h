#pragma once

// ============================================================================
// DisplayValues.h - Value rules of the object info panel
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <cstring>

/// True when two type IDs are the same text. The engine keeps an ID in a char
/// array, so a plain == compares addresses and is always false for two
/// different objects.
inline bool SameId(const char* left, const char* right)
{
	return left && right && std::strcmp(left, right) == 0;
}

/// Power of a building at the given health, rounded to the nearest whole
/// number. A missing strength keeps the full power, and health above the
/// strength does not add power.
inline int PowerAtHealth(int power, int health, int strength)
{
	if (power <= 0 || strength <= 0)
		return power;
	if (health <= 0)
		return 0;
	if (health >= strength)
		return power;

	// Rounded half up in whole numbers: no floating point on the draw path.
	return (power * health + strength / 2) / strength;
}
