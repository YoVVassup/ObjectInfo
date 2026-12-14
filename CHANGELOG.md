# Changelog

All notable changes to the ObjectInfo project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/).

## [Unreleased]

## [0.1.0.0] - 2026-12-14

### Added
- **Unit test project** — `tests/ObjectInfoTests.vcxproj` checks `CanDisplay`, the INI preset parser, the trigger search filter and `RGB8882RGB565`. The engine-free helpers moved to `src/DisplayList.h` and `src/TriggerSearch.h`. Built with the solution and run in CI.
- **Log Trigger Execute command** — new hotkey command that toggles logging of every executed trigger (frame, ID and name) to `debug.log`. Ported from Handama's commit `9f9cdbe`.

### Changed
- **Common.h and ObjectInfo.cpp split into smaller modules** — `Common.h` now includes `OverlayConstants.h`, `DrawingUtils.h`, `CommandClasses.h` and `DisplayTemplates.h`; the object info overlay moved to `ObjectInfoOverlay.cpp`.
- **Copy-protection bypass removed from the repository** — `src/CopyProtection.cpp` is gone. Debug-only hooks now go into `src/LocalDebugHooks.cpp`, which is ignored by git and compiled only in Debug when the file exists. A clean clone builds without it.
- **Trigger Debug sort by ID and by name ignores case** — mixed-case IDs now form one alphabetical list. Texts that differ only in case fall back to the plain character order, so the order stays stable between rebuilds.

