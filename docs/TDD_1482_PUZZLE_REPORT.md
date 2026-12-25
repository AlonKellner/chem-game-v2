# Stage 1482: a puzzle's report at its close, and the puzzle's own journal

**Why**: Playtest's puzzle sittings, items 6 and 7, and Stage 1435's "What follows" ("A report a puzzle at close. One journal
a puzzle, replayable alone"). An agent playing puzzles one after another cannot tell what it did in one puzzle from what it did
in the next. A person finishing a puzzle is told only "Solved".

## The report (GAME_SPEC §13.7 "A puzzle's report")

- **When**: a puzzle closes once a visit (from the lab its row, or next/previous, places to the next lab of another
  experiment). It closes in one of two ways:
  - `solved`: at the first frame in this visit at which every one of its bench's goals is met. This is the solve Stage 1180
    keeps as progress, and a puzzle solved before is reported again.
  - `left`: another experiment's lab is placed while this one was not solved in this visit. That is a choice from the list,
    next or previous (Stage 1435) or the author mode. A reset, an undo or a rollback (Stage 188) is the same puzzle, and no
    close.
- **What it holds** (`lab::PuzzleReport`, ui.hpp):
  - the puzzle's id, its number and title, and how it closed (`solved` / `left`)
  - `solved`: whether progress has it solved, now or before
  - each of the bench's goals (the game's), in slot order: its name, met or not, and each term's reading at the close.
    The reading is worded as the goal's slot paints it ("now 18 mL"; a colour, a label in words). A goal whose vessel holds
    nothing to read says "-".
  - the time on the bench in two clocks:
    - `bench_s`: the lab's clock run while it was shown, every reset's lab added in. The screen adds each frame's rise of the
      lab's clock, and a placing starts the count again from the new lab's clock.
    - `screen_s`: the player's, the screen's clock while it was shown.
  - from the puzzle's journal (below): `steps`, its procedure's entries (like ones in a row kept as one, as a lab report
    counts them: a hand's pour is one step, not a command a frame); `refused`, those refused; and `undos`. An undo is a
    command whose verb is an undo's: `restore` (the undo key, Stage 34) now, and Stage 1436's own when it lands. Each is -1
    where the screen does not record. The game (Godot) and the text player always record.
  - Counted over every visit of this session, so a puzzle left and come back to adds up. Not saved: a resumed game starts its
    counts again.
- **Where it shows**:
  - The screen: a card over the bench, `puzzle-report`. Its value is the report in words (`puzzle_report_text`):
    "Solved: 1. Three liquids, three cups. Goals: acid in cup A met (now 20 mL); ... On the bench 2:05 of the lab's time (0:41
    yours); 5 steps, none refused, no undo." There is a button `puzzle-report:close`. The card stands on the wall at the
    left, beside the puzzle's card (Stage 1171) and clear of it, and is hidden under a left-side panel and under the list. It
    takes only the presses on it, and those are recorded, so a screen replay closes it too. It is not modal: a modal card
    would swallow the presses that walks and Stage 1171's summary card make after a solve. A `left` report shows over the
    bench just opened, so it is read before the new puzzle's goals. Opening another bench lets go of the last card, unless
    that opening is what left a puzzle.
  - Said aloud once (`take_spoken`, "Report: ..."). So the text player, which tells what was said as news, gives it on the
    line that closed the puzzle. `read` reads the card while it stands.
  - `Ui::puzzle_reports()`: each one closed since the screen opened, oldest first.
  - `chem_tool play --report OUT` (chem-play-report/1) gains `"puzzles": [...]`, a report an object
    (`puzzle_report_json`), so Playtest's harness reads each puzzle of a sequence apart.

## The puzzle's own journal

One journal, as now (Stage 186), and no second writer. **Each lab placed names the puzzle it is the bench of**: the
journal's `open` record gains `"puzzle": "<id>"`, on a choice, a reset or a rollback alike. The free bench and an
experiment have none. Each record belongs to the `open` before it, so every record carries its puzzle by position. This is
the general mechanism: no flag on each of thousands of pointer records, and no special path.

- `Journal::opened(lab, why, puzzle = {})`: the screen passes the shown puzzle's id when it places the lab (`Held::place`,
  where it already tells the journal). The journal keeps it as the scope of what follows. Each `ProcedureEntry` gains
  `puzzle`, taken from that scope.
