// ============================================================================
// ObjectInfoTests.cpp - Unit tests for the engine-free helper headers
//
// Covers ObjectInfoDisplay::CanDisplay, the INI preset parser, RGB8882RGB565,
// the Trigger Debug search filter, AppendFormat, the trigger runtime store and
// the list text ordering. Returns a non-zero exit code on failure.
// ============================================================================

#include "DisplayList.h"
#include "DisplayValues.h"
#include "StringRules.h"
#include "TextFormat.h"
#include "TriggerPaging.h"
#include "TriggerRowText.h"
#include "TriggerRuntimeStore.h"
#include "TriggerSearch.h"
#include "TriggerListSort.h"
#include "AITriggerListFilter.h"
#include "AITriggerRules.h"
#include "AITriggerRowText.h"
#include "GameVersion.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>
#include <stdlib.h>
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
static std::string Describe(double value)
{
	char text[32];
	std::snprintf(text, sizeof(text), "%.4f", value);
	return text;
}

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

// --- DisplayValues: SameId and PowerAtHealth -----------------------------

// --- StringRules: IsUsableString -----------------------------------------

static void TestIsUsableString()
{
	// A missing key and an empty value both give no text.
	CHECK_EQ(IsUsableString(nullptr), false);
	CHECK_EQ(IsUsableString(""), false);

	// The engine writes "none" and "<none>" for no value, in any case.
	CHECK_EQ(IsUsableString("NONE"), false);
	CHECK_EQ(IsUsableString("<None>"), false);

	// A text of spaces only gives nothing to show, the same as an empty one.
	CHECK_EQ(IsUsableString(" "), false);

	// A real key passes; spaces around it are trimmed at the point of use.
	CHECK_EQ(IsUsableString("GDIGEN"), true);
	CHECK_EQ(IsUsableString(" GDIGEN "), true);
	CHECK_EQ(TrimSpaces(" GDIGEN "), std::string("GDIGEN"));
}

static void TestDisplayValues()
{
	// Two separate arrays with the same text are the same type. A plain == on
	// the arrays compares addresses and answers false here.
	char left[0x18] = "GDIGEN";
	char right[0x18] = "GDIGEN";
	char other[0x18] = "GDIWEAP";
	CHECK_EQ(SameId(left, right), true);
	CHECK_EQ(SameId(left, other), false);
	CHECK_EQ(SameId(left, nullptr), false);

	// An engine ID comes as a char array, a parent country name as a plain
	// pointer. The mix must still compare the text, not the addresses.
	const char* text = "GDIGEN";
	CHECK_EQ(SameId(left, text), true);

	// Power follows health and is rounded, not cut: 50 power at a third of the
	// health is 17, and a plain cast to int would give 16.
	CHECK_EQ(PowerAtHealth(100, 50, 100), 50);
	CHECK_EQ(PowerAtHealth(50, 33, 100), 17);
	CHECK_EQ(PowerAtHealth(100, 0, 100), 0);
	CHECK_EQ(PowerAtHealth(100, 150, 100), 100);
	CHECK_EQ(PowerAtHealth(100, 50, 0), 100);
	CHECK_EQ(PowerAtHealth(-20, 50, 100), -20);
}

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

	// Empty formats take the early-return path.
	CHECK_EQ(Format(""), std::string(""));
	CHECK_EQ(FormatW(L""), std::wstring(L""));

	// Text longer than the stack buffer is written whole, not cut.
	const std::string longText(5000, 'x');
	CHECK_EQ(Format("%s", longText.c_str()), longText);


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

// --- Trigger debug row text -----------------------------------------------