### Bug Fixes
- **AI trigger condition names followed the game** — condition 0 is now "Enemy Owns" and condition 1 is "Owner Owns", matching the ModEnc/AITriggerTypes order; the target house for each condition is unchanged.
- **Null-safety guards in the overlay and trigger list** — `TriggerDebug.cpp` skips destroyed triggers without a type, `DisplayTemplates.h` returns early when the type is null, and `ObjectInfoOverlay.cpp` returns early when the building type is null.
- **Display list index guard** — `ObjectInfoDisplay::GetList` clamps an out-of-range index to the first preset.
- **YRpp submodule updated** — the submodule now points at `8ed2735` (Update PlanningTokenClass.h). That header renamed `ScrollClass::unknown_byte_554A` to `IsMouseDown` at the same offset `0x555A`, so `src/TriggerDebug.cpp` uses the new name in `ScrollClass_MouseUpdate_SkipMouseLongPress`. The build stays warning-free.
- **An INI key of spaces looked like a real key** — the string check counted a value of spaces as text, so a blank entry in the INI reached the string table and showed nothing. `IsUsableString` in `src/StringRules.h` now answers `false` for a value that holds only spaces. Spaces around a real key are trimmed in `LoadStringOrDefault`, so the key reaches the string table without them.
- **Missing team units counted every unit** — the team check compared two type IDs with `==`. An ID is a `char` array in the engine, so that compared addresses and was always false: the count never went down and the panel listed every unit of the team as missing. `SameId` in `src/DisplayValues.h` compares the text now.
- **Building power was cut, not rounded** — `power *= health / strength` with an `int` power threw away the fraction, so a damaged building showed less power than it had. `PowerAtHealth` in `src/DisplayValues.h` rounds and keeps the full power when the strength is missing or the health is above it.
- **Long text is no longer cut in silence** — `AppendFormat` and `Format` wrote the text into a buffer of 4096 bytes, so a longer row lost its tail without a word. A short text now takes one pass through a stack buffer; a longer text is measured and written whole into the string. `Message`, the tooltip text and the `MISSING:` label use the same path, and `FormatW` is the wide twin. The only fixed buffer left is `TEXT_BUFFER_SIZE` in `src/TextFormat.h` for the INI presets, and a preset that fills it writes a warning to the log. `TestLongText` covers 5000 characters through the narrow and the wide entry points, and both sides of the 4095/4096 boundary.
- **AI page buttons and their hotkeys acted differently** — the Page Up button stopped on page 1 while its hotkey went to the last page, and the Page Down button left the clamp to the draw while its hotkey wrapped. Both buttons and both hotkeys now share one rule, `AiPageAfterStep` in `src/AITriggerListFilter.h`. Page 1 goes to the last page, the last page goes back to page 1, and a one-page list stays on it.
- **AI panel clicked the wrong trigger on later pages** — `AITriggerDebugHoveredRow` counts rows inside the drawn page, but the lookup indexed the whole filtered list, so on page 2 and up a click or the weight keys reached a trigger from the first page. Both panels now keep the row of the page, next to the click rectangles, and turn it into a list index in one place: `PanelRowIndex` in `src/TriggerPaging.h`. It rejects a row of -1 before the page is added and a row past the end, so neither panel can read the wrong trigger again. The tests cover rows of pages 0, 1 and 2, a row of -1 and a row past the end.
- **Trigger data leak on destroy** — `TriggerClass_Destroy` now moves the runtime data out and then erases the `TriggerExtMap` entry. A leftover key pointed to freed memory and grew the map without limit. Expired triggers are capped at 1024 entries.
- **Trigger Debug page size stuck** — `PageTriggerCount` is now recomputed every frame from the screen height instead of shrinking once and staying small. `CurrentPage` is clamped when the list shrinks. `Logic_Init` resets the page size.
- **Crash on buildings without an owner** — the `power` and `money` fields now check `Owner` before reading `PowerOutput`, `PowerDrain` and `Available_Money()`.
- **Empty preset showed nothing** — an empty entry in `[ObjectInfoDisplayLists]` now shows all fields, as the README and the INI comments state.
- **Sort by ID and by name compared addresses** — `Name` and `ID` are `char` arrays, so the old accessors returned `char*` and the sort compared memory addresses instead of text. Both keys now compare the strings, so the order is alphabetical.
- **Crash risk when an untracked trigger was destroyed** — `TriggerClass_Destroy` called `TriggerExtMap.erase` with `end()` when the trigger had no entry yet. Erasing `end()` is undefined behaviour and trips the debug iterator checks. The entry is now erased only when it exists.
- **Condition state bounded to the event mask width** — a trigger with a longer event chain wrote past the condition array. `TRIGGER_CONDITIONS_MAX` and `TriggerConditionCount` in `src/TriggerRowText.h` cap the tracked state at 32 entries, the width of the mask the engine passes to `RegisterEvent`.
- **AI page stayed past the end after a house change** — the page number was clamped only when the panel drew, so a house that left the game left the stored page out of range until the next frame. The house button now starts every picked house at the first page, and `RefreshAfterHouseChange` clamps at once when the selected house leaves the game, so the page stays inside the shorter list. Both rules live in `AiPageAfterHouseChange` in `src/AITriggerListFilter.h`, and the tests fail when either rule is dropped.
- **AI trigger list kept a stale cache when a house left the game** — the cache was keyed by the selected house index only. A house that was defeated left the AI house list, and the same index then meant another house while the old list stayed on screen. The cache now also keeps the number of houses, and `AiTriggerCacheIsValid` in `src/AITriggerListFilter.h` asks for a rebuild when that number changes.
- **AI house index past the end showed every trigger** — when the selected house index was no longer in the AI house list, the AI trigger panel kept every trigger on screen. The selection now shows no trigger, and `AiTriggerBelongsToHouseList` asks about no house in that case.
- **Dropped trigger conditions left no trace** — a trigger with more than 32 conditions lost the extra ones in silence: the panel showed 32 marks and nothing said why. `TriggerClass_RegisterEvent_Clear` now writes a warning to the game log when the chain is longer than `TRIGGER_CONDITIONS_MAX`, one time per trigger type. The line has the trigger ID, the name, the full count and the cap.
- **Null checks in the trigger hooks** — `TriggerClass_Destroy`, `TriggerClass_RegisterEvent_Clear` and `TriggerClass_RegisterEvent_Record` now return before they touch the trigger when the pointer is null. The move of a destroyed trigger's data lives in `TransferDestroyedTrigger` in `src/TriggerRuntimeStore.h`, so `TestTransferDestroyedTrigger` covers the null trigger and the untracked trigger without the game. `Clear` also checks `Type` before it reads `FirstEvent`.
- **Drawing the list added entries to the trigger map** — the row code read the runtime data with `TriggerExtMap[...]`, and `operator[]` inserts. Every drawn trigger left an entry it never earned. The read now uses `find` and falls back to the default values when the trigger is untracked.

