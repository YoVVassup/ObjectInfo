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

### Code Quality
- **Trigger Debug list rebuilt on safe data** — `TriggerListEntry` (was `ComparableTrigger`) holds the engine's trigger pointer plus a copy of a destroyed trigger's data. It no longer stores a pointer to an element of a list, so a later `push_back` cannot leave it dangling. The two staging vectors `SortedTriggerArray` and `SortedDestroyedTriggers` are gone. One list is now built and filtered in one pass, which removes two full copies of the trigger data per rebuild.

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