static void TestTriggerRowText()
{
	std::string text;

	// A live row without the detailed mode shows only the ID and the name.
	TriggerRow row;
	row.id = "AAAA";
	row.name = "Bravo";
	BuildTriggerRowText(row, false, text);
	CHECK_EQ(text, std::string("AAAA (Bravo)"));

	// The detailed mode adds every field that has data, and lists the
	// conditions last first.
	const std::vector<bool> occured = { true, false, true };
	row.enabled = true;
	row.framesLeft = 180;
	row.resetTimer = 240;
	row.lastExecutedFrame = 30;
	row.executedCount = 6;
	row.pOccuredEvents = &occured;
	row.conditionKinds[0] = 1;
	row.conditionKinds[1] = 2;
	row.conditionKinds[2] = 3;
	row.conditionCount = 3;
	BuildTriggerRowText(row, true, text);
	CHECK_EQ(text, std::string("AAAA (Bravo), Frame Left(s): 180(12s) (Modified), Last Executed Frame(s): 30(2s), Execute Count: 6, Conditions: 3[@] 2[  ] 1[@]"));

	// A disabled trigger shows no conditions.
	row.enabled = false;
	BuildTriggerRowText(row, true, text);
	CHECK_EQ(text, std::string("AAAA (Bravo), Frame Left(s): 180(12s) (Modified), Last Executed Frame(s): 30(2s), Execute Count: 6"));

	// A null event list shows no conditions even when enabled.
	row.enabled = true;
	row.pOccuredEvents = nullptr;
	BuildTriggerRowText(row, true, text);
	CHECK_EQ(text, std::string("AAAA (Bravo), Frame Left(s): 180(12s) (Modified), Last Executed Frame(s): 30(2s), Execute Count: 6"));

	// Empty ID and name do not crash.
	TriggerRow empty;
	empty.id = "";
	empty.name = "";
	BuildTriggerRowText(empty, false, text);
	CHECK_EQ(text, std::string(" ()"));

	// Frame conversion rounds down.
	CHECK_EQ(FramesToSeconds(0), 0);
	CHECK_EQ(FramesToSeconds(14), 0);
	CHECK_EQ(FramesToSeconds(15), 1);

	// A row with no tracked data shows only the base text in detailed mode.
	TriggerRow untouched;
	untouched.id = "CCCC";
	untouched.name = "Delta";
	BuildTriggerRowText(untouched, true, text);
	CHECK_EQ(text, std::string("CCCC (Delta)"));

	// An expired row shows its last run, the count and the expired frame.
	TriggerRow expired;
	expired.expired = true;
	expired.id = "BBBB";
	expired.name = "Charlie";
	expired.lastExecutedFrame = 45;
	expired.executedCount = 2;
	expired.destroyedFrame = 60;
	BuildTriggerRowText(expired, true, text);
	CHECK_EQ(text, std::string("<Expired> BBBB (Charlie), Last Executed Frame(s): 45(3s), Execute Count: 2, Expired Frame(s): 60(4s)"));

	// The builder replaces the previous text.
	BuildTriggerRowText(row, false, text);
	CHECK_EQ(text, std::string("AAAA (Bravo)"));

	// The event state is bounded by the 32-bit mask, whatever the chain length.
	CHECK_EQ(TriggerConditionCount(0), 0);
	CHECK_EQ(TriggerConditionCount(5), 5);
	CHECK_EQ(TriggerConditionCount(32), 32);
	CHECK_EQ(TriggerConditionCount(40), 32);

	// A row shows at most 32 conditions, even with more tracked state.
	TriggerRow many;
	many.id = "DDDD";
	many.name = "Echo";
	many.enabled = true;
	const std::vector<bool> manyFlags(40, true);
	many.pOccuredEvents = &manyFlags;
	many.conditionCount = TRIGGER_CONDITIONS_MAX;
	BuildTriggerRowText(many, true, text);
	CHECK_EQ((int)std::count(text.begin(), text.end(), '['), TRIGGER_CONDITIONS_MAX);

	// Exactly 32 conditions fit: the state is not cut and no mark is lost.
	TriggerRow full;
	full.id = "EEEE";
	full.name = "Foxtrot";
	full.enabled = true;
	for (int k = 0; k < TRIGGER_CONDITIONS_MAX; ++k)
		full.conditionKinds[k] = k;
	full.conditionCount = TRIGGER_CONDITIONS_MAX;

	// Every even kind happened, so half of the marks carry the @ sign.
	std::vector<bool> fullFlags(TRIGGER_CONDITIONS_MAX, false);
	for (int k = 0; k < TRIGGER_CONDITIONS_MAX; k += 2)
		fullFlags[k] = true;
	full.pOccuredEvents = &fullFlags;

	BuildTriggerRowText(full, true, text);
	CHECK_EQ((int)std::count(text.begin(), text.end(), '['), TRIGGER_CONDITIONS_MAX);
	CHECK_EQ((int)std::count(text.begin(), text.end(), '@'), TRIGGER_CONDITIONS_MAX / 2);
	CHECK_EQ(text.rfind("EEEE (Foxtrot)", 0), (size_t)0);
	// The last condition prints first; the first one closes the list.
	CHECK_EQ(text.find(", Conditions: 31[  ] 30[@]") != std::string::npos, true);
	CHECK_EQ(text.compare(text.size() - 5, 5, " 0[@]"), 0);
}

