#pragma once

// ============================================================================
// TriggerSearch.h - Search filter for the Trigger Debug list
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <cwctype>
#include <string>
#include <vector>

/// Removes leading and trailing spaces.
inline std::wstring TrimSearchText(const std::wstring& text)
{
	const size_t start = text.find_first_not_of(L" \t\n\r\f\v");
	if (start == std::wstring::npos)
		return {};

	const size_t end = text.find_last_not_of(L" \t\n\r\f\v");
	return text.substr(start, end - start + 1);
}

/// Converts text to lower case for case-insensitive search.
inline std::wstring ToLowerSearchText(const std::wstring& text)
{
	std::wstring result;
	result.reserve(text.size());

	for (const wchar_t ch : text)
		result.push_back((wchar_t)std::towlower(ch));

	return result;
}

/// Search box state. Text between two "!" characters excludes matches.
struct TriggerSearchFilter
{
	std::wstring needle;  // lower-case text to find
	bool exclude = false;

	bool Empty() const { return needle.empty(); }
};

/// Parses the search box text into a filter.
inline TriggerSearchFilter ParseSearchFilter(const std::wstring& input)
{
	TriggerSearchFilter filter;
	std::wstring text = TrimSearchText(ToLowerSearchText(input));

	if (text.size() > 2 && text.front() == L'!' && text.back() == L'!')
	{
		text = text.substr(1, text.size() - 2);
		filter.exclude = true;
	}

	filter.needle = text;
	return filter;
}

/// Returns the items whose display text passes the filter.
/// Items with empty display text are skipped.
template<typename Item, typename GetTextFn>
std::vector<Item> FilterBySearch(const std::vector<Item>& items, const std::wstring& source, GetTextFn getText)
{
	std::vector<Item> result;
	const TriggerSearchFilter filter = ParseSearchFilter(source);

	if (filter.Empty())
		return result;

	for (const auto& item : items)
	{
		const std::wstring text = getText(item);
		if (text.empty())
			continue;

		const bool matches = ToLowerSearchText(text).find(filter.needle) != std::wstring::npos;
		if (filter.exclude ? !matches : matches)
			result.push_back(item);
	}

	return result;
}
