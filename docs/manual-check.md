# Manual check in the game

Use this list before a release. The automated tests cover the text and the
sorting rules. The engine still needs a run in the game.

Copy this file for each run, or tick the boxes in place. Put one run in one
copy.

Names in this list are the labels the panel and `Readme.md` use. Check them
against the code: `src/TriggerDebug.cpp` draws the buttons and `src/Common.h`
declares the hotkey commands.

## Run

| Item | Value |
|---|---|
| Date | |
| Build (Debug or Release) | |
| Map and game mode | |
| Tester | |

## Setup

- [ ] Build the DLL and copy it into the game folder.
- [ ] Set the hotkeys in the game's keyboard options (see the table in
      `Readme.md`).
- [ ] Keep `debug.log` open in a second window.

## Panel basics

- [ ] **Trigger Debug Mode** opens the panel. Press it again: the panel closes.
- [ ] The panel sits where `[TriggerDebugPosition]` in `objectinfo.ini` says.
      A negative `X` counts from the right edge, a negative `Y` from the bottom.
- [ ] The first button row reads: `Page Up`, `Page Down`, `Details`,
      `Sort: <key>`, `Search`, `Enable Timer-modified`.
- [ ] The second button row reads: `Run`, `Enable`, `Disable`, `Destroy`,
      `Set Timer`. `Run` is selected when the panel opens, and the selected
      button is red.
- [ ] The trigger rows start under the two button rows.
- [ ] The ID and the name of each row match the trigger list of the map editor.

## Rows

- [ ] A plain row reads `<ID> (<Name>)`. An expired row starts with
      `<Expired> `.
- [ ] A live enabled row is green, a disabled row is gray and an expired row
      is red.
- [ ] A disabled trigger has no `Conditions:` part.
- [ ] A trigger with no tracked events has no `Conditions:` part.
- [ ] `Sort: Frame Left` puts the trigger with the least frames left first.

## Detailed mode

- [ ] The **Details** button turns detailed rows on. It is red while detailed
      mode is on. Press it again: the rows go back to plain text.
- [ ] A detailed row adds only the fields that have a value: `Frame Left(s)`,
      `Last Executed Frame(s)`, `Execute Count`, `Expired Frame(s)` and
      `Conditions`. A trigger that never ran has no `Execute Count`.
- [ ] The seconds in brackets equal the frame count divided by 15.
- [ ] `Set Timer` on a trigger adds `(Modified)` after `Frame Left(s)`.
- [ ] An expired detailed row shows `Last Executed Frame(s)`, `Execute Count`
      and `Expired Frame(s)`.
- [ ] A trigger with more than 32 conditions shows at most 32 marks.
- [ ] The marks print the last condition first, as `kind[@]` when the event
      occurred and `kind[  ]` when it did not.
- [ ] A long row text stays on one line. It does not cover the row below.

## Actions

- [ ] A click on a mode button selects that mode. The button turns red.
- [ ] `Enable` then a click on a row: the trigger is enabled, and its condition
      marks appear.
- [ ] `Disable` then a click on a row: the trigger is disabled, and its
      condition marks go away.
- [ ] `Run` then a click on a row: the trigger runs one time and
      `Execute Count` goes up.
- [ ] `Run` then a click on an expired row: the trigger runs once more and is
      expired again. The game does not crash.
- [ ] `Destroy` then a click on a row: the row changes to `<Expired>`.
- [ ] `Set Timer` opens the edit box. Type a frame count and take the focus
      away: the new value shows on the row.
- [ ] A click on a panel button or a row does not reach the game: no unit is
      selected and the camera does not move.
- [ ] A click on empty space in the panel does nothing in the panel. The game
      still gets that click, as it does without the panel.

## Paging

- [ ] The `Page Up` and `Page Down` buttons move one page at a time.
- [ ] The **Trigger Debug Page Up** and **Trigger Debug Page Down** hotkeys do
      the same.
- [ ] The last page shows only the rows that exist. No empty rows.
- [ ] Change the screen height. The page size changes with it, and the rows fill
      the new height.
- [ ] When the list gets shorter, the panel does not stay on a page that is gone.

## Sorting and search

- [ ] The `Sort` button cycles `Raw`, `ID`, `Name`, `Frame Left`,
      `Last Executed` and `Expired`, then starts again at `Raw`.
- [ ] `Sort: ID` and `Sort: Name` both give one alphabetical list.
- [ ] `alpha`, `Bravo` and `Charlie` appear in this order, whatever the case.
- [ ] Two triggers with the same text keep a stable order between rebuilds.
- [ ] `Search` opens the edit box. Only the rows that contain the typed text
      stay.
- [ ] Clear the edit box: all rows come back.
- [ ] `Enable Timer-modified` enables every trigger whose timer was changed
      with `Set Timer` and sets each timer back to the changed value. A message
      says so.

## Runtime data

- [ ] Start a new game, then open the panel. No row shows data from the
      previous game.
- [ ] Destroy a trigger, from the panel or by a script. The row becomes
      `<Expired>` and the game does not crash.
- [ ] Leave the panel open for about five minutes with many triggers. No crash,
      no growing memory in Task Manager, no input lag.

## AI trigger panel

- [ ] The **AI Trigger Debug Mode** hotkey opens the panel. Press it again:
      the panel closes.
- [ ] A click on the house name in the header switches to the next house. The
      name and the rows below change with it. The last house goes back to
      `< All AI Houses >`.
- [ ] Pick another house on page 2 of a list with more than one page: the new
      list starts at page 1.
- [ ] A selected house leaves the game (it is defeated during play): the panel
      goes back to `< All AI Houses >`, keeps the page it was on, and stays
      inside the new list when that list is shorter.
- [ ] A click on `Page Down` moves one page down. On the last page it goes back
      to page 1.
- [ ] A click on `Page Up` moves one page up. On page 1 it goes to the last
      page.
- [ ] The counter reads `Page <n>/<total>`. The total matches the pages the
      list has, and the rows drawn match the page number.

## Log

- [ ] **Dump Trigger Info** writes every trigger to `debug.log`.
- [ ] **Log Trigger Execute** writes one line per executed trigger, with the
      frame and the name.

## Result

| Item | Value |
|---|---|
| Failed items | |
| `debug.log` saved | yes / no |
| Notes | |