// --- Trigger runtime store ------------------------------------------------

static void TestLongText()
{
	// Text much longer than any stack buffer the project used to hold stays
	// whole: nothing is cut in silence.
	const std::string longText(5000, 'x');
	const std::string formatted = Format("[%s]", longText.c_str());
	CHECK_EQ(formatted.size(), (size_t)5002);
	CHECK_EQ(formatted.front(), '[');
	CHECK_EQ(formatted.back(), ']');

	// Appending twice keeps both copies and the text between them.
	std::string out;
	AppendFormat(out, "%s", longText.c_str());
	AppendFormat(out, "-%s", longText.c_str());
	CHECK_EQ(out.size(), (size_t)10001);
	CHECK_EQ(out[5000], '-');

	// The wide twin follows the same rule: a short text fits the stack buffer,
	// a long one is measured and kept whole.
	const std::wstring wideShort = FormatW(L"%d-%s", 7, L"seven");
	CHECK_EQ(wideShort == L"7-seven", true);

	const std::wstring wideLong(5000, L'x');
	const std::wstring wideResult = FormatW(L"[%s]", wideLong.c_str());
	CHECK_EQ(wideResult.size(), (size_t)5002);
	CHECK_EQ(wideResult.front(), L'[');
	CHECK_EQ(wideResult.back(), L']');

	// The buffer holds TEXT_BUFFER_SIZE - 1 characters. One character less
	// takes the fast path, one more takes the exact path, and neither cuts.
	const std::string fitsFastPath(TEXT_BUFFER_SIZE - 1, 'f');
	const std::string needsExactPath(TEXT_BUFFER_SIZE, 'e');
	CHECK_EQ(Format("%s", fitsFastPath.c_str()).size(), TEXT_BUFFER_SIZE - 1);
	CHECK_EQ(Format("%s", needsExactPath.c_str()).size(), TEXT_BUFFER_SIZE);

	const std::wstring wideFitsFastPath(TEXT_BUFFER_SIZE - 1, L'f');
	const std::wstring wideNeedsExactPath(TEXT_BUFFER_SIZE, L'e');
	CHECK_EQ(FormatW(L"%s", wideFitsFastPath.c_str()).size(), TEXT_BUFFER_SIZE - 1);
	CHECK_EQ(FormatW(L"%s", wideNeedsExactPath.c_str()).size(), TEXT_BUFFER_SIZE);

	// A short text still goes through the same path.
	CHECK_EQ(Format("%d-%s", 7, "seven"), std::string("7-seven"));
}

static void TestFormatFuzz()
{
	// Repeated formatting of varied sizes must not crash or lose delimiters.
	for (int i = 0; i < 256; ++i)
	{
		const std::string value((std::size_t)(i % 64), (char)('a' + (i % 26)));
		const std::string result = Format("[%s:%d]", value.c_str(), i);
		CHECK_EQ(result.front(), '[');
		CHECK_EQ(result.back(), ']');
	}

	std::string appended;
	for (int i = 0; i < 100; ++i)
		AppendFormat(appended, "%d,", i);
	CHECK_EQ(appended.back(), ',');
}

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

