# TDD 240: The report, the results and the goals authored (Stage 240)

The roadmap's T-ED-4, its last part (`docs/roadmap/EDITOR.md` §2.2 "Text panels edit ... the report and results";
R-ED-2, R-ED-3); GAME_SPEC §13.11 The report, the results and the goals, §18 D21 (D20 is Stage 236's: the ids are
claimed with the stage numbers since 2026-12-06). After Stage 237 (the tutorial's texts and "test").

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was. Added: the tutorial
panel's "report" and "results" tabs, the quantity picker, the goals written by the outbox's editor in the author
mode, and the report's values at the last test.

## 1. What was there (the survey, 2026-12-06)

- **The report** (`report` in `chem-tutorial/1`, Stage 54; 157 questions in 72 tutorials): a number asked (`label`,
  `unit`, `truth`, `tolerance`, `relative`, `why`, `predict`; `answer` and `ideal` in 22 and 20 of them) or a choice
  (`choices`, each a `label` and a `truth` that holds above 0; `single`; 39 of them). A truth is an expression
  (`notebook.hpp`'s `evaluate`: numbers, operators, log10/ln/sqrt and quantities named `item.what` or
  `item.what.measure`, the same names as `conditions.hpp`'s `Quantity`); 78 truths are a single quantity, 162
  expressions of them (163 `.mol`, 50 `.g`, and 2-part names: `condensed_ml`, `plunger_ml`, `ph`, `celsius`, ...).
- **The results** (`results`, Stage 41; 66 lines): a `label`, a `quantity` (`item`, `what`, `measure`) or an `item`
  and `species`, and `show` (start, least, most, now, g, purity, gas_share, crystals).
- **The quantities of an item** are chosen in steps by the part editor (Stage 26: `kinds_of`, `quantities_of_kind`,
  `materials_of`, `measures_of`): its kinds with something in them, a kind's quantities, a material's measures.
- **Goals** (§13.5): the bench's (`goals`: `id`, `name`, `slot`, `terms`), locked in play; the player's made by the
  outbox's editor ("+ goal", `edit_goal`, its commit the `goal` command, its removal `ungoal`). Only `lab.json` has
  game goals. The author mode folds only items into the file.
- **"Test"** (237) runs `lab::verify` without its golden record, so the report's values at the run's end are not kept.

## 2. The user's choices (2026-12-06)

| Question | Chosen |
|---|---|
| How goals are authored | The outbox's own "+ goal" editor, in the author mode, writes the bench's goals (locked for the player once kept) |
| Which parts of a question | A number (label, unit, truth picked then typed, tolerance absolute or relative, why, asked before the run) and a choice (its choices, each a label and a truth). The notebook `answer` and the `ideal` later |
| Where a truth's value is shown | At the last test's end (its strict run), with the tolerance's warning; before a test "test to see its value" |
| The results lines | Authored too: each picked as a truth is, with the figures shown; moved and taken out |

## 3. Design

### 3.1 Tabs

- The tutorial panel (237) gains a row of tabs: `tutor:tab:steps`, `tutor:tab:report`, `tutor:tab:results`
  (`Author::tab`). Each lists its entries (moved `^`/`v`, taken out `x`), one chosen, its fields below; the same
  typing and commit as the steps' (`tutorial_edit`: opened again by `Tutorial::open`, refused as it was).

### 3.2 The report

- **Its questions**: rows `report:q:K` ("K. label"), `report:up:K`, `report:down:K`, `report:out:K`; `report:new:number`
  and `report:new:choice` add one at the end ("a new question", its truth `0`), chosen.
- **A number**: `report:label`, `report:unit`, `report:truth` (and `report:pick`), `report:tolerance` and
  `report:relative` (a toggle: "absolute" / "a share of the truth"), `report:why`, `report:predict` (a toggle).
- **A choice**: `report:label`, `report:single` (a toggle), and each choice's `report:choice:J` (its label),
  `report:choice_truth:J` (and `report:pick:J`), `report:choice_out:J`; `report:choice_new`.
- **Its value**: beside a truth, "at the last test's end: 2.97 g" from the strict run's record (`VerifyOptions::record`
  on for the strict run: its last readings line is the report's, `report: <label> truth`); a choice's each truth.
  The verdict's warning for the question ("tighter than its readings support") under it. Before a test: "test to
  see its value".

### 3.3 The picker

- `report:pick` (or `:J`, `results:pick`) opens the picker in the readout, in the fields' place, a column a step:
  1. **the item**: the bench's items (the lab's view, its own: not the cabinet's supplies), `pick:item:ID`;
  2. **its kind**: material, vessel, other (`kinds_of`), `pick:kind:K`;
  3. **the quantity**: the kind's (`quantities_of_kind`); a material's its species now and a search field over the
     table's species (`pick:search`: a product not there yet, as crystals forming), `pick:what:W`;
  4. **its measure** (a material's: `measures_of`, or g and mol for a species not held now), `pick:measure:M`.
  The name made (`item.what` or `item.what.measure`) is put at the truth's end (a results line's quantity is set to
  it); `pick:back` steps back, Escape closes it.

### 3.4 The results

- Rows `results:line:K`, `results:up:K`, `results:down:K`, `results:out:K`, `results:new`; the chosen line's
  `results:label`, its quantity (shown as its name, `results:pick`), and a toggle per figure (`results:show:F`).

### 3.5 The goals

- In the author mode, the outbox's slots offer "+ goal" or "edit" on every slot (the game's goals too: the author's
  own). The editor's commit writes `file["goals"]`: the slot's goal set to its name and terms (its id kept, or
  `goal<slot>` made unique among the items and goals); "remove" takes it out; the file opened again (D14), so the
  slot shows it as the bench's. No `goal`/`ungoal` command reaches the lab while authoring.

### 3.6 Kept

- Unchanged: "keep" writes the tutorial (its report and results) and the bench (its goals).

## 4. Tests (`native/tests/game/test_report_goals.cpp`, `lab_tests.report_goals`)

- **D21's reach**: every tutorial of the game with a report or results, its bench opened: each single-quantity
  truth and each results quantity is offered by the picker's steps on that bench (its item, kind, what, measure; a
  species by the search where the bench does not hold it at the start).
- **D21's reading**: on every bench of the game, every quantity the picker offers evaluates there.
- **The screen**: a number question made, its truth picked and typed around, its tolerance relative; a choice
  question of two choices; a results line picked with two figures; each in the tutorial, kept; "test" shows the
  values at its end. A goal made on a slot in the author mode is in the file and locked when played.
- **At a person's pace**: `data/plays/report_goals.json`.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 240.0 | The spec (GAME_SPEC §13.11, D21), this TDD | Done |
| 240.1 | The tabs; the report's questions and fields | |
| 240.2 | The picker; D21's reach and reading | |
| 240.3 | The results; the values at the last test | |
| 240.4 | The goals through the outbox's editor | |
| 240.5 | The screen's tests, the person-paced play; docs; the gate, the pre-land, the user's sign-off | |

## Open
