#pragma once

// ============================================================================
// DisplayList.h - Display presets, preset parser and display colors
//
// This header has no YRpp dependency on purpose: the unit tests include it
// without the game headers.
// ============================================================================

#include <algorithm>
#include <string>
#include <vector>

/// Converts 8-bit RGB components to 16-bit RGB565 format used by the game surface.
inline int RGB8882RGB565(int r, int g, int b)
{
	return ((r & 0b11111000) << 8) | ((g & 0b11111100) << 3) | (b >> 3);
}

/// Splits one INI preset value ("id,hp,owner") into field names.
/// Spaces around a name are dropped and empty items are skipped.
inline std::vector<std::string> ParsePresetList(const std::string& value)
{
	static const std::string spaces = " \t\r\n";
	std::vector<std::string> fields;
	size_t start = 0;

	while (start < value.size())
	{
		const size_t comma = value.find(',', start);
		const size_t end = (comma == std::string::npos) ? value.size() : comma;
		const size_t first = value.find_first_not_of(spaces, start);

		// npos fails this compare, so an empty item is skipped.
		if (first < end)
		{
			const size_t last = value.find_last_not_of(spaces, end - 1);
			fields.emplace_back(value, first, last - first + 1);
		}

		if (comma == std::string::npos)
			break;

		start = comma + 1;
	}

	return fields;
}

// ============================================================================
// ObjectInfoDisplay - Preset-based field display system
// ============================================================================

/// Manages which fields are shown in the object info overlay.
/// Presets are loaded from [ObjectInfoDisplayLists] in objectinfo.ini.
/// Each preset is a comma-separated list of field names.
/// An empty preset shows every field.
class ObjectInfoDisplay {
public:
	inline static std::vector<std::vector<std::string>> DisplayLists;
	inline static int DisplayListIndex = 0;
	inline static int DisplayOffsetX = 0;
	inline static int DisplayOffsetY = 0;

	/// Cycles to the next display preset.
	static void ChangeNextList()
	{
		DisplayListIndex++;
		if ((size_t)DisplayListIndex >= DisplayLists.size())
			DisplayListIndex = 0;
	}

	/// Returns the currently active preset list.
	static const std::vector<std::string>& GetList()
	{
		if (!ObjectInfoDisplay::DisplayLists.empty())
		{
			const std::size_t index = (DisplayListIndex >= 0 && (std::size_t)DisplayListIndex < DisplayLists.size())
				? (std::size_t)DisplayListIndex
				: 0;
			return DisplayLists[index];
		}

		static const std::vector<std::string> empty = { "NONEALL" };
		return empty;
	}

	/// Checks whether a field should be displayed in the current preset.
	/// If required is non-empty, name must match it exactly.
	/// No configured presets or an empty preset shows every field.
	static bool CanDisplay(const char* name, const std::string& required = "")
	{
		if (!name)
			return false;

		if (!required.empty() && required != name)
			return false;

		if (ObjectInfoDisplay::DisplayLists.empty())
			return true;

		const auto& list = GetList();
		return list.empty() || std::find(list.begin(), list.end(), name) != list.end();
	}
};
