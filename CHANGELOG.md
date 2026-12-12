# Changelog

All notable changes to the ObjectInfo project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/).

## [0.0.4.1] - 2026-12-12

### Added
- **Unit test project** — `tests/ObjectInfoTests.vcxproj` checks `CanDisplay`, the INI preset parser, the trigger search filter and `RGB8882RGB565`. The engine-free helpers moved to `src/DisplayList.h` and `src/TriggerSearch.h`. Built with the solution and run in CI.
- **Log Trigger Execute command** — new hotkey command that toggles logging of every executed trigger (frame, ID and name) to `debug.log`. Ported from Handama's commit `9f9cdbe`.

### Changed
- **Copy-protection bypass removed from the repository** — `src/CopyProtection.cpp` is gone. Debug-only hooks now go into `src/LocalDebugHooks.cpp`, which is ignored by git and compiled only in Debug when the file exists. A clean clone builds without it.
- **Trigger Debug sort by ID and by name ignores case** — mixed-case IDs now form one alphabetical list. Texts that differ only in case fall back to the plain character order, so the order stays stable between rebuilds.

### Bug Fixes
- **Trigger data leak on destroy** — `TriggerClass_Destroy` now moves the runtime data out and then erases the `TriggerExtMap` entry. A leftover key pointed to freed memory and grew the map without limit. Expired triggers are capped at 1024 entries.
- **Trigger Debug page size stuck** — `PageTriggerCount` is now recomputed every frame from the screen height instead of shrinking once and staying small. `CurrentPage` is clamped when the list shrinks. `Logic_Init` resets the page size.
- **Crash on buildings without an owner** — the `power` and `money` fields now check `Owner` before reading `PowerOutput`, `PowerDrain` and `Available_Money()`.
- **Empty preset showed nothing** — an empty entry in `[ObjectInfoDisplayLists]` now shows all fields, as the README and the INI comments state.
- **Sort by ID and by name compared addresses** — `Name` and `ID` are `char` arrays, so the old accessors returned `char*` and the sort compared memory addresses instead of text. Both keys now compare the strings, so the order is alphabetical.
- **Crash risk when an untracked trigger was destroyed** — `TriggerClass_Destroy` called `TriggerExtMap.erase` with `end()` when the trigger had no entry yet. Erasing `end()` is undefined behaviour and trips the debug iterator checks. The entry is now erased only when it exists.
- **Condition state bounded to the event mask width** — a trigger with a longer event chain wrote past the condition array. `TRIGGER_CONDITIONS_MAX` and `TriggerConditionCount` in `src/TriggerRowText.h` cap the tracked state at 32 entries, the width of the mask the engine passes to `RegisterEvent`.
- **Dropped trigger conditions left no trace** — a trigger with more than 32 conditions lost the extra ones in silence: the panel showed 32 marks and nothing said why. `TriggerClass_RegisterEvent_Clear` now writes a warning to the game log when the chain is longer than `TRIGGER_CONDITIONS_MAX`, one time per trigger type. The line has the trigger ID, the name, the full count and the cap.
- **Null checks in the trigger hooks** — `TriggerClass_Destroy`, `TriggerClass_RegisterEvent_Clear` and `TriggerClass_RegisterEvent_Record` now return before they touch the trigger when the pointer is null. The move of a destroyed trigger's data lives in `TransferDestroyedTrigger` in `src/TriggerRuntimeStore.h`, so `TestTransferDestroyedTrigger` covers the null trigger and the untracked trigger without the game. `Clear` also checks `Type` before it reads `FirstEvent`.
- **Drawing the list added entries to the trigger map** — the row code read the runtime data with `TriggerExtMap[...]`, and `operator[]` inserts. Every drawn trigger left an entry it never earned. The read now uses `find` and falls back to the default values when the trigger is untracked.

