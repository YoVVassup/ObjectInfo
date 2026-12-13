// ============================================================================
// GeneralUtils.cpp - String utility implementations
// ============================================================================

#include "GeneralUtils.h"
#include "StringRules.h"

const wchar_t* GeneralUtils::LoadStringOrDefault(const char* key, const wchar_t* defaultValue)
{
	if (!IsUsableString(key))
		return defaultValue;

	// Trim the key the same way IsUsableString checked it, so a padded key
	// reaches the string table without its surrounding spaces.
	const std::string trimmed = TrimSpaces(key);
	return StringTable::LoadString(trimmed.c_str());
}

const wchar_t* GeneralUtils::LoadStringUnlessMissing(const char* key, const wchar_t* defaultValue)
{
	const wchar_t* result = LoadStringOrDefault(key, defaultValue);
	return wcsstr(result, L"MISSING:") ? defaultValue : result;
}