- `Journal::procedure_of(puzzle)`: every entry done in it, all visits, never cleared by a reset (the report's counts). The
  procedure since the last placing (`procedure()`, the lab report's) is as it was, and its entries are this lab's puzzle's,
  so a lab report on a puzzle reads only that puzzle's steps.
- `lab::journal_of(journal_text, puzzle)` (journal.hpp): the header, then each run of records from an `open` naming the
  puzzle to the next `open` that does not. It begins at an `open` with its lab's save, so it **replays alone**
  (`Replay::verify`). A screen replay of it has the `screen` record written after each open. `Ui::puzzle_journal(id)` gives
  it from the screen's journal ("" where none is recorded).
- `chem_tool play --journal OUT` stays the whole sitting's. `chem_tool journal-of FILE PUZZLE` (a later stage, if Playtest
  asks) prints one puzzle's.

## What saves

- chem-journal/1: `open` may hold `puzzle` (a string, optional). The schema gains the key (`schema_tables.cpp`, then
  `data/schema/chem-journal-record.json` written again). Older journals have none, read as no puzzle.
- chem-play-report/1: `puzzles` (optional).
- Nothing else: neither chem-progress/1 nor chem-screen/1 (a resume shows no card and starts the counts again), and no
  digest or save of a lab.

## Stacking

None. The close on "left" is any lab placed by a choice (`begin(..., "choose")`), and 1435's next and previous open through
`open_experiment`, so they are covered once both land. Nothing here reads `in_order` or `reached`. The merge with 1435 meets
in `follow()`'s solve block (ui_reports.cpp), where both add a line after `done.insert`. That merge is small and is made by
whichever lands second.

## Tests (`native/tests/game/test_puzzle_report.cpp`, failing first; at a person's pace: the hand glides 0.5 s to each name)

1. A solve closes the puzzle: one report, `solved`, each goal met with a reading, `bench_s` at least the 120 s the solve waits,
   five steps, none refused, no undo. The card's value names the title, "Solved" and the goals. It is said once as "Report:".
   The hand presses `puzzle-report:close` and the card goes.
2. Left unsolved for another puzzle by the list: `left`, not solved, a goal not met, its steps; a refused command counts as
   refused, the undo key's restore as an undo. The card stands over the new puzzle's bench.
3. The puzzle's journal: two puzzles played in one recorded sitting. Each `puzzle_journal` opens only at its own bench, holds
   none of the other's commands and replays alone (`Replay::verify`). The whole journal names both. The procedure (the lab
   report's) names only the shown puzzle.
4. By text (`TextPlayer`): the line that solves says the report as news; `read` reads the card.

## Risks

- **The procedure's scope**: `procedure_of` keeps every entry of the session. It is bounded as the procedure is (like entries
  merged), and a long sitting of many puzzles grows it slowly. The cap and its notice, if needed, are NOTEBOOK_MOST's.
- **Records**: no lab digest moves. Recorded journals of puzzles (sessions' records, `make sessions`) gain the `puzzle` key on
  their `open` lines, so a byte-compared journal golden of a puzzle would move. Grep `bench/` for `"r":"open"` with a puzzle's
  bench before the ask. When this design was written, no file in `bench/` held a journal's `open` record.
- **The undo's verb list** must follow Stage 1436 (Ctrl+Z any action) when it lands: one constant beside the procedure's
  wording, not a second count.
- **The card's place**: x 136 to 684, y 76 to 416, on the wall. A walk that presses something drawn there while a card
  stands (a tall stand at 2x) would press the card. Walks after a solve should close it first; the hand player's walks
  are run on main after the land.
- **SM1**: the card appears at once (as the spoilt card does). It is a card, not the bench, so the smoothness invariant's
  bench rows are untouched.
- **A resumed puzzle**: a resume (or a model chosen) places its lab without `open_experiment`, so the journal's first
  `open` lacks the puzzle until the next reset or choice, and no visit begins. Fixed in the build if a test shows it.
- **Text players and scripts**: a solve now says the report as news. A script that reads its next line's output for an
  exact string may need its expected text widened.

**Records**: none moves.
