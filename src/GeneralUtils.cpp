// ============================================================================
// GeneralUtils.cpp - String utility implementations
// ============================================================================

#include "GeneralUtils.h"
#include "StringRules.h"

const wchar_t* GeneralUtils::LoadStringOrDefault(const char* key, const wchar_t* defaultValue)
{
	return IsUsableString(key) ? StringTable::LoadString(key) : defaultValue;
}

const wchar_t* GeneralUtils::LoadStringUnlessMissing(const char* key, const wchar_t* defaultValue)
{
	const wchar_t* result = LoadStringOrDefault(key, defaultValue);
	return wcsstr(result, L"MISSING:") ? defaultValue : result;
}
