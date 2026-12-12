#pragma once

// ============================================================================
// AITriggerListFilter.h - Which AI triggers the panel lists for one house
//
// Also the page numbers of that list: how many pages it has, which page is the
// last, and how a page number is held inside the range.
//
// The caller owns the triggers and the houses; this header owns the rule that
// picks the houses to ask about. It has no YRpp dependency on purpose: the unit
// tests include it without the game headers.
// ============================================================================

/// Cache state that fits no house selection, so the next call rebuilds.
constexpr int AiTriggerCacheEmpty = -2;

/// True when a cached trigger list still fits the house selection. The number
/// of houses is part of the key: a house that leaves the game shrinks the list,
/// and the same index then points at a different house.
inline bool AiTriggerCacheIsValid(int cachedHouse, int cachedHouseCount, int selectedHouse, int houseCount)
{
	return cachedHouse == selectedHouse && cachedHouseCount == houseCount;
}

/// Next house of the AI house list. The list starts again at all houses, which
/// is the index -1.
inline int AiNextHouse(int selectedHouse, int houseCount)
{
	if (houseCount <= 0)
		return -1;

	const int next = selectedHouse + 1;
	return next < houseCount ? next : -1;
}

/// True when a click is on the status column of a row, which toggles the
/// trigger instead of showing its text.
inline bool AiClickOnStatusColumn(int mouseX, int rowX, int statusWidth)
{
	return mouseX < rowX + statusWidth;
}

/// Number of pages for total items, at least 1.
inline int AiPageCount(int total, int perPage)
{
	if (perPage <= 0 || total <= 0)
		return 1;
	return (total + perPage - 1) / perPage;
}

/// Last page index for total items, at least 0.
inline int AiLastPage(int total, int perPage)
{
	return AiPageCount(total, perPage) - 1;
}

/// Page held inside the range of the list.
inline int AiClampPage(int page, int total, int perPage)
{
	const int last = AiLastPage(total, perPage);
	if (page < 0)
		return 0;
	return page > last ? last : page;
}

/// Why the house selection changed.
enum class AiHouseChange
{
	Picked,   // the house button chose another house
	LeftGame, // the selected house left the game
};

/// Page after Page Up, on the button and on the hotkey: the page before, and the
/// first page goes to the last one.
inline int AiPageAfterPageUp(int page, int total, int perPage)
{
	return page <= 0 ? AiLastPage(total, perPage) : page - 1;
}

/// Page after Page Down, on the button and on the hotkey: the next page, and the
/// last page goes back to the first.
inline int AiPageAfterPageDown(int page, int total, int perPage)
{
	return page >= AiLastPage(total, perPage) ? 0 : page + 1;
}

/// Page after the house selection changed. A picked house starts its list at
/// the first page, even when the new list still has the page of the old one; a
/// house that left the game keeps the page, held inside the new list.
inline int AiPageAfterHouseChange(AiHouseChange change, int page, int total, int perPage)
{
	if (change == AiHouseChange::Picked)
		return 0;

	return AiClampPage(page, total, perPage);
}

/// True when a trigger belongs to the list for the selected house. A selected
/// index of -1 means every house; an index past the end keeps no trigger and
/// asks about no house. matchesHouse is asked about one house at a time and
/// stops at the first match.
template<typename MatchesHouse>
inline bool AiTriggerBelongsToHouseList(int selectedHouse, int houseCount, MatchesHouse matchesHouse)
{
	if (selectedHouse < 0)
	{
		for (int i = 0; i < houseCount; ++i)
			if (matchesHouse(i))
				return true;
		return false;
	}

	return selectedHouse < houseCount && matchesHouse(selectedHouse);
}