### Code Quality
- **The string check has a test** — `GeneralUtils::IsValidString` was the last rule of the project that needed the game headers to run. The rule is now `IsUsableString` in `src/StringRules.h`, a header without YRpp, and `LoadStringOrDefault` calls it. The one-line `IsValidString` wrapper is gone, so the rule has a single name. The tests cover a null pointer, an empty string, a value of spaces only, the engine's `none` and `<none>` in mixed case, a real key, a real key with spaces around it, and the trimmed form of that key.
- **One rule for type IDs** — `AITriggerDebug.cpp` was the last place that compared a house ID with a hand-written `strcmp`. It now uses `SameId` too, so no file in `src/` calls `strcmp` on an ID. The tests also compare an engine ID array with a plain `const char*`, the mix the house header uses.
- **No warnings from the project code left** — `ObjectInfo.cpp` called the deprecated `CoordsToClient(CoordStruct*, Point2D*)` with the address of the `CoordStruct` that `GetCoords()` returns by value. That gave `C4996` for the deprecated call and `C4238` for a temporary used as an lvalue. The panel now calls the overload that takes the coords by reference and returns the client point, so both warnings are gone. The build compiles with `_CRT_SECURE_NO_WARNINGS` now, so the 40 `C4996` warnings from `YRpp/Wstring.h` are gone. That switch covers only the CRT "unsafe function" deprecations: a `[[deprecated]]` call such as the old `CoordsToClient` still stops the build with a warning. `ObjectInfo.vcxproj` also puts `YRpp` on the external include path with `ExternalWarningLevel` set to `TurnOffAllWarnings`, which removed the 125 `C4458` and 5 `C4201` warnings of those headers. These two codes still appear in the project's own files, so the switch hides the engine headers only. The build now has no warnings at all.
- **AI panel click rules are testable** — the choices of `HandleAITriggerDebugClick` and the weight keys live in engine-free headers: `AiNextHouse`, `AiPageAfterStep`, `AiPageAfterHouseChange` and `AiClickOnStatusColumn` in `src/AITriggerListFilter.h`, and `AiWeightAfterStep` in `src/AITriggerRules.h`. Tests cover the walk over the houses, both page buttons with their wrap, the page after a house change, the status column edge, and the weight steps with Ctrl and Shift.
- **Trigger Debug list rebuilt on safe data** — `TriggerListEntry` (was `ComparableTrigger`) holds the engine's trigger pointer plus a copy of a destroyed trigger's data. It no longer stores a pointer to an element of a list, so a later `push_back` cannot leave it dangling. The two staging vectors `SortedTriggerArray` and `SortedDestroyedTriggers` are gone. One list is now built and filtered in one pass, which removes two full copies of the trigger data per rebuild.
- **Trigger runtime data in one store** — `TriggerRuntimeStore` in `src/TriggerRuntimeStore.h` replaces the `TriggerExtMap` map and the `DestroyedTriggers` list with one object that owns both and keeps the expired cap. The header has no YRpp dependency, so `TestTriggerRuntimeStore` now covers entry creation, taking the data on destroy without an `end()` erase, the cap and `Clear`.
- **Trigger row text built from plain values** — `src/TriggerRowText.h` now builds the whole text of one row: ID and name, frames left, last executed frame, execute count, condition marks and expired fields. `TriggerDebug` fills a `TriggerRow` and calls `BuildTriggerRowText`, so the string logic is out of the draw loop. The header has no YRpp dependency, so `TestTriggerRowText` covers a live row, a detailed row, a disabled row, an untracked row and an expired row. The unused `FRAMES_TO_SECONDS` macro is replaced by `FramesToSeconds` in the same header.
- **AI Trigger Debug hover state has a name per button** — `AITriggerDebugHoveredIndex` mixed a row index with the codes `-1` to `-3` and `-100`. It is now the row of the page, `-1` for no row, and an `AITriggerButton` value for Page Up, Page Down and the house button, the same shape the Trigger Debug panel uses. `PanelRowIndex` in `src/TriggerPaging.h` turns the row into a list index for both panels.
- **Trigger Debug hover state has a name per button** — `HoveredTriggerIndex` mixed a row index with the codes `-1` to `-6` and `-100`. It is now the row of the page, `-1` for no row, and a `TriggerButton` value for the button under the mouse. The hover hook and the click hook read the same enum, so a button cannot answer with the wrong action.
- **AI trigger names and house rules out of the draw code** — `src/AITriggerRules.h` holds the condition, owner scope and comparator names, the owner rule and the house rules. It declares its own copy of the game enums; `MirroredAiEnumsAgree` in `AITriggerDebug.cpp` compares all 18 values at build time, so a change in YRpp stops the build. `AiConditionInfoFor` returns the panel name and the target house in one switch. `AiHouseFacts` keeps the engine reads out of the decisions: `AiHouseIsAlive`, `AiHouseIsListed`, `AiHouseIsEnemyCandidate` and `AiHouseIsCivilian` decide which houses the list and the lookups accept, and `AiHouseWorthChecking` lets a defeated or allied house leave the loop before `IsAlliedWith` runs. `AiSideArrayIndex` keeps the side lookup out of `GetSideName`. The page numbers live in `src/AITriggerListFilter.h`: `AiPageCount`, `AiLastPage` and `AiClampPage` replaced the same division written three times in the page buttons and the page header.
- **Trigger Debug paging in one helper** — `GetTriggerPage` in `src/TriggerPaging.h` clamps `CurrentPage`, works out the last page, the rows of the page and the last-page flag. The draw loop takes its bounds from that result instead of computing them again. The header has no YRpp dependency, so `TestTriggerPage` covers both clamps, an empty list, a short page and an exact multiple of the page size.

