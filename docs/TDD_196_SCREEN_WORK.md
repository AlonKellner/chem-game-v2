# TDD 196: The screen's work kept, and the game resumed (Stage 196)

The roadmap's T-EXP-2 (`docs/roadmap/EXPORTS_AND_REPLAY.md` §2.3, §7; R-EXP-4, R-TEACH-2). What a student does on the
screen and nowhere in the lab (the report's answers and predictions, what was checked, the plot, the notebook's
unwritten row, the calculator, the tutorial's place, the speed, the view, the panels) is kept as `chem-screen/1`. The
game resumes where it was left. **A behaviour change** (the user's choice): the game opens where it was closed.
Nothing of the lab's own behaviour changes: every digest and record as it was.

## 1. What was there

- **A lab's save** (`chem-save/2`) holds the lab. The screen's own work was lost when the game closed, when the lab
  was replaced, and in the debug panel's export (a save of the lab alone: opened again, its report was empty).
- **The tutorial** kept its place only in memory: opened again, a tutorial began at its first step.
- **The journal** (Stage 186) keeps the lab; its checkpoints were to carry `chem-screen/1` (the roadmap's §2.3), for the
  visual replay (T-EXP-4).

## 2. The user's choices (2026-12-04)

| Question | Choice |
|---|---|
| What the screen's work is used for, beyond the journal's checkpoints | **The game resumes on relaunch:** on exit the host keeps the lab's save and the screen's work; the next launch opens where it was left. The debug panel's export holds both |
| The report's checks | **The latest only**; attempts and two-way grading are T-TEACH-1's, on this format |

## 3. Design

### 3.1 `chem-screen/1`: the screen's work

`Ui::screen_work()` writes it, `Ui::set_screen_work()` reads it (checked against its declared format first, §13.8):

| Part | Keys |
|---|---|
| Where it began | `bench` (the bench a reset opens again, as text); the experiment shown is found again by its tutorial in the catalogue, as the screen finds it |
| The tutorial | `tutorial` (its text; none: no tutorial), `tutorial_state` (its state, step, failure, each result's start, least and most, when its step began), `strict` |
| The report | `answers`, `guesses`, `predictions` (made, or none), `checks` (each item's: checked, within, truth, the answer read, why, a choice item's holding choices) |
| The notebook | `plot` (x, y, their transforms, the fit), `note` (the write row's label and value as typed), `tab` |
| The calculator | its kind, reaction and fields as typed |
| The clock and the view | `speed`, `paused`, `check_every_step`, `view` (scale, x, y) |
| The panels | the notebook's, the notices' (and the levels heard) open or not |

**Not kept:** what a frame works out again (the readouts, the pictures, the probes' rays), a gesture in progress (an
item in hand, a pour by hand, a field being typed into), the debug panel, the planner (Open).

### 3.2 `chem-resume/1`: where the game stands

`{"format": "chem-resume/1", "save": <chem-save/2>, "screen": <chem-screen/1>}`. `Ui::resume_point()` writes it;
`Ui::resume(text)` places the save's lab (a journal records it as `open`, why `load`) and sets the screen's work;
`Ui::open` takes one too, as it takes a save. The debug panel's export writes one.

The tutorial is opened from its own text (so a resumed tutorial needs no catalogue) and set to where it was
(`Tutorial::state`, `Tutorial::restore`). The experiment shown is found by its tutorial in the catalogue, where one is given, for
progress; a scene of the optics alone is not resumed (the lab under it is).

### 3.3 The host

- `resume_path` (the main scene's `user://resume.json`; none: no resume): written as the node goes and every five
  minutes; read in `_ready`, after the bench, the tutorial and the catalogue. One that does not load (another build's
  tables, a broken file) is set aside as `resume.json.bad`, with a warning, and the bench opens as before.
- **To begin afresh:** the reset button (the bench the run began with, as before), or an experiment chosen.

### 3.4 The journal

A checkpoint carries the screen's work (`screen`) where the screen records. The replay reads the lab's records only.

## 4. Invariant

**D7 (Stage 196): a resumed screen continues as the one it was taken of.** A screen's resume point opened in a new
screen gives, frame for frame under the same gestures, the same lab digests, the same tutorial view and the same
report. Its self-test: a resume point with when its tutorial's step began, or the notebook's row, changed is found by the
comparison (a step set back is not: what holds passes it again, as `follow` does); one of another tutorial, of a
report of another length, or with a key its format does not hold, is refused and the screen left as it was.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 196.1 | `Tutorial::state` and `restore`; `chem-screen/1` and `chem-resume/1` declared; `Ui::screen_work`, `set_screen_work`, `resume_point`, `resume`; `Ui::open` of a resume point | Done |
| 196.2 | D7 and its self-test: the demo's tutorial part played, resumed, played on (`lab_tests.resume`) | Done |
| 196.3 | The debug export as a resume point; the journal's checkpoints; the C API (`cg_ui_resume_point`, `cg_ui_resume`; `smoke.c`); the host's `resume_path` and its GUT test | Done |
| 196.4 | GAME_SPEC §13.9, §14, §18; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the pre-land; the user's sign-off | |

## Notes

- **A fix to Stage 186's journal** (found by the peer session of Stage 188, 2026-12-05). A refused command that would
  take a supply out puts back the lab as it was before it (Stage 61; a copy since Stage 188), and kept only whether the
  lab checks: a journal set on the lab was lost there (the refusal and everything after it unrecorded), and the step's
  length, the guide's limits and the cost's clock went back to a fresh lab's. They go on with the lab now
  (`Lab::command_run`); `lab_tests.journal`'s new case (the interactive bench, the condenser named while in Supplies)
  failed before it. The screen sets none of the three, so no digest moves (`make sessions-check`: every record).

- **D7's gestures under the view.** The demo's tutorial's gestures name squares of the bench; with the room zoomed 2x
  and the notebook open, a square can lie under the panel or off the room, and the gesture misses. The D7 test closes
  the notebook and zooms out on both screens before playing on (the same gestures on both: D7 holds either way).
- **A step set back is passed again.** A resume point with its tutorial's step set back opens on that step, and the
  first `follow` passes it again where what it asks holds: the self-test changes when the step began instead.

## Open

- **The planner** is not kept (its target and steps are a session's thinking, not yet a student's record): a later
  stage, with T-TEACH-1's attempts.
