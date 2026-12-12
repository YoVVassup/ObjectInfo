// ============================================================================
// ObjectInfoTests.cpp - Unit tests for the engine-free helper headers
//
// Covers ObjectInfoDisplay::CanDisplay, the INI preset parser, RGB8882RGB565,
// the Trigger Debug search filter and the list text ordering. Returns a
// non-zero exit code on failure.
// ============================================================================

#include "DisplayList.h"
#include "TriggerSearch.h"
#include "TriggerListSort.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

static int gChecks = 0;
static int gFailures = 0;

// --- Test reporting -------------------------------------------------------

static std::string Describe(const std::wstring& value)
{
	std::string text;
	for (const wchar_t ch : value)
		text.push_back(ch < 128 ? (char)ch : '?');
	return text;
}

static std::string Describe(const std::string& value) { return value; }
static std::string Describe(bool value) { return value ? "true" : "false"; }
static std::string Describe(int value) { return std::to_string(value); }

static std::string Describe(const std::vector<std::string>& value)
{
	std::string text = "{";

	for (size_t i = 0; i < value.size(); ++i)
	{
		if (i > 0)
			text += ", ";
		text += value[i];
	}

	return text + "}";
}

template<typename T>
static void CheckEqual(const T& actual, const T& expected, const char* what, int line)
{
	++gChecks;

	if (!(actual == expected))
	{
		++gFailures;
		std::printf("FAIL (line %d) %s:\n  got:      %s\n  expected: %s\n",
			line, what, Describe(actual).c_str(), Describe(expected).c_str());
	}
}

#define CHECK_EQ(actual, expected) CheckEqual((actual), (expected), #actual, __LINE__)

// --- ObjectInfoDisplay::CanDisplay ---------------------------------------

static void TestCanDisplay()
{
	// A regular preset shows only the listed fields.
	ObjectInfoDisplay::DisplayLists = { { "id", "hp" } };
	ObjectInfoDisplay::DisplayListIndex = 0;
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("id"), true);
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("hp"), true);
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("owner"), false);

	// Names must match exactly.
	ObjectInfoDisplay::DisplayLists = { { "hp", "owner" } };
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("hp", "hp"), true);
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("hp", "owner"), false);

	// An empty preset shows every field.
	ObjectInfoDisplay::DisplayLists = { {} };
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("id"), true);
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("anything"), true);

	// NONEALL is a field name; callers treat it as "show all fields".
	ObjectInfoDisplay::DisplayLists = { { "NONEALL" } };
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("NONEALL"), true);
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("id"), false);

	// No presets at all shows every field.
	ObjectInfoDisplay::DisplayLists.clear();
	CHECK_EQ(ObjectInfoDisplay::CanDisplay("id"), true);

	// Preset cycling wraps around.
	ObjectInfoDisplay::DisplayLists = { { "a" }, { "b" }, { "c" } };
	ObjectInfoDisplay::DisplayListIndex = 0;
	ObjectInfoDisplay::ChangeNextList();
	CHECK_EQ(ObjectInfoDisplay::DisplayListIndex, 1);
	ObjectInfoDisplay::ChangeNextList();
	CHECK_EQ(ObjectInfoDisplay::DisplayListIndex, 2);
	ObjectInfoDisplay::ChangeNextList();
	CHECK_EQ(ObjectInfoDisplay::DisplayListIndex, 0);
}

// --- INI preset parsing ---------------------------------------------------

static void TestPresetParsing()
{
	CHECK_EQ(ParsePresetList(""), std::vector<std::string>{});
	CHECK_EQ(ParsePresetList("id"), std::vector<std::string>{ "id" });
	CHECK_EQ(ParsePresetList("id,hp,owner"), (std::vector<std::string>{ "id", "hp", "owner" }));

	// Spaces around names are dropped.
	CHECK_EQ(ParsePresetList(" id , hp "), (std::vector<std::string>{ "id", "hp" }));

	// Empty items are skipped.
	CHECK_EQ(ParsePresetList("id,,hp,"), (std::vector<std::string>{ "id", "hp" }));
	CHECK_EQ(ParsePresetList(" , , "), std::vector<std::string>{});
	CHECK_EQ(ParsePresetList(","), std::vector<std::string>{});
}

// --- RGB565 conversion ----------------------------------------------------

