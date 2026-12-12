// ============================================================================
// ObjectInfoTests.cpp - Unit tests for the engine-free helper headers
//
// Covers ObjectInfoDisplay::CanDisplay, the INI preset parser, RGB8882RGB565,
// the Trigger Debug search filter, AppendFormat, the trigger runtime store and
// the list text ordering. Returns a non-zero exit code on failure.
// ============================================================================

#include "DisplayList.h"
#include "TextFormat.h"
#include "TriggerPaging.h"
#include "TriggerRuntimeStore.h"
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
static std::string Describe(size_t value) { return std::to_string(value); }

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

// --- AppendFormat ---------------------------------------------------------

static void TestAppendFormat()
{
	// Several appends give the same text as Format with concatenation.
	std::string text;
	AppendFormat(text, "%s (%s)", "AAAA", "Bravo");
	AppendFormat(text, ", Frame Left(s): %d(%ds)", 180, 3);
	AppendFormat(text, ", Execute Count: %d", 2);
	CHECK_EQ(text, Format("%s (%s)", "AAAA", "Bravo")
		+ Format(", Frame Left(s): %d(%ds)", 180, 3)
		+ Format(", Execute Count: %d", 2));
	CHECK_EQ(text, std::string("AAAA (Bravo), Frame Left(s): 180(3s), Execute Count: 2"));

	// An empty format appends nothing to a non-empty text.
	const std::string kept = text;
	AppendFormat(text, "%s", "");
	CHECK_EQ(text, kept);

	// Appending to a non-empty text keeps its start.
	std::string prefixed = "ID: ";
	AppendFormat(prefixed, "%d", 42);
	CHECK_EQ(prefixed, std::string("ID: 42"));

	// An empty string stays empty when the format is empty, and gets the text otherwise.
	std::string empty;
	AppendFormat(empty, "");
	CHECK_EQ(empty, std::string(""));
	AppendFormat(empty, "%s", "solo");
	CHECK_EQ(empty, std::string("solo"));
}

// --- Trigger debug paging -------------------------------------------------

static void TestTriggerPage()
{
	// An empty list has one page with no rows.
	TriggerPage page = GetTriggerPage(0, 10, 0);
	CHECK_EQ(page.index, 0);
	CHECK_EQ(page.first, 0);
	CHECK_EQ(page.end, 0);
	CHECK_EQ(page.atEnd, true);

	// A page past the end is clamped to the last page.
	page = GetTriggerPage(25, 10, 9);
	CHECK_EQ(page.index, 2);
	CHECK_EQ(page.first, 20);
	CHECK_EQ(page.end, 25);
	CHECK_EQ(page.atEnd, true);

	// A negative page is clamped to the first page.
	page = GetTriggerPage(25, 10, -3);
	CHECK_EQ(page.index, 0);
	CHECK_EQ(page.first, 0);
	CHECK_EQ(page.end, 10);
	CHECK_EQ(page.atEnd, false);

	// A middle page covers its own rows and is not the end.
	page = GetTriggerPage(25, 10, 1);
	CHECK_EQ(page.first, 10);
	CHECK_EQ(page.end, 20);
	CHECK_EQ(page.atEnd, false);

	// Fewer rows than one page.
	page = GetTriggerPage(3, 10, 0);
	CHECK_EQ(page.end, 3);
	CHECK_EQ(page.atEnd, true);

	// An exact multiple of the page size has no empty trailing page: a page
	// past the last one lands on the last, not on an empty extra page.
	page = GetTriggerPage(20, 10, 2);
	CHECK_EQ(page.index, 1);
	CHECK_EQ(page.first, 10);
	CHECK_EQ(page.end, 20);
	CHECK_EQ(page.atEnd, true);
}

// --- Trigger runtime store ------------------------------------------------

static void TestTriggerRuntimeStore()
{
	// The key and the value types are free: the store is a template.
	TriggerRuntimeStore<int, std::string> store(2);

	// A first use creates the entry, a read of an untracked key does not.
	CHECK_EQ(store.Count(), (size_t)0);
	store.Get(1) = "one";
	CHECK_EQ(store.Count(), (size_t)1);
	CHECK_EQ(*store.Find(1), std::string("one"));
	CHECK_EQ(store.Find(2) == nullptr, true);
	CHECK_EQ(store.Count(), (size_t)1);

	// Taking the data of a destroyed trigger empties its entry.
	std::string data;
	CHECK_EQ(store.Take(1, data), true);
	CHECK_EQ(data, std::string("one"));
	CHECK_EQ(store.Count(), (size_t)0);

	// Taking a key that was never tracked is safe and changes nothing.
	std::string untouched = "keep";
	CHECK_EQ(store.Take(2, untouched), false);
	CHECK_EQ(untouched, std::string("keep"));

	// The destroyed list keeps the newest entries, up to the cap.
	TriggerRuntimeStore<int, std::string> capped(2);
	capped.PushDestroyed("a");
	capped.PushDestroyed("b");
	capped.PushDestroyed("c");
	CHECK_EQ(capped.Destroyed().size(), (size_t)2);
	CHECK_EQ(capped.Destroyed()[0], std::string("b"));
	CHECK_EQ(capped.Destroyed()[1], std::string("c"));

	// A full round trip: track, destroy, then read the destroyed data.
	TriggerRuntimeStore<int, std::string> roundTrip(8);
	roundTrip.Get(5) = "five";
	std::string moved;
	CHECK_EQ(roundTrip.Take(5, moved), true);
	roundTrip.PushDestroyed(std::move(moved));
	CHECK_EQ(roundTrip.Count(), (size_t)0);
	CHECK_EQ(roundTrip.Destroyed().size(), (size_t)1);
	CHECK_EQ(roundTrip.Destroyed()[0], std::string("five"));

	// Clear drops both the live entries and the destroyed list.
	roundTrip.Get(7) = "seven";
	roundTrip.Clear();
	CHECK_EQ(roundTrip.Count(), (size_t)0);
	CHECK_EQ(roundTrip.Destroyed().size(), (size_t)0);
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
	TestAppendFormat();
	TestTriggerPage();
	TestTriggerRuntimeStore();
	TestTriggerTextSort();

	std::printf("%d checks, %d failures\n", gChecks, gFailures);
	return gFailures == 0 ? 0 : 1;
}
