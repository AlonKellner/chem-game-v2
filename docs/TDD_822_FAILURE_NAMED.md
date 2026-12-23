# Stage 822: an invariant's failure named in the export and the log, with what replays it

The Inbox, 2026-12-22, urgent, for the user ("Why doesn't the debug export include the invariant that failed with info
about it? It's basic stuff"). No behaviour of the lab changes and no record moves: what a lab keeps when it stops is not
state, and an export or a log is made only when asked.

## Why

The user hit an invariant failure testing Stage 716 (triiodide). The debug export they made
(`saves/lab-1797974611963.json`) held the lab's save after the failure and the tutorial's card, "an invariant failed
(the readout names it)". Nothing named the invariant, its step, or what it was about, and Godot's log said nothing.
Sep could not reproduce it: the save is the state after, and the hand's gesture in flight was not in it.

## What

| Part | What |
|---|---|
| The lab keeps it | `Lab::Impl::stop` (every place the lab stops on an invariant: the step's catalogue checks, WP1–WP3, the controls' G1; the shadow's D32 by `keep_failure`) keeps the failure: `invariant` (its id, the check's text's first word), `name` (GAME_SPEC §18's words, from `catalogue_names.inc`), `message` (the readout's), `violation` (the check's own text: what it measured and what it allowed), `step`, `ticks`, `from_ticks` (the clock as the failing step began), `seconds`, and where the text names them `cell`, `cell_name`, `vessel` (the check's own, else the one whose cell or wall ring that cell is) and `species`. `Lab::failure()` gives it as JSON, "" while the lab runs. |
| The export holds it | The resume point (`chem-resume/1`: the debug panel's export and the host's `resume.json`) gains `failure`, where the lab stopped: the above, and `journal` (the screen's journal from the open or checkpoint before its last 200 records: every command, run and hand's input with the lab's clock), and `before` (the lab's save as the failing step began, replayed from that journal by `Replay::run_to`: it loads and fails on its next step). Where the step's start cannot be reached (a command whose own steps failed), `before_command` is the lab as that command began, and `before_why` says so. |
| The log names it | `cg_ui_failure` (the C API); the Godot host writes it once to Godot's log (`push_error`, `user://logs/`): "ChemLab: the lab stopped on an invariant: {...}". |
| The names | `tools/catalogue_names.py` makes `catalogue_names.inc` (`generated/lab_include/`) from GAME_SPEC §18's table as the lab builds (159 ids; L1 and L2, each two rows, joined), writing it only when it changes. A checked-in copy went stale when main gained an invariant while 822 was queued (Watch, 2026-12-23), and would again with any two stages that add invariants in one train. |

## Checks

- `test_failure_named.cpp` (lab_tests): a state corrupted, the lab stops; `Lab::failure` names the invariant, its name,
  step, clock and vessel; the screen's export holds it, and its schema checks; the export's `before` loads and fails
  on its next step with the same invariant; its `journal` replays to the same failure.
- `smoke.c` (the C API): a lab that runs names no failure.
- ctest `catalogue_names_self_test`.

## Findings

- The screen's journal is the replay: the Godot host records every session (Stage 200, `.part` until the player keeps
  it), so the journal's last records are in memory when the export is made. A failing run is journaled up to the
  step that failed, then `fail`: a replay reaches where that step began, and the next step fails there (the test).
- The check's own text is what carries "measured against allowed" (each check says it in its words: "changed from X
  to Y quanta", "is not above 0 K"); the export keeps it whole as `violation`, beside the catalogue's name.
- A journal record's keys are written in order, so `"r"` is not a record's first key: the tail is found by the kind
  anywhere in its line.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The lab keeps the failure; `Lab::failure` | done |
| 2 | The export: `failure`, `journal`, `before` (`Replay::run_to`) | done |
| 3 | The C API and the host's log | done |
| 4 | Tests | done |
| 5 | Docs, sign-off (the inbox), land PRIORITY=1 | |
