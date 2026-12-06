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

- **Its questions**: rows `tutor:q:K` ("K. label"), `tutor:q_up:K`, `tutor:q_down:K`, `tutor:q_out:K` (five listed
  about the chosen one); `tutor:q_new:number` and `tutor:q_new:choice` add one at the end, chosen ("a new question":
  a number's truth `0` and tolerance 1; a choice's two, "yes" and "no", each `0`, one answer only).
- **A number**: `tutor:q_label`, `tutor:q_unit`, `tutor:q_tolerance` (a number above 0, else refused as it was) and
  `tutor:q_relative` (a toggle: "absolute" / "a share of it"), `tutor:q_truth` (typed onto its end, as a step's
  text; `tutor:q_pick` opens the picker), `tutor:q_predict` (a toggle), `tutor:q_why`.
- **A choice**: `tutor:q_label`, `tutor:q_single` ("one choice only" / "any that hold"), and each choice's
  `tutor:c_label:J`, `tutor:c_truth:J` (typed onto its end; `tutor:c_pick:J`), `tutor:c_out:J` (refused below two, by
  the tutorial's own check); `tutor:c_new`.
- **Every edit** goes through `tutorial_edit` (237): the tutorial opened again by `Tutorial::open` against the bench;
  refused (an expression that does not parse, a name the bench lacks), it stays as it was and why is said.
- **Its value**: "test" keeps the strict run's lab as it ended (`VerifyOptions::keep_end`, `VerifyRun::end`: a copy,
  Stage 188's), its view kept (`Testing::end_view`) until another test ends. Each truth is evaluated there as it
  stands now (an edit after the test is read at once, on the last test's end): "at the last test's end: 2.97 C"; a
  choice "holds" / "does not hold"; before any test "test to see its value at the run's end". The verdict's warning
  for the question ("the report's \"label\": its tolerance ... is tighter than its readings support") under it.
  (Chosen over the record's last line: that is keyed by the label and holds only what was there at the test.)

### 3.3 The picker (`lab/quantity_pick.hpp`)

- `tutor:q_pick`, `tutor:c_pick:J`, `tutor:l_pick` and `tutor:l_new` open it in the fields' place, a step at a
  time, each a set of buttons:
  1. **the item** (`pick_items`): the bench's items (not the trash's), then its supplies by the id their first copy
     takes (the demo's bench holds nothing but its tray: everything is a supply), then its tubings laid with a name
     (`rise_mm`, `column_mm`, `head_mm` are read by a tubing's name); `tutor:pick:item:ID`;
  2. **its kind** (`pick_kinds`): material (a vessel, a balloon, or anything holding a species: a spirit burner's
     fuel), vessel, other; `tutor:pick:kind:K`;
  3. **the quantity** (`pick_whats`): the kind's; a vessel's always with `ph`, `us_cm` and `bubbles_cm` (they read
     "none now" until it holds a liquid); a material's the species it holds, then up to 12 of the table the search
     finds (`tutor:pick_search`, Stage 225's soft search over each species' id, its words and its formula; the nearest
     first, the shorter id among equals); `tutor:pick:what:W`;
  4. **its measure** (`pick_measures`, a material's): `measures_of`, with `count` and `size` for any solid of the
     table (crystals not formed yet); `tutor:pick:measure:M`.
- The name made (`pick_name`: `item.what` or `item.what.measure`) goes into its target: a truth of "" or "0" is
  replaced; after an operator or a bracket typed last it follows; otherwise it is added (` + `), for the author to
  edit. A results line's quantity is set to it (an item-and-species line made a quantity's, shown "now"); `l_new`
  adds a line labelled by the name. `tutor:pick:back` steps back; `tutor:pick:close` or Escape closes it.
- `notebook.cpp`: a tubing's `rise_mm`, `column_mm` or `head_mm` with no value yet "has none now" (it said "is not
  there"), as a vessel's pH does.

### 3.4 The results

- Rows `tutor:l:K`, `tutor:l_up:K`, `tutor:l_down:K`, `tutor:l_out:K`, `tutor:l_new`; the chosen line's
  `tutor:l_label`, its quantity (its name on `tutor:l_pick`), a toggle per figure (`tutor:l_show:F`: start, least,
  most, now for a quantity; g, purity, gas_share, crystals for an item's species).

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
- **The screen**: a number question made, its truth picked and typed onto, its tolerance relative (a word refused, an
  unparsed truth refused); a choice question, one choice picked and one typed over, a third added and taken out, one
  alone refused; moved up and back; a results line picked with three figures, another a crystal's count found by the
  search, taken out; "test" passes and each value is shown at its end; kept with the bench. In the author mode a goal
  made on a free slot, the game's own renamed (its id and terms kept), the new one taken out: the file's goals, no
  setup command, the lab's goal the game's; kept and played, the bench's goal locked.
- **At a person's pace**: `data/plays/report_goals.json`.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 240.0 | The spec (GAME_SPEC §13.11, D21), this TDD | Done |
| 240.1 | The tabs; the report's questions and fields | Done |
| 240.2 | The picker; D21's reach (337 names of 72 tutorials) and reading (18,267 offered on 77 benches, each supply taken out once) | Done |
| 240.3 | The results; the values at the last test | Done |
| 240.4 | The goals through the outbox's editor | Done |
| 240.5 | The screen's tests, the person-paced play; docs; the gate, the pre-land, the user's sign-off | Done but the sign-off |

## Open

- **A truth's expression is not parsed into the picker**: picking appends a name; editing an expression's middle is
  typing. A structured expression editor (operators as buttons) was not asked for.
- **A name the bench lacks a species of evaluates to 0**, not refused (`flask.nothing_here`: Stage 54's lenient
  read); the picker offers only the table's species, but a typed truth may still name one that is no species.
- **The notebook's `answer` and the `ideal`** are not in the panel (the user's choice: later).
- **The values are the strict run's only**: the unknowns' sweep is not shown per point.