### Code Quality
- **Trigger Debug list rebuilt on safe data** — `TriggerListEntry` (was `ComparableTrigger`) holds the engine's trigger pointer plus a copy of a destroyed trigger's data. It no longer stores a pointer to an element of a list, so a later `push_back` cannot leave it dangling. The two staging vectors `SortedTriggerArray` and `SortedDestroyedTriggers` are gone. One list is now built and filtered in one pass, which removes two full copies of the trigger data per rebuild.
- **Trigger runtime data in one store** — `TriggerRuntimeStore` in `src/TriggerRuntimeStore.h` replaces the `TriggerExtMap` map and the `DestroyedTriggers` list with one object that owns both and keeps the expired cap. The header has no YRpp dependency, so `TestTriggerRuntimeStore` now covers entry creation, taking the data on destroy without an `end()` erase, the cap and `Clear`.
- **Trigger row text built from plain values** — `src/TriggerRowText.h` now builds the whole text of one row: ID and name, frames left, last executed frame, execute count, condition marks and expired fields. `TriggerDebug` fills a `TriggerRow` and calls `BuildTriggerRowText`, so the string logic is out of the draw loop. The header has no YRpp dependency, so `TestTriggerRowText` covers a live row, a detailed row, a disabled row, an untracked row and an expired row. The unused `FRAMES_TO_SECONDS` macro is replaced by `FramesToSeconds` in the same header.
- **AI trigger names and owner rule out of the draw code** — `src/AITriggerRules.h` now holds the condition, owner scope and comparator names and the owner rule of an AI trigger. The header has no YRpp dependency and declares its own enums with the values of the game ones; `AITriggerDebug.cpp` asserts those values at build time, so a change in YRpp stops the build. `TestAiTriggerRules` covers every name, each unknown value and the owner rule for all three scopes. `AiConditionInfoFor` returns the panel name and the target house of a condition in one switch, so the deciding part of `IsConditionMetForHouse` stays out of the engine. The test checks the name and the target of each of the nine conditions, and that an unknown value has neither. The same header now holds the house filter of the AI list: `AiHouseSelectionFor` says whether the list is built for all houses, one house or none, and `AiTriggerBelongsToHouseList` asks the caller about one house at a time, so the cache loop keeps only the engine call. The test covers all three selections, the early stop of the first match and that a selection past the end asks about no house.
- **Trigger Debug paging in one helper** — `GetTriggerPage` in `src/TriggerPaging.h` clamps `CurrentPage`, works out the last page, the rows of the page and the last-page flag. The draw loop takes its bounds from that result instead of computing them again. The header has no YRpp dependency, so `TestTriggerPage` covers both clamps, an empty list, a short page and an exact multiple of the page size.

### Performance
- **Detailed trigger rows no longer allocate per frame** — the condition list is collected in a stack array instead of a `std::vector` per row, `AppendFormat` writes each field into the row string through a stack buffer instead of building a temporary string, and the row text and its wide copy are reused between rows. The visible text is the same.

### Testing & CI
- **AddressSanitizer job** — a third CI job builds Debug with `/fsanitize=address` and runs the tests under it, so memory errors fail the build instead of waiting for a crash in the game. The step takes the runtime DLL from the toolset MSBuild reports, so the runtime always matches the compiler that built the exe.
- **Sanitizer job proves it stops a real error** — a green test run alone did not show that AddressSanitizer works. `ObjectInfoTests.exe --asan-probe` now writes one element past a four element heap buffer on purpose, as the only error in that run. The code exists only when `__SANITIZE_ADDRESS__` is set, so every other build skips it. A new CI step runs the probe and expects two things: a non-zero exit code and an `AddressSanitizer` report in the log. The job fails if the probe passes or prints no report.
- **Engine-free tests for the newer helpers** — the test project now covers `AppendFormat` (`src/TextFormat.h`), the paging rules (`src/TriggerPaging.h`) and the trigger runtime store (`src/TriggerRuntimeStore.h`): 177 checks. Each helper sits in a header without the engine so the tests can include it.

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
