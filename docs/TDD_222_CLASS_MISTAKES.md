# TDD 222: The class's mistakes, the instruments used, the deviation from a reference (Stage 222)

The roadmap's T-EXP-6, its third part (`docs/roadmap/EXPORTS_AND_REPLAY.md` §4; R-EXP-5, R-TEACH-3). Stage 211 read
each submission by replay (the outcome, the timeline: D11); Stage 218 put it in the game (watching from any moment:
D13). This stage adds what the user left for later: the class's mistakes, the instruments each student used, and each
student's deviation from a reference procedure. Still nothing more is collected: every figure is the journal's,
replayed.

## 1. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| What next | **Finish T-EXP-6**: the class's mistakes, the instruments used, the deviation from a reference |
| The deviation's reference | **The experiment's tutorial, played by its own gestures** (as `chem_tool verify` plays it), by default; **a submission the instructor marks** (in the panel, or `reference.zip` in the folder) overrides it |

## 2. Design

### 2.1 A student, more of it (`analytics::Student`)

- **Refusals by reason**: each refused command's reason id (Stage 180, the journal's `reason`) counted, with its words
  as the replaying lab said them the first time (`Lab::refusal`).
- **Instruments**: the notebook's entries by the kind of the item that read them (a spectrophotometer, a balance...),
  the loggers set, whether the notebook's plot was drawn and with what fit (the screen's work, `Ui::screen_work`).
- **Commands as steps** (`analytics::procedure_steps`): each command a word (its verb and the items it names: "take
  jar", "pour jar flask"; where on the bench, how much and how fast left out), a run of the same word one (a pour by hand
  is many commands, one step). Refused commands are not steps. Read from the screen's procedure (`Ui::procedure`, the
  journal's: what was done to the lab shown, as its lab report's procedure is), so what a student did to a lab before
  choosing the experiment is not counted.

### 2.2 The deviation (`analytics::deviation`, `analytics::Class`)

The edit distance (Levenshtein) between a student's steps and the reference's, with the alignment it implies: the
reference's steps the student missed, and the student's steps the reference does not have. Its share: the distance
over the longer of the two. The reference, for each experiment in the class:

- a submission the instructor marked (`Class::set_reference(i)`; the panel's "use as the reference"), else
- one named `reference.zip` in the folder (read like any other, and not counted among the students), else
- the experiment's tutorial played by its gestures (`lab::Pupil`, strict, `follow_through`), its bench and tutorial
  from the catalogue the game has (`Ui::experiment_files`). Played once per experiment, beside the screen (on a
  thread of its own: the frame never waits on it), and the same each time.

An experiment with none of these (no tutorial, none marked) has no deviation.

### 2.3 The class's mistakes (`analytics::mistakes`)

By experiment, over the students verified:

- refusals grouped by reason (how many, by how many students, its words);
- dangers and warnings grouped by what they said, and the invariants that stopped a lab;
- the tutorial's steps: how many entered each, failed it, and the time spent in it (its mean and its longest);
- the report's wrong answers: each item's answers not within, grouped (to two significant figures), each group's count;
  a group off by a power of ten (the answer over the truth 10ⁿ, n ≠ 0, within the item's tolerance) marked as such;
- rollbacks.

### 2.4 Where it is shown

- `chem_tool class`: `class.html` gains the class's mistakes by experiment, and each student's instruments and
  deviation (the steps missed and added); `class.csv` gains the deviation and the instruments; `mistakes.csv` (a row a
  mistake: experiment, kind, what, count, students).
- The game's class panel: "the class's mistakes" (a page by experiment); a student's instruments and deviation; "use
  as the reference" on a verified student.

## 3. Invariants

**D15 (Stage 222): the class's figures are its students'.** Every count in the class's mistakes is the sum of the
same count over the students verified (refusals by reason, dangers, a step's failures, wrong answers); a tutorial
followed by its own gestures and submitted has deviation 0 from its tutorial's reference, and a submission marked as the
reference has deviation 0 from itself; one step removed from a student's procedure is distance 1 (its self-test: a
student's step dropped is found, named as missed).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 222.1 | A student's refusals by reason, instruments, steps; `mistakes`; `mistakes.csv`, the class page's section | Done |
| 222.2 | `deviation`; the reference (marked, `reference.zip`, the tutorial played); `Class`; D15 | Done |
| 222.3 | The panel: the class's mistakes, a student's instruments and deviation, "use as the reference" | Done |
| 222.4 | GAME_SPEC §13.9, §18 D15; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## What was found

- Beer and Lambert's tutorial followed through and submitted is 24 steps, 0 from its tutorial played strict: the
  report's typing, the notebook and "submit" are the screen's, not commands, and are no steps.
- The tutorial's play needs its screen recording (`Ui::record`): the procedure is the journal's.
- `Class::wait` before reading a class whose tutorial still plays: D11 extended holds once the references are in
  (the test reads both classes after it).

## Open

- Refusals by reason are tested over students made by hand: no gesture of the screen that the lab refuses is known
  (a command sent to the lab directly is not screen-replayable, D9; Stage 211's Open).
- The tutorial's reference is played at its bench's own seed; an experiment whose limits seed each student (Stage
  214) has the same commands whatever the seed, so its steps are the same.
- The reference is played again each time a class is opened (some seconds an experiment); not cached.
- A step's word leaves out where, how much and how fast: two students pouring different volumes take the same step.