static void TestRgb565()
{
	CHECK_EQ(RGB8882RGB565(0, 0, 0), 0x0000);
	CHECK_EQ(RGB8882RGB565(255, 255, 255), 0xFFFF);
	CHECK_EQ(RGB8882RGB565(255, 0, 0), 0xF800);
	CHECK_EQ(RGB8882RGB565(0, 255, 0), 0x07E0);
	CHECK_EQ(RGB8882RGB565(0, 0, 255), 0x001F);
	CHECK_EQ(RGB8882RGB565(128, 64, 32), 0x8204);
	CHECK_EQ(RGB8882RGB565(100, 150, 200), 0x64B9);
}

// --- Trigger search filter ------------------------------------------------

static void TestSearchFilter()
{
	// Plain text is lower-cased and kept.
	TriggerSearchFilter filter = ParseSearchFilter(L"Beta");
	CHECK_EQ(filter.needle, std::wstring(L"beta"));
	CHECK_EQ(filter.exclude, false);

	// Spaces around the text are ignored.
	filter = ParseSearchFilter(L"  !Beta!  ");
	CHECK_EQ(filter.needle, std::wstring(L"beta"));
	CHECK_EQ(filter.exclude, true);

	// A lone "!" stays a literal needle. "!!" is too short to be an exclusion.
	filter = ParseSearchFilter(L"!");
	CHECK_EQ(filter.needle, std::wstring(L"!"));
	CHECK_EQ(filter.exclude, false);

	filter = ParseSearchFilter(L"!!");
	CHECK_EQ(filter.needle, std::wstring(L"!!"));
	CHECK_EQ(filter.exclude, false);

	filter = ParseSearchFilter(L"");
	CHECK_EQ(filter.Empty(), true);

	// Matching over display texts.
	const std::vector<std::string> items = { "Alpha (AAA)", "Beta (BBB)" };
	auto identity = [](const std::string& item) { return std::wstring(item.begin(), item.end()); };

	CHECK_EQ(FilterBySearch(items, L"beta", identity), (std::vector<std::string>{ "Beta (BBB)" }));
	CHECK_EQ(FilterBySearch(items, L"BETA", identity), (std::vector<std::string>{ "Beta (BBB)" }));
	CHECK_EQ(FilterBySearch(items, L"!beta!", identity), (std::vector<std::string>{ "Alpha (AAA)" }));
	CHECK_EQ(FilterBySearch(items, L"zzz", identity), std::vector<std::string>{});
	CHECK_EQ(FilterBySearch(items, L"   ", identity), std::vector<std::string>{});
	CHECK_EQ(FilterBySearch(items, L"", identity), std::vector<std::string>{});

	// Items without display text never match, even when the filter excludes.
	const std::vector<std::string> withEmpty = { "", "Beta (BBB)" };
	CHECK_EQ(FilterBySearch(withEmpty, L"!zzz!", identity), (std::vector<std::string>{ "Beta (BBB)" }));
}

// --- Trigger list text ordering -------------------------------------------

static void TestTriggerTextSort()
{
	// One array, so the addresses rise with the index. A pointer compare would
	// say bravo comes first; the text order says the opposite.
	const char* keys[] = { "bravo", "alpha" };
	CHECK_EQ(std::less<const char*>()(keys[0], keys[1]), true);
	CHECK_EQ(TriggerTextLess(keys[0], keys[1]), false);

	// A prefix sorts before the longer text.
	CHECK_EQ(TriggerTextLess("in", "inside"), true);

	// Case does not change the order.
	CHECK_EQ(TriggerTextLess("alpha", "Bravo"), true);
	CHECK_EQ(TriggerTextLess("BRAVO", "alpha"), false);

	// Text that differs only in case still compares one way only.
	CHECK_EQ(TriggerTextLess("ABC", "abc"), true);
	CHECK_EQ(TriggerTextLess("abc", "ABC"), false);

	// Equal text in two buffers is neither before nor after.
	char first[8] = "same";
	char second[8] = "same";
	CHECK_EQ(TriggerTextLess(first, second), false);

	// Mixed-case IDs form one alphabetical list, by text and not by address.
	std::vector<std::string_view> sorted = { "Bravo", "alpha", "Charlie" };
	std::sort(sorted.begin(), sorted.end(), TriggerTextLess);
	CHECK_EQ(std::string(sorted[0]), std::string("alpha"));
	CHECK_EQ(std::string(sorted[1]), std::string("Bravo"));
	CHECK_EQ(std::string(sorted[2]), std::string("Charlie"));
}

// --- Entry point ----------------------------------------------------------

int main()
{
	TestCanDisplay();
	TestPresetParsing();
	TestRgb565();
	TestSearchFilter();
	TestTriggerTextSort();

	std::printf("%d checks, %d failures\n", gChecks, gFailures);
	return gFailures == 0 ? 0 : 1;
}