### Performance
- **Detailed trigger rows no longer allocate per frame** — the condition list is collected in a stack array instead of a `std::vector` per row, `AppendFormat` writes each field into the row string through a stack buffer instead of building a temporary string, and the row text and its wide copy are reused between rows. The visible text is the same.

### Testing & CI
- **AddressSanitizer job** — a third CI job builds Debug with `/fsanitize=address` and runs the tests under it, so memory errors fail the build instead of waiting for a crash in the game. The step takes the runtime DLL from the toolset MSBuild reports, so the runtime always matches the compiler that built the exe.
- **Sanitizer job proves it stops a real error** — a green test run alone did not show that AddressSanitizer works. `ObjectInfoTests.exe --asan-probe` now writes one element past a four element heap buffer on purpose, as the only error in that run. The code exists only when `__SANITIZE_ADDRESS__` is set, so every other build skips it. A new CI step runs the probe and expects two things: a non-zero exit code and an `AddressSanitizer` report in the log. The job fails if the probe passes or prints no report.
- **Engine-free tests for the newer helpers** — the test project now covers `AppendFormat` (`src/TextFormat.h`), the paging rules (`src/TriggerPaging.h`), the trigger runtime store (`src/TriggerRuntimeStore.h`) and the AI trigger filters (`src/AITriggerRules.h`): 285 checks. Each helper sits in a header without the engine so the tests can include it.

### Changed
- **AI trigger filters follow the game modes** — a trigger with `IsForSkirmish = 0` now fails in every non-campaign mode (skirmish, LAN and Internet), not only in skirmish. The filter fact was renamed from `skirmishMode` to `nonCampaignMode` to match that rule.
- **Base defense filter uses the rules minimum** — instead of asking whether the house has any base defense team, the panel reads `MinimumAIDefensiveTeams` for the house's AI difficulty (`HouseClass::AIDifficulty`, whose order is hard -> easy like the rules list) and compares the house's `BaseDefenseTeamCount` to it. The detailed view now prints the team count and that minimum.
- **Detailed view names the filter result** — clicking a trigger prints whether its engine-free filters pass or fail, with the weight, global, skirmish and base-defense reasons.

### Tests
- Engine-free AI trigger filter tests now cover the non-campaign rule and a minimum base defense count of zero. Test count: 842 checks, 0 failures.
- Expanded AI trigger edge-case tests (filters, weight steps, side index, house scope, condition text).
Added clang-tidy static analysis step and fixed its warning.

### Added
- **TriggerRuntimeStore tolerance** — null keys are never stored, and `Erase`/`Remove`, `EraseIf`/`Prune` let stale entries be removed when a trigger is destroyed outside the hooks.
- **Null-safety guards** — `DisplayTemplates.h` and `ObjectInfoOverlay.cpp` now guard nullable pointers.

### Fixed
- **Audit fixes** — restored game version check in `DllMain` and guarded null `ParentCountry` in `AITriggerDebug.cpp`.

### Changed
- **Compatibility stance** — ObjectInfo may load together with Ares/Phobos/Kratos; hook address conflicts are documented and should be resolved technically, not by forbidding joint use.

