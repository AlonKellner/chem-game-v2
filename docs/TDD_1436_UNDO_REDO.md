# TDD 1436: undo and redo, the last action and back again

**Spec:** GAME_SPEC §13.1 "Undo" (new), §13.9 (the journal), §13.10 (limits, secret), §12.8 and §18 SM1, D2, D9.
**Requirement:** R-UI-5 (Rewind, T-UI-3), its first half; reverse time is Stage 1437.
**The user, 2026-12-25:** "ctrl-z jump to last action, which goes back in the action sequence, not really time ... it can
revert a reset, or revert a reverse time setting, or revert placing a beaker. It just reverts the last action ... no
frustrating restart after every single mistake." Redo too ("Yes, redo as well"): Ctrl+Shift+Z / Cmd+Shift+Z goes forward on
the same log, and a new action after an undo drops what could be redone.
**Puzzle's constraints (agreed 2026-12-25):** (1) secrets hold: a restored lab is shown through the same `Limits`, and the
log starts when the bench opens with its limits; (2) a solve is kept: undo restores the lab, never chem-progress; (3)
undo and redo are journal events that replay (D9).

## State of this branch

The tests are written first and fail. `native/tests/game/test_undo.cpp` (picked up by `LAB_TEST_SOURCES`' glob in
`native/CMakeLists.txt`: one ctest entry for the file). The one API it needs is declared now as a **stub**:
`Ui::KeyRedo = 13` in `lab/ui.hpp`, recorded as a key (`"k"`) and doing nothing (`Ui::key` in `ui.cpp`). `KeyUndo` is still
Stage 34's (what was last put in the trash comes back). The tests compile (`clang -fsyntax-only`). They have not been run
(no local runs today). Each fails on the missing feature:

| Test | Fails today because |
|---|---|
| a beaker put elsewhere, undone and redone; a reset undone; a new action leaves nothing to redo | KeyUndo says "the trash is empty"; KeyRedo does nothing |
| puzzle 18: lump_3 tipped into the glass, Ctrl+Z; no secret told at any frame | the lump stays in the glass |
| puzzle 1 solved, the last pour undone: goals unmet, `puzzle_list()[0].solved` true | the water stays in cup B |
| puzzle 1, a wrong pour undone, then the right pours: the journal holds `{"r":"open","why":"undo"}`, the screen replay and the lab replay reach the same digest | no undo record (the schema refuses the word too) |

## What an action is

An action is one gesture of the player's that changes the lab or its clock:

- **A hand's gesture that gave the lab a command:** from a press to its release (a carry and put-down, a pour by hand held,
  a valve or slider dragged, a stir), one press of a panel's button (pour, tip, a camera's control), Enter in a field
  that commands, a key that commands (Backspace's trash). However many commands it gives (a pour by hand gives one a
  frame), it is one action. A command that runs after its gesture (the pour panel's pour on the stepping thread, Stage 527)
  belongs to the gesture that gave it.
- **A lab placed in place of the one open:** reset (`reset_bench`). Undoing a reset gives back the lab as it stood.
- **A clock setting:** pause or play, the speed slider (one drag is one action), the speed keys `[ ] - = +` (each one),
  the debug panel's single step, and Stage 1437's reverse time.
- **Not actions:** the view (zoom, pan, fit, whole), choosing (selection), opening a menu, panel, details or booknote,
  hints and walk-throughs, the notebook, report, predictions and calculator, and time passing by itself. A gesture that
  changed nothing, or a supply's copy rolled back by Stage 188 (`settle_fresh`), is no action.
- **Undo and redo are not actions.** They move along the log.

## The log, and what each entry keeps

`Ui::Impl` gains an undo log: two stacks of entries, `undo` and `redo`.

```cpp
struct UndoEntry {                     // (Stage 1436) one action: the lab as it stood before it
	std::unique_ptr<Lab> lab;          // Lab::copy() (Stage 188): the same save and digest, goes on as it would (D2)
	double speed; bool paused;         // the clock's settings then
	std::vector<ProcedureEntry> procedure; // the journal's procedure then (Stage 205: the report's procedure)
	std::string what;                  // the action, in the player's words ("the pour from the beaker into cup A")
};
```

- **The copy is taken lazily:** at the first command of a gesture (in `act()`, before `lab->command`), at a clock setting
  before it changes, and before `begin(..., "reset")`. A gesture that commands nothing costs nothing. A supply press
  already copies the lab (Stage 188's `fresh_undo`); that copy is the entry. `settle_fresh`'s rollback drops the entry.
- **Restore by copy, journal by save.** The live lab is placed from the copy (fast). The journal writes the placed lab's
  save (`Journal::opened(lab, "undo")`, as Stage 188's `"rollback"` does). D2 says a copy and a load of its save go on
  the same, so the lab replay, which loads that save, stays exact.
- **Undo:** the current lab is copied onto `redo`, and the top of `undo` is placed. **Redo:** the reverse. **A new
  action** clears `redo`.
- **Budget:** at most `UNDO_MOST = 64` entries (as the trash's 64 and `chem_tool shell`'s undo). One more drops the oldest.
  A save is about 0.2 MB (shell.cpp's note), so a copy is likely 0.2 to 1 MB and the whole log about 13 to 64 MB. The
  stage measures it (a bench of `lab.json` with 30 vessels, 64 actions: peak RSS in its TDD). If that is over 64 MB, it
  keeps the oldest entries as save text instead (compressed with zip.hpp's deflate) and loads them on undo.
- **Where the log starts:** empty as the screen opens, and cleared when a lab opens with its limits: `begin` for "open",
  "choose" and "author", `resume`, and a model switch (Stage 1207, a bench on other tables). A reset does not clear it;
  the reset is an entry. So the log never holds a lab of another bench or of other limits (constraint 1).
- **What it does not touch:** chem-progress (`done`, the compendium's memory), so a solve is kept (constraint 2). The
  screen's own notes (notebook, report answers, predictions, calculator) and the view are not touched either. The hand is
  emptied (as `begin` empties it: a pour stopped, nothing carried). The undone action's items are chosen, as Stage 34's
  undo chose what came back.

## Secrets (constraint 1)

`Limits` and the `secret` flag are lab state. They are in every save and every copy, so a restored lab keeps them as they
were. Every word the screen says of a vessel still goes through `Limits::hides`. The test checks this at every frame of
a person's tip and undo: no secret vessel's own element, and no readout of it, names a hidden solid, its room or its
weight.

## The journal (constraint 3, D9)

- Keys: `KeyUndo` (4) and `KeyRedo` (13) are recorded as `"k"` inputs, as every key is. A screen replay gives them to its
  own screen, whose log is built from the same gestures, so it does the same undo.
- The lab's layer: `{"r":"open","why":"undo"|"redo","save":...,"digest":...}`. The schema's `why` words
  (`schema_tables.cpp`, "chem-journal-record") gain `undo` and `redo`. `Journal::opened` keeps the procedure for them,
  and a new `Journal::set_procedure` sets the procedure the entry kept, so the report's procedure leaves out what was undone.
- **Seeking:** a screen replay that seeks to a checkpoint (`ScreenReplay::seek`) starts there with an empty log. When a
  replayed undo reaches past that checkpoint, the screen takes the lab from the journal's own `open/undo` record (its
  save), as `seek_by_saves` already does. `SmoothScreen` (SM1 walks) places a screen where another stood. It copies the
  log too (`Lab::copy` of each entry), so a walk that plays a Ctrl+Z again is exact.
- A new invariant for the catalogue (§18), **UD1**: an undo followed by a redo gives the lab's digest and save as they were
  before the undo. Its self-test corrupts the redo entry and checks that UD1 fires.

## Keys, and what the screen says

- **Undo:** Ctrl+Z, or Cmd+Z on a Mac (the host checks `is_meta_pressed`, as it does now). **Redo:** Ctrl+Shift+Z or
  Cmd+Shift+Z, and Ctrl+Y on Windows and Linux. The Godot host checks Shift first. The C API gains `CG_KEY_REDO = 13`
  (`cg_ui_key` accepts keys up to 13). `TextPlayer`, `HandPlayer` and play files gain the key name `redo`.
- **Message (the notice line, read by the a11y tree):** "Undone: the pour from the beaker into cup A." / "Redone: ...",
  and "Nothing to undo." / "Nothing to redo." The action's words come from its first command's procedure line
  (lab/procedure.hpp's verbs, through `names` so a secret vessel is called by its label), or from the screen's own words for a
  reset ("the reset") or a clock setting ("the clock at 60x", "paused").
- **While a hand is at work** (an item carried, a pour by hand), Ctrl+Z first does what Escape does (what is in hand goes
  back, a pour stops), then undoes. Nothing is refused (the user's rule: warn, don't refuse).
- **Under a strict tutorial** (`guided()`), undo and redo are refused with the step's words (`not_now`), as Stage 34's undo
  is. A free tutorial (puzzle 1's guided steps) allows them. The tutorial's step is not moved back: it reads the lab again
  at the next frame.

## SM1: the restored picture must not jump

`begin` clears the screen's eases (`flowing`) because another lab's vessels are not this one's. An undo places the same
bench, with the same ids, so it keeps them:

- **Contents:** `flowing` is kept across the placement, and each `Eased` is rebased by the lab's clock going back
  (`ticks` now minus `ticks` then). What a vessel gains or loses at once is then drawn by the existing eases: liquid by
  Stage 764's arrival over `ARRIVE_S`, solids by Stage 720's tip over `TIP_S`, colour by Stage 764's tint.
- **Places:** an item whose square differs glides from where it was drawn to where it stands. Its drawn rectangle moves
  over `RESTORE_S = 0.25 s` with a minimum-jerk ease (lab/hand.hpp's), as a put-down settles.
- **Items in only one of the two labs** (a supply's copy, a reset's bench): they fade in or out over `RESTORE_S`.
- **The clock's own readouts** (the time, the speed) are displays (data/smooth.json `displays`) and may change at once.
- **The stage's walk:** SM1 over test (a)'s play (`smooth_screen`) finds nothing changing at once. It runs on main after
  the land, by the rule.

## Questions for the user (to the Inbox, KIND=question)

1. **Time goes back with the action.** Undoing places the lab as it was just before the action, so lab time after the action
   is lost too (pour, heat for ten minutes, Ctrl+Z: the pour and the ten minutes are both gone). Undoing a clock setting goes
   back to when it was set. Recommended: yes. The other way, undoing the action and keeping the time since, cannot be done
   for chemistry (a pour that reacted cannot be un-mixed).
2. **A solved secret bench, undone past its solve.** The lab's latch (`Lab::solved`, Stage 1246) is lab state. The
   restored lab is unsolved, so its vessels go secret again, though the puzzle stays solved in chem-progress. Recommended:
   yes (Puzzle's "secrets hold"). The alternative carries the latch forward.
3. **Buttons too?** Undo and redo arrows on the top bar beside reset (locate names `undo` and `redo`, labelled with the action,
   greyed when empty), for players who do not know the keys. Recommended: yes, in this stage.
4. **The screen's notes.** Undo leaves the notebook, report answers and predictions as they are. Recommended: yes. A
   reading written down stays written.
5. **Stage 34's last check changes.** `test_ui.cpp`'s trash case ends with "nothing in the trash: the undo key says so". Under
   the log, that Ctrl+Z undoes the earlier action instead (the beaker carried into storage). The check becomes that. The trash
   itself stays (things are still put away and carried back out).
6. **Budget.** 64 actions. Is a longer history wanted, at more memory?

## Files to change

- `native/game/include/lab/ui.hpp`: `KeyRedo` (stubbed now). Possibly `can_undo()`, `can_redo()` and `undo_what()` for
  hosts and buttons.
- `native/game/src/ui_impl.hpp`, a new `native/game/src/ui_undo.cpp`: the log, gesture brackets, undo, redo, clear,
  restore with eases.
- `native/game/src/ui_controls.cpp`: `act()` opens the entry lazily; `settle_fresh` drops it on rollback.
- `native/game/src/ui_input.cpp`: `KeyUndo` and `KeyRedo` use the log (Stage 34's trash branch goes).
- `native/game/src/ui.cpp`: `pointer`, `key` and `press` bracket a gesture; the stub goes.
- `native/game/src/ui_press.cpp`: `reset_bench`, pause, speed and step are entries.
- `native/game/src/ui_reports.cpp`: `begin` clears the log for open, choose and author; `flowing` is kept on an undo.
- `native/game/src/ui_resume.cpp`, `native/game/src/ui_models.cpp`: resume and a model switch clear the log.
- `native/game/include/lab/journal.hpp`, `native/game/src/journal.cpp`: `set_procedure`; `opened` keeps the procedure for
  undo and redo.
- `native/game/src/schema_tables.cpp`: `why` words `undo` and `redo`.
- `native/game/src/ui_replay.cpp`: seek past an undo, from the journal's save.
- `native/game/src/smooth_screen.cpp`: the log copied to a placed screen.
- `native/game/src/text_player.cpp`, `hand_player.cpp` (help), `play.cpp`: the key name `redo`.
- `native/capi/include/chem_api.h`, `native/capi/src/chem_api.cpp`: `CG_KEY_REDO`.
- `native/hosts/godot/chem_lab.cpp`: Shift+Z and Ctrl+Y for redo.
- `native/tests/game/test_undo.cpp` (this branch), `native/tests/game/test_ui.cpp` (Stage 34's last lines), and an
  invariant test for U1.
- `GAME_SPEC.md` §13.1 "Undo" and §18 UD1; `docs/ARCHITECTURE.md` (ui_undo.cpp); `CHANGELOG.md`; the
  `docs/roadmap/REQUIREMENTS.md` R-UI-5 row (half met).

## Records

No digest moves: undo is the screen's, and no bench's play presses Ctrl+Z. A journal written before this stage has no
`undo` record and replays as it did.

## The user's decision (2026-12-25 ~23:40 UTC, inbox question 1555)

The user: "recommendations approved". So: undo winds the lab's clock back to before the action; undoing past a secret
puzzle's solve hides its vessels again, the solve itself stays kept; the keys and the clock's menu only, no buttons on
the top bar; the notebook and the report untouched by undo; 64 actions remembered.

## Build status (2026-12-25 ~23:55 UTC)

Built without a single local build or test run (the machine was overloaded): every changed C++ file passed a
`-fsyntax-only` check with the tree's warnings as errors, except `native/hosts/godot/chem_lab.cpp` (unchecked). Nothing
has run. The first real build and `make check LSF=test_undo.cpp`, `LSF=test_ui.cpp` (the trash case), then
`LTC="*replay*"` and `LTC="*smooth*"` come first.

**Done** (`native/game/src/ui_undo.cpp`, new):

- The log (`Ui::Impl::UndoEntry`: a shared `Lab::copy`, speed, paused, the journal's procedure, the action's words and
  items), 64 each way. A gesture is counted in `Ui::pointer` (a press) and `Ui::key` (every key but undo and redo);
  no gesture begins while the hand is at work (`undo_hand_busy`: a thing carried, a panel open over a vessel, held, a
  pour by hand), so a carry, its hold, the pour panel's amount and pour are one action and no entry is a lab with a pour
  begun (a reset still begins its own); `act()` copies the lab before the gesture's first command and keeps it only if
  the command ran; `act_beside` opens it
  too. A reset (the top bar's button), pause/play, the speed slider, the speed keys and the debug panel's single step
  open an entry before they change anything. A new entry drops the redo branch. Stage 188's rollbacks (`settle_fresh`,
  the supply dropped onto equipment) drop the gesture's entry and give the redo branch back.
- `begin` clears the log for every placing but a reset (so open, choose, author, a model, load); `set_screen_work` (both
  resumes) clears it.
- Undo/redo: a hand at work let go first (as `begin` does), the current lab copied onto the other stack, the entry's lab
  placed by a copy (`lab.place(..., "undo"|"redo")`: the journal's `open` record with its save, the screen's notes kept as
  for a rollback), `Journal::set_procedure`, speed and paused restored, the items chosen, the notice "Undone: the pour
  of acid into cup a." / "Nothing to undo." in `message` (the tests read `Ui::message()`, and the debug panel's and the
  infrared toggle's words go there too; Stage 34's "the trash is empty" did). A strict tutorial refuses (`not_now`).
  `done` is never touched.
- SM1: each vessel's eases (`flowing`, both faces) rebased by the ticks the lab went back, so `note_flows` does not start
  them over; an item standing elsewhere glides from where it was drawn by a `Landing` (as an instrument moved does). The
  fades of items in one lab only are not built.
- Journal: schema words `undo` and `redo` (`schema_tables.cpp` and `data/schema/chem-journal-record.json`);
  `Journal::set_procedure`.
- Keys: `CG_KEY_REDO = 13` (`cg_ui_key` accepts it); the Godot host sends redo for Ctrl/Cmd+Shift+Z and Ctrl+Y (Shift
  checked first); the key names `redo` (and `undo` in plays) in `text_player.cpp`, `hand_player.cpp`, `play.cpp`.
- Stage 34's trash undo is gone into the log (`ui_input.cpp`); `test_ui.cpp`'s last check now undoes on to "Nothing to
  undo." and the beaker where the bench began.
- `SmoothScreen` copies the log into a screen it places (`Ui::undo_kept`, `set_undo_kept`; the labs shared, so a base is
  cheap). `ScreenReplay` begun at a checkpoint places an undo or redo its log cannot reach from the journal's next
  `open` record (`Ui::can_undo`, `Ui::undo_to`).
- UD1: `lab::check_u1` (`lab/ui.hpp`), its test and self-test in `test_undo.cpp`; GAME_SPEC §13.1 "Undo" and the §18 row;
  CHANGELOG, ARCHITECTURE, R-UI-5 (half met).

**Left:**

- Run everything. Most likely to fail first: (1) whether a click that only chooses gives a command (it would open an
  entry and an undo would seem to do nothing); (2) puzzle 1's pour by its panel: whether the carry onto the cup commands
  something of its own (then the pour is one undo, the carry another: the tests still hold); (3) the replays' digests
  (D2: a copy and its save's load go on the same); (4) the trash case's count of actions (under 64).
- The memory budget is not measured (30 vessels, 64 actions, peak RSS); the deflated-save fallback is not built.
- The fades over `RESTORE_S` for an item in only one of the two labs; the glide uses the put-down's ease, not a
  minimum-jerk `RESTORE_S`.
- The SM1 walk over test (a)'s play (on main after the land, by the rule).
- The user's decision names "the clock's menu": there is no such menu on the screen today; the keys are the only way in
  (no top-bar buttons, as decided). To ask if a menu entry is meant.
- `undo_to` cannot know the clock's settings or the procedure of an entry made before a checkpoint: it keeps the
  current ones.