static void TestTransferDestroyedTrigger()
{
	// The engine types are not needed: the helper is a template, and the fake
	// trigger has the members it reads.
	struct FakeType { int kind; };
	struct FakeTrigger { FakeType* Type; };
	struct FakeData
	{
		int DestroyedFrame = -1;
		FakeType* Type = nullptr;
		int ExecutedCount = 0;
	};

	TriggerRuntimeStore<FakeTrigger*, FakeData> store(8);
	FakeType type{ 7 };
	FakeTrigger trigger{ &type };

	// A null trigger is the case that crashed the hook. It must change nothing:
	// no entry is created and nothing is added to the destroyed list.
	TransferDestroyedTrigger(store, (FakeTrigger*)nullptr, 500);
	CHECK_EQ(store.Count(), (size_t)0);
	CHECK_EQ(store.Destroyed().size(), (size_t)0);

	// Null keys never reach the map: Get hands out a harmless default,
	// Find reports untracked and Take refuses without changing its output.
	CHECK_EQ(store.Get(nullptr).ExecutedCount, 0);
	CHECK_EQ(store.Find(nullptr) == nullptr, true);
	FakeData untouched{};
	untouched.ExecutedCount = 7;
	CHECK_EQ(store.Take(nullptr, untouched), false);
	CHECK_EQ(untouched.ExecutedCount, 7);

	// A tracked trigger moves its data, gets the frame and its type, and leaves
	// no live entry behind.
	store.Get(&trigger).ExecutedCount = 3;
	TransferDestroyedTrigger(store, &trigger, 500);
	CHECK_EQ(store.Count(), (size_t)0);
	CHECK_EQ(store.Destroyed().size(), (size_t)1);
	CHECK_EQ(store.Destroyed()[0].ExecutedCount, 3);
	CHECK_EQ(store.Destroyed()[0].DestroyedFrame, 500);
	CHECK_EQ(store.Destroyed()[0].Type, &type);

	// An untracked trigger is fine too: the data starts from the defaults.
	FakeTrigger untracked{ &type };
	TransferDestroyedTrigger(store, &untracked, 900);
	CHECK_EQ(store.Destroyed().size(), (size_t)2);
	CHECK_EQ(store.Destroyed()[1].ExecutedCount, 0);
	CHECK_EQ(store.Destroyed()[1].DestroyedFrame, 900);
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

// --- Display list index guard ---------------------------------------------

static void TestCanDisplayNullGuard()
{
	// A missing field name never matches, even with no presets configured.
	ObjectInfoDisplay::DisplayLists.clear();
	CHECK_EQ(ObjectInfoDisplay::CanDisplay(nullptr), false);
	CHECK_EQ(ObjectInfoDisplay::CanDisplay(nullptr, "id"), false);
}

static void TestDisplayListIndexGuard()
{
	// An out-of-range index does not read past the end of the list.
	ObjectInfoDisplay::DisplayLists = { { "a" }, { "b" } };
	ObjectInfoDisplay::DisplayListIndex = 5;
	CHECK_EQ(ObjectInfoDisplay::GetList(), (std::vector<std::string>{ "a" }));

	ObjectInfoDisplay::DisplayListIndex = -1;
	CHECK_EQ(ObjectInfoDisplay::GetList(), (std::vector<std::string>{ "a" }));

	// In-range index still selects its preset.
	ObjectInfoDisplay::DisplayListIndex = 1;
	CHECK_EQ(ObjectInfoDisplay::GetList(), (std::vector<std::string>{ "b" }));

	// No presets: the empty sentinel list is returned.
	ObjectInfoDisplay::DisplayLists.clear();
	CHECK_EQ(ObjectInfoDisplay::GetList(), (std::vector<std::string>{ "NONEALL" }));
}

// --- AI trigger names and owner rule --------------------------------------

static void TestAiTriggerConditionText()
{
	CHECK_EQ(FormatAiTriggerCondition("Enemy Owns", ">", 5, "GAPOWR", false), std::string("Enemy Owns >5 [GAPOWR]"));
	CHECK_EQ(FormatAiTriggerCondition("Enemy Owns", ">", 5, nullptr, true), std::string("Enemy Owns >5"));
	CHECK_EQ(FormatAiTriggerCondition("Pool", "=", 0, nullptr, false), std::string("Pool"));
	// Edge cases: missing names and operators do not crash, and a zero
	// comparator with hasComparator false prints only the condition name.
	CHECK_EQ(FormatAiTriggerCondition(nullptr, nullptr, 0, nullptr, false), std::string());
	CHECK_EQ(FormatAiTriggerCondition("Pool", nullptr, 3, nullptr, true), std::string("Pool 3"));
	CHECK_EQ(FormatAiTriggerCondition(nullptr, ">", 5, "GAPOWR", false), std::string(" >5 [GAPOWR]"));
}

static void TestAiTriggerDebugOutput()
{
	// Golden text for the AI trigger condition column.
	CHECK_EQ(std::string(AiConditionInfoFor(-1).name), std::string("Pool"));
	CHECK_EQ(std::string(AiConditionInfoFor(0).name), std::string("Enemy Owns"));
	CHECK_EQ(std::string(AiConditionInfoFor(1).name), std::string("Owner Owns"));
	CHECK_EQ(std::string(AiConditionInfoFor(2).name), std::string("Enemy Y.Pwr"));
	CHECK_EQ(std::string(AiConditionInfoFor(3).name), std::string("Enemy R.Pwr"));
	CHECK_EQ(std::string(AiConditionInfoFor(4).name), std::string("Enemy Cash>"));
	CHECK_EQ(std::string(AiConditionInfoFor(5).name), std::string("Iron Charged"));
	CHECK_EQ(std::string(AiConditionInfoFor(6).name), std::string("Chrono Charged"));
	CHECK_EQ(std::string(AiConditionInfoFor(7).name), std::string("Neutral Owns"));
}

static void TestGameVersion()
{
	CHECK_EQ(IsSupportedGameTimestamp(0x3BDF544Eu), true);
	CHECK_EQ(IsSupportedGameTimestamp(0u), false);
}

static void TestAiTriggerRules()
{
	// Every condition has its panel name, and a pool condition is -1.
	CHECK_EQ(std::string(AiConditionInfoFor(-1).name), std::string("Pool"));
	CHECK_EQ(std::string(AiConditionInfoFor(0).name), std::string("Enemy Owns"));
	CHECK_EQ(std::string(AiConditionInfoFor(1).name), std::string("Owner Owns"));
	CHECK_EQ(std::string(AiConditionInfoFor(2).name), std::string("Enemy Y.Pwr"));
	CHECK_EQ(std::string(AiConditionInfoFor(3).name), std::string("Enemy R.Pwr"));
	CHECK_EQ(std::string(AiConditionInfoFor(4).name), std::string("Enemy Cash>"));
	CHECK_EQ(std::string(AiConditionInfoFor(5).name), std::string("Iron Charged"));
	CHECK_EQ(std::string(AiConditionInfoFor(6).name), std::string("Chrono Charged"));
	CHECK_EQ(std::string(AiConditionInfoFor(7).name), std::string("Neutral Owns"));
	CHECK_EQ(std::string(AiConditionInfoFor(8).name), std::string("Unknown"));

	CHECK_EQ(std::string(AiHouseScopeName(0)), std::string("Any AI"));
	CHECK_EQ(std::string(AiHouseScopeName(1)), std::string("Single"));
	CHECK_EQ(std::string(AiHouseScopeName(2)), std::string("Any of Side"));
	CHECK_EQ(std::string(AiHouseScopeName(3)), std::string("Unknown"));

	// The comparator signs follow the game order, from Less to NotEqual.
	CHECK_EQ(std::string(AiComparatorOperator(0)), std::string("<"));
	CHECK_EQ(std::string(AiComparatorOperator(1)), std::string("<="));
	CHECK_EQ(std::string(AiComparatorOperator(2)), std::string("="));
	CHECK_EQ(std::string(AiComparatorOperator(3)), std::string(">="));
	CHECK_EQ(std::string(AiComparatorOperator(4)), std::string(">"));
	CHECK_EQ(std::string(AiComparatorOperator(5)), std::string("!="));
	CHECK_EQ(std::string(AiComparatorOperator(6)), std::string("?"));

	// Each condition reads one house: the enemy, the house itself, a neutral
	// house, or none at all. A value the panel does not know is Unknown.
	CHECK_EQ(AiConditionInfoFor(-1).target == AiConditionTarget::None, true);
	CHECK_EQ(AiConditionInfoFor(0).target == AiConditionTarget::Enemy, true);
	CHECK_EQ(AiConditionInfoFor(1).target == AiConditionTarget::Self, true);
	CHECK_EQ(AiConditionInfoFor(2).target == AiConditionTarget::Enemy, true);
	CHECK_EQ(AiConditionInfoFor(3).target == AiConditionTarget::Enemy, true);
	CHECK_EQ(AiConditionInfoFor(4).target == AiConditionTarget::Enemy, true);
	CHECK_EQ(AiConditionInfoFor(5).target == AiConditionTarget::Self, true);
	CHECK_EQ(AiConditionInfoFor(6).target == AiConditionTarget::Self, true);
	CHECK_EQ(AiConditionInfoFor(7).target == AiConditionTarget::Neutral, true);
	CHECK_EQ(AiConditionInfoFor(8).target == AiConditionTarget::Unknown, true);

	// A house is alive while it exists and is not defeated.
	CHECK_EQ(AiHouseIsAlive({ .present = true }), true);
	CHECK_EQ(AiHouseIsAlive({ .present = true, .defeated = true }), false);

	// The AI panel lists a house that exists, is not defeated and has no human
	// player.
	CHECK_EQ(AiHouseIsListed({}), false);
	CHECK_EQ(AiHouseIsListed({ .present = true }), true);
	CHECK_EQ(AiHouseIsListed({ .present = true, .defeated = true }), false);
	CHECK_EQ(AiHouseIsListed({ .present = true, .humanControlled = true }), false);

	// The cheap gate rejects a missing house, the house itself and a defeated
	// house before any engine call.
	CHECK_EQ(AiHouseWorthChecking({}), false);
	CHECK_EQ(AiHouseWorthChecking({ .present = true }), true);
	CHECK_EQ(AiHouseWorthChecking({ .present = true, .defeated = true }), false);
	CHECK_EQ(AiHouseWorthChecking({ .present = true, .sameHouse = true }), false);

	// An enemy candidate is another house that is alive, not an observer, not
	// passive and not an ally.
	const AiHouseFacts enemy{ .present = true };
	CHECK_EQ(AiHouseIsEnemyCandidate(enemy), true);
	CHECK_EQ(AiHouseIsEnemyCandidate({ .present = true, .observer = true }), false);
	CHECK_EQ(AiHouseIsEnemyCandidate({ .present = true, .multiplayPassive = true }), false);
	CHECK_EQ(AiHouseIsEnemyCandidate({ .present = true, .allied = true }), false);

	// A neutral house is a passive house that is still alive.
	CHECK_EQ(AiHouseIsCivilian({ .present = true, .multiplayPassive = true }), true);
	CHECK_EQ(AiHouseIsCivilian({ .present = true, .defeated = true, .multiplayPassive = true }), false);
	CHECK_EQ(AiHouseIsCivilian({ .present = true }), false);

	// The cache of the list is valid for the same house and the same number of
	// houses. A house that leaves the game shrinks the list, so the same index
	// no longer means the same house and the cache must be rebuilt.
	CHECK_EQ(AiTriggerCacheIsValid(1, 4, 1, 4), true);
	CHECK_EQ(AiTriggerCacheIsValid(1, 4, 2, 4), false);
	CHECK_EQ(AiTriggerCacheIsValid(1, 4, 1, 3), false);
	// The empty state fits no selection, so the first call rebuilds.
	CHECK_EQ(AiTriggerCacheIsValid(AiTriggerCacheEmpty, -1, 0, 3), false);

	// Pages of the list: an empty list still has one page, and a page number is
	// held inside the range.
	CHECK_EQ(AiPageCount(0, 30), 1);
	CHECK_EQ(AiPageCount(1, 30), 1);
	CHECK_EQ(AiPageCount(30, 30), 1);
	CHECK_EQ(AiPageCount(31, 30), 2);
	CHECK_EQ(AiPageCount(60, 30), 2);
	CHECK_EQ(AiPageCount(10, 0), 1);

	CHECK_EQ(AiLastPage(0, 30), 0);
	CHECK_EQ(AiLastPage(31, 30), 1);

	CHECK_EQ(AiClampPage(5, 10, 30), 0);
	// A panel row counts inside its page; the list counts from the top. A click
	// on the first row of page 2 must reach trigger 30, not trigger 0.
	CHECK_EQ(PanelRowIndex(0, 30, 0, 70), 0);
	CHECK_EQ(PanelRowIndex(1, 30, 0, 70), 30);
	CHECK_EQ(PanelRowIndex(2, 30, 5, 70), 65);

	// No row under the mouse, and a row past the end of the list, both give -1.
	CHECK_EQ(PanelRowIndex(1, 30, -1, 70), -1);
	CHECK_EQ(PanelRowIndex(2, 30, 20, 70), -1);

	// Both page buttons and both hotkeys follow one rule: the page moves on or
	// back, and a step off either end wraps to the other end.
	CHECK_EQ(AiPageAfterStep(0, true, 70, 30), 1);
	CHECK_EQ(AiPageAfterStep(2, true, 70, 30), 0);
	CHECK_EQ(AiPageAfterStep(2, false, 70, 30), 1);
	CHECK_EQ(AiPageAfterStep(0, false, 70, 30), 2);
	CHECK_EQ(AiPageAfterStep(0, true, 10, 30), 0); // one page only

	// The house button starts every picked house at the first page, even when
	// the new list still has the page the old one was on.
	CHECK_EQ(AiPageAfterHouseChange(AiHouseChange::Picked, 2, 70, 30), 0);
	CHECK_EQ(AiPageAfterHouseChange(AiHouseChange::Picked, 2, 0, 30), 0);

	// A house that leaves the game keeps the page, held inside the new list,
	// even though no frame has drawn it yet.
	CHECK_EQ(AiPageAfterHouseChange(AiHouseChange::LeftGame, 2, 10, 30), 0);
	CHECK_EQ(AiPageAfterHouseChange(AiHouseChange::LeftGame, 2, 70, 30), 2);
	CHECK_EQ(AiClampPage(1, 61, 30), 1);
	CHECK_EQ(AiClampPage(-1, 61, 30), 0);

	// The house button walks the list and then starts again at all houses.
	CHECK_EQ(AiNextHouse(-1, 3), 0);
	CHECK_EQ(AiNextHouse(0, 3), 1);
	CHECK_EQ(AiNextHouse(2, 3), -1);
	CHECK_EQ(AiNextHouse(0, 0), -1);

	// A click on the status column toggles the trigger; the rest shows its text.
	CHECK_EQ(AiClickOnStatusColumn(105, 100, 15), true);
	CHECK_EQ(AiClickOnStatusColumn(115, 100, 15), false);

	// Weight steps: one, ten with Ctrl, a tenth with Shift, held in range.
	CHECK_EQ(AiWeightAfterStep(5.0, true, false, false, 0.0, 10.0), 6.0);
	CHECK_EQ(AiWeightAfterStep(5.0, false, false, false, 0.0, 10.0), 4.0);
	CHECK_EQ(AiWeightAfterStep(5.0, true, true, false, 0.0, 100.0), 15.0);
	// Shift moves by a tenth: a small step down reaches the floor, a small step
	// up over the top is held. Integer results keep the check exact.
	CHECK_EQ(AiWeightAfterStep(0.05, false, false, true, 0.0, 10.0), 0.0);
	CHECK_EQ(AiWeightAfterStep(9.95, true, false, true, 0.0, 10.0), 10.0);
	CHECK_EQ(AiWeightAfterStep(9.5, true, false, false, 0.0, 10.0), 10.0);
	CHECK_EQ(AiWeightAfterStep(0.5, false, false, false, 0.0, 10.0), 0.0);

	// Side index 0 means all sides and has no entry in the list.
	CHECK_EQ(AiSideArrayIndex(0, 3), -1);
	CHECK_EQ(AiSideArrayIndex(-2, 3), -1);
	CHECK_EQ(AiSideArrayIndex(1, 3), 0);
	CHECK_EQ(AiSideArrayIndex(3, 3), 2);
	CHECK_EQ(AiSideArrayIndex(4, 3), -1);

	// Index -1 means every house: one match is enough and the walk stops there.
	// One index needs that house. An index past the end keeps no trigger and
	// asks about no house.
	int asked = 0;
	auto matchesSecond = [&](int house) { ++asked; return house == 1; };
	auto matchesNone = [&](int) { ++asked; return false; };

	CHECK_EQ(AiTriggerBelongsToHouseList(-1, 3, matchesSecond), true);
	CHECK_EQ(asked, 2);

	asked = 0;
	CHECK_EQ(AiTriggerBelongsToHouseList(-1, 3, matchesNone), false);
	CHECK_EQ(asked, 3);
	CHECK_EQ(AiTriggerBelongsToHouseList(-1, 0, matchesNone), false);

	CHECK_EQ(AiTriggerBelongsToHouseList(1, 3, matchesSecond), true);
	CHECK_EQ(AiTriggerBelongsToHouseList(0, 3, matchesSecond), false);

	asked = 0;
	CHECK_EQ(AiTriggerBelongsToHouseList(5, 3, matchesNone), false);
	CHECK_EQ(asked, 0);

	// Any AI matches every house. Single follows the house type match.
	CHECK_EQ(AiTriggerMatchesHouse(0, false, 3, 1), true);
	CHECK_EQ(AiTriggerMatchesHouse(1, true, 0, 1), true);
	CHECK_EQ(AiTriggerMatchesHouse(1, false, 0, 1), false);

	// Side 0 means any side; otherwise the side index is one higher than the
	// house's side index.
	CHECK_EQ(AiTriggerMatchesHouse(2, false, 0, 0), true);
	CHECK_EQ(AiTriggerMatchesHouse(2, false, 2, 1), true);
	CHECK_EQ(AiTriggerMatchesHouse(2, false, 2, 0), false);

	// The panel's own filters: a disabled trigger, a zero or negative weight,
	// a global trigger under an ignore-globals scenario, a skirmish-only
	// trigger in a campaign, and a base-defense trigger without base defense
	// all fail. The default facts pass.
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0 }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .isEnabled = false, .weightCurrent = 1.0 }), false);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 0.0 }), false);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = -1.0 }), false);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isGlobal = true, .ignoreGlobalAITriggers = true }), false);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isGlobal = true, .ignoreGlobalAITriggers = false }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .nonCampaignMode = true, .isForSkirmish = false }), false);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .nonCampaignMode = true, .isForSkirmish = true }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .nonCampaignMode = false, .isForSkirmish = false }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isBaseDefense = true, .baseDefenseTeamCount = 0, .minimumBaseDefenseTeamCount = 1 }), false);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isBaseDefense = true, .baseDefenseTeamCount = 1, .minimumBaseDefenseTeamCount = 1 }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isBaseDefense = true, .baseDefenseTeamCount = 0, .minimumBaseDefenseTeamCount = 0 }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isBaseDefense = false, .baseDefenseTeamCount = 0 }), true);

	// Edge cases of the filters: a NaN-like tiny positive weight passes, a
	// global trigger is fine when globals are not ignored, a non-campaign
	// trigger that is not skirmish-only fails only in non-campaign mode, and
	// base defense uses a strict less-than comparison.
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 0.0001, .isBaseDefense = true, .baseDefenseTeamCount = 0, .minimumBaseDefenseTeamCount = 1 }), false);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isGlobal = false, .ignoreGlobalAITriggers = true }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .nonCampaignMode = false, .isForSkirmish = false }), true);
	CHECK_EQ(AiTriggerPassesFilters({ .weightCurrent = 1.0, .isBaseDefense = true, .baseDefenseTeamCount = -1, .minimumBaseDefenseTeamCount = 0 }), false);

	// Weight steps edge cases: Ctrl wins over Shift, and a step that lands
	// exactly on a bound stays there.
	CHECK_EQ(AiWeightAfterStep(5.0, true, true, true, 0.0, 10.0), 10.0);
	CHECK_EQ(AiWeightAfterStep(10.0, true, false, false, 0.0, 10.0), 10.0);
	CHECK_EQ(AiWeightAfterStep(0.0, false, false, false, 0.0, 10.0), 0.0);

	// Side index and house scope edge cases.
	CHECK_EQ(AiSideArrayIndex(1, 0), -1);
	CHECK_EQ(AiSideArrayIndex(0, 0), -1);
	CHECK_EQ(AiTriggerMatchesHouse(0, false, 0, 0), true);
	CHECK_EQ(AiTriggerMatchesHouse(1, false, 0, 0), false);
	CHECK_EQ(AiTriggerMatchesHouse(2, false, 1, 0), true);
	CHECK_EQ(AiTriggerMatchesHouse(3, false, 0, 0), true);

	// Condition name and target for out-of-range values.
	CHECK_EQ(std::string(AiConditionInfoFor(-2).name), std::string("Unknown"));
	CHECK_EQ(AiConditionInfoFor(-2).target == AiConditionTarget::Unknown, true);
	CHECK_EQ(std::string(AiHouseScopeName(-1)), std::string("Unknown"));
	CHECK_EQ(std::string(AiComparatorOperator(100)), std::string("?"));
}