## [0.0.4.1] - 2026-12-12

### Added
- **Parent house display** — AI Trigger Debug house navigation shows `ParentCountry` when it differs from the house ID (`< HouseID [Side] (PlainName) -> ParentCountry >`).

### Changed
- **Code audit fixes** — replaced a double call in `LoadStringUnlessMissing` with a local variable; replaced `static_cast` with `abstract_cast` plus a null-check in `footFields`/`buildingFields`; cached `DSurface` dimensions outside the per-techno loop in the DrawOnTop hook; increased the append format buffer from `0x100` to `0x400` via `APPEND_BUFFER_SIZE`; added `#include <cstring>` for `strcmp`.
- **Documentation** — fixed `AITriggerDebugPosition` X value (`-420` → `-780`); updated the house name button description to mention the parent country.

### Version
- Bumped to 0.0.4.1 (`version.h`, `ObjectInfo.rc`, Readme badge).

## [0.0.4.0] - 2026-09-02

### Safety & Stability
- Replaced global static `char[]` buffers with local buffers in `Log()`, `Format()`, and `Message()` to prevent buffer overflows
- `Format()` now returns `std::string` instead of a raw pointer to a global buffer
- `SearchPattern` changed from fixed `wchar_t[0x200]` to `std::wstring`
- `displayBuffer` in the object info overlay changed from fixed `char[0x800]` to `std::string`
- Added null-pointer checks throughout `ObjectInfo.cpp` and `TriggerDebug.cpp`

### Bug Fixes
- Fixed crash on button click in Trigger Debug — `PressLeftMouseButton` hook now returns 0 when nothing is hovered instead of always intercepting all left clicks game-wide
- Fixed Trigger Debug header position — buttons now draw BEFORE entries, not after
- Fixed `GetSideName()` to read side names dynamically from `SideClass::Array` instead of hardcoded Allied/Soviet/Yuri values
- Fixed AI trigger side filtering for custom houses with `ParentCountry` — now uses `HouseTypeClass::SideIndex` (0-based) with correct offset conversion from `AITriggerTypeClass::SideIndex` (1-based, 0=All)
- House navigation now displays the side name for each house

### Performance
- AI Trigger Debug panel now caches filtered triggers (`sFilteredTriggers`), reducing per-click cost from O(N) to O(1)
- Cache is invalidated only on house selection change

### Code Quality
- Merged duplicate `match_wchar_patterns` / `match_wchar_patternsExt` into a single `match_trigger_patterns<Item>` template
- Extracted `DrawTextButton()` helper to eliminate repeated button-drawing boilerplate
- Replaced 14+ magic numbers with named constants (`TEXT_LINE_HEIGHT`, `COLOR_TRIGGER_*`, `FRAMES_TO_SECONDS`, `FACTORY_PROGRESS_MAX`, `AI_TRIGGER_FIRE_IMMEDIATELY_WEIGHT`, `AI_TRIGGER_LOW_WEIGHT_RATIO`)
- Refactored AI Trigger column header rendering to use a data-driven loop
- Added comprehensive English comments and documentation to all source files

## [0.0.3.0] - 2026-08-27

### Added
- AI Trigger Debug Mode panel with per-house filtering
- Weight adjustment via Numpad +/- (Ctrl x10, Shift /10)
- Marquee scrolling for long trigger names and conditions
- `DrawTextOutline()` for readable overlay text on any background

### Changed
- Migrated from vendored YRpp headers to Phobos-developers/YRpp git submodule
- Removed ~600K lines of bundled YRpp documentation

## [0.0.2.0] - 2026-04-18

### Added
- Radio link display for linked units

### Fixed
- Data accuracy issue regarding EXP output ([PR #1](../../pull/1) by 九千天华)

## [0.0.1.0] - 2025-05-14

### Added
- Trigger Debug Mode with interactive UI
- Trigger sorting (by ID, name, time left, last executed, destroyed)
- Detailed trigger view with condition states and execution counts
- Destroyed trigger tracking via `TriggerVariant`
- Trigger search with `!pattern!` exclude syntax
- Ability to run expired triggers
- Trigger dump to debug.log

## [0.0.0.1] - 2024-11-20

### Added
- Initial release
- Object info overlay with configurable field presets
- Basic display fields (ID, HP, owner, location, veterancy, etc.)
