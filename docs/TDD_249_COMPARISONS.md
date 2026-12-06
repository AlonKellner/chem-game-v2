# TDD 249: Comparisons (Stage 249)

The roadmap's T-COM-5 (R-COM-5, R-EXP-5; `docs/roadmap/COMMUNITY.md`), GAME_SPEC §13.16, §18 D25. The user's words
(2026-12-06): "side-by-side replays and comparisons". The plan approved that day: two runs' notebook plots overlaid,
their readings at the same moment, the step where they part (the procedure's edit distance).

## 1. What was there

- **The replay library** (Stage 243): a level played in a journal a row, read from the journal's lines; each level's
  chapters (each step of the procedure, `procedure_steps`) at the frame they begin.
- **The visual replay** (Stage 200) and its seeking from saves (Stage 202, D2): a journal's screen played again, exact.
- **`procedure_distance`** (Stage 222, kept in 231): the edit distance between two runs' steps, and the steps missed and
  added.
- **The notebook's plot** (Stage 55): a y paired with the x written at its moment, or the last before it.
- **Cheap copies of a lab** (Stage 188).

## 2. What this stage adds

| Piece | Where |
|---|---|
| A level of a journal read by playing it: from the checkpoint before it, a budget a call; its steps, its notebook where it was left, its lab as each step begins, at its end and as its clock runs (at most 128, thinned) | `lab/compare.hpp`, `src/compare.cpp`: `RunReading` (`work`, `moments`, `at_ticks`, `at_step`, `notebook`, `words`) |
| D25, held to a replay from the start | `moments_hold` |
| The labels of two notebooks | `compared_labels` |
| The steps aligned as rows; where they part | `procedure.hpp`: `StepRow`, `procedure_alignment`, `procedure_parting`; `procedure_distance` now from the alignment (the same results) |
| The notebook plot's pairing, pure | `notebook.hpp`: `plot_pairs`, `note_celsius`; the panel's `plot_points` through it |
| A level's chapters in its summary | `ReplayLevel::chapters_from`, `chapters_to` |
| The comparison in the library's place | `src/ui_compare.cpp`; the rows' "compare" (`library:compare:N`); locate ids `compare:back`, `compare:watch:a\|b`, `compare:row:N`, `compare:page:next\|previous`, `compare:x`, `compare:y`, `compare:clock` |
| The C API | `cg_ui_take_compare_asked`, `cg_ui_open_comparison` |
| The Godot host | `open_comparison_asked`: the two journals read and given the screen with the catalogue, each frame |

## 3. Decisions

- **Before T-COM-4.** The plan had T-COM-5 after the side-by-side replays. Those need a second optical pass, and two
  peers' stages (233, 244) were changing the pass and the draw path. Comparisons need neither: they are drawn as an
  overlay, from labs read off screen. Told to the peers.
- **Read by playing, once.** A run's notebook and its readings are its lab's, which only a replay gives (a journal
  holds commands, not readings). Each run is played once from the checkpoint before its level (Stage 202's seek by
  saves) to where the level was left, about 12 ms of the machine's time a frame, and what the comparison shows is read
  from copies kept as it played. A moment chosen later is a lookup, not another replay.
- **What is kept.** The lab as each step begins (before its command) and where the level was left, for the moment of
  a row; and a moment each second of the clock it moves, for the slider. Past 128 of those, every other one is let
  go and the rest are kept half as often, so a long run stays at most 128 (an hour's run: about one every 32 s). A
  moment of the clock is the frame where the clock had moved a second since the last kept, not the exact second: the
  slider says each run's clock as it stood.
- **The moment on the clock** is each run as it was the last time its clock stood at it or before. A rollback goes
  back: what it undid is not the run as kept. A run that ended before the moment shows its end, its clock said.
- **The moment as a row begins** is each run with its steps before that row done: each its own clock. This compares
  "after the same steps", which the clock cannot do when one player was slower.
- **Steps are the library's chapters**, the level begun not counted: a step's frame is known, so its moment can be
  kept as the replay passes it. A reset within a level does not begin them again (the run as played).
- **The alignment walks the distance's table back** as `procedure_distance` always did: the same step, else one for
  another, else one of B's alone, else one of A's. `procedure_distance` is now counted from those rows; Stage 222's
  tests hold it the same.
- **Readings are the run's own** (`reading`): by instruments where its rules say so. The comparison shows nothing
  the run's player could not have read.
- **Any two rows**: the same level or not, the player's own or others'. Two different levels align by their step
  words like any other pair.
- **D25**, claimed with the stage (0a, 1f, 55, cd and 69's numbers checked: 247 and 248 are theirs).

## 4. Invariant D25

A run read for a comparison is its journal's. Each moment it kept is the lab a replay played straight from the
journal's start to that moment's frame holds (its digest and its clock). The moments are in the order played, and each
step's moment is at the frame its chapter begins (`lab_tests.compare`: the dilution played twice, one with a step of
its own, each read from the checkpoint before its level, its copies thinned). Self-test: a moment given another's lab,
its clock moved by a tick, a step's moment a frame late, and two moments out of order are each found.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | GAME_SPEC §13.16, D25 | done |
| 2 | `lab/compare.hpp`, the alignment, `plot_pairs` | done |
| 3 | The comparison (`ui_compare.cpp`), the library's "compare", the C API | done |
| 4 | The Godot host: the two journals read and given | done |
| 5 | Tests: `lab_tests.compare` (4 cases: the alignment and the plot's pairing; each run read and D25; D25's self-test; the comparison at a person's pace), GUT `test_two_replays_of_a_friends_folder_are_compared` | done |
| 6 | The user plays it | signed off 2026-12-06 ("Approved, land 249 and proceed") |

## Open

- Readings are of the labels either notebook holds. A quantity neither wrote down is not offered; the report's
  quantity picker (Stage 240) could add one.
- The plot overlays the notebooks only. A quantity's curve over the clock from the kept moments (any quantity, not
  only what was written down) would need more moments kept.
- A run is read again each time a comparison opens; nothing is cached between them.