// --- Sanitizer probe ------------------------------------------------------

#ifdef __SANITIZE_ADDRESS__
// Writes one element past a four element buffer on purpose. The AddressSanitizer
// job runs this with --asan-probe and expects a report and a non-zero exit, so
// the job proves the sanitizer stops a real error. The probe is compiled out of
// every other build.
static int RunAsanProbe()
{
	int* pBuffer = new int[4];
	volatile int* pWrite = pBuffer;

	// One write one element past the end. AddressSanitizer reports it as a
	// heap-buffer-overflow and stops the process here.
	pWrite[4] = 7;

	delete[] pBuffer;
	return 0;
}
#endif

// --- Entry point ----------------------------------------------------------

int main()
{
#ifdef __SANITIZE_ADDRESS__
	// The parameters are read from the CRT globals, so the plain build has no
	// unused parameters to warn about.
	if (__argc > 1 && std::strcmp(__argv[1], "--asan-probe") == 0)
		return RunAsanProbe();
#endif

	try
	{
	TestIsUsableString();
	TestDisplayValues();
	TestCanDisplay();
	TestPresetParsing();
	TestRgb565();
	TestSearchFilter();
	TestAppendFormat();
	TestTriggerPage();
	TestTriggerRowText();
	TestTriggerRuntimeStore();
	TestLongText();
	TestFormatFuzz();
	TestTransferDestroyedTrigger();
	TestTriggerTextSort();
	TestGameVersion();
	TestAiTriggerConditionText();
	TestAiTriggerDebugOutput();
	TestAiTriggerRules();
	TestCanDisplayNullGuard();
	TestDisplayListIndexGuard();
	}
	catch (...)
	{
		std::printf("Unhandled exception\n");
		return 1;
	}

	std::printf("%d checks, %d failures\n", gChecks, gFailures);
	return gFailures == 0 ? 0 : 1;
}
