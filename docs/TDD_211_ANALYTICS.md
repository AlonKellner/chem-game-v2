# TDD 211: What the instructor sees, from replays (Stage 211)

The roadmap's T-EXP-6, its first part (`docs/roadmap/EXPORTS_AND_REPLAY.md` §4; R-EXP-5, R-TEACH-3). Stage 205 made a
student's session a submission that verifies by replay (D10). This stage reads a class's submissions the same way:
each is verified and replayed headless, and what the instructor sees is read from the replay along the way. **Nothing
more is collected**: every number is the journal's, replayed.

## 1. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| Where the instructor works | **The tool first, then the game**: this stage is the engine-free `lab::analytics` and `chem_tool class FOLDER` (a class report as HTML and CSV); a later stage gives the game an instructor mode on the same analytics |
| What it reads first | **Outcome and integrity; the timeline and time on task.** Mistakes across the class and the procedure's deviation from a reference are a later stage's |
| The truth in a student's exports | **As it is**: shown once the item is checked (Stage 145). The instructor's report always shows it |

## 2. Design

### 2.1 A student (`lab::analytics::Student`, `analyse(bundle, prepare)`)

The submission is verified as `chem_tool submission` verifies it (D10), in one replay: the replay's screen is read
after every record it plays (cheaply: the screen's own view of its lab, made each frame anyway), and once at the end.

- **The submission**: its file, the experiment and its title, the build that made it and whether it is this one (a
  replay by another build is advisory, Stage 186), whether it verified and, if not, why (what differs, named). A
  submission that does not verify is listed with why, and nothing else is read from it.
- **The outcome**, at the mark (`Ui::report_judged`: each item as the instructor sees it, its truth worked out whether
  or not the student checked it; a checked item as the student's check judged it, its truth then (a truth that moves
  with the lab, as the unknown's concentration does as it evaporates, is the one the student was held to); one not
  checked, as "check" would judge it at the mark):
  - each report item: the answer, the prediction (Stage 55), the truth, the tolerance, whether within, the signed
    distance (answer − truth) and its share of the truth; a choice item: what was picked, what holds, whether right;
  - whether the student checked it, and whether within when they did;
  - the tutorial's state (running, complete, failed: why) and its step;
  - the lab's invariants held throughout (a failed invariant stops a lab: the journal's `fail` record).
- **The timeline**, the screen's clock (what the student lived) beside the lab's (what the lab ran):
  - the screen's time, the lab's time, and **active time**: the screen's time within 60 s of an input;
  - each tutorial step: when it was entered and left, on both clocks; a step failed, when and why;
  - the time to the first reading (the notebook's first entry); the notebook's entries, by instruments and written;
  - commands by item, refusals (their count), rollbacks (a supply's copy taken back: the lab's clock runs back);
  - the warnings and dangers the lab raised, each with its time;
  - report checks (each press of "check": when, and how many items within).

### 2.2 The class (`lab::analytics::class_html`, `class_csv`; `chem_tool class FOLDER [--catalogue F] [--out DIR]`)

Every `.zip` in the folder (not its subfolders) analysed in name order, each submission's own replay; then:

- **`class.html`**: one file (its style inline, no script). A table of the class, a row a student: file, experiment,
  verified, outcome (items within of items, the tutorial's state), screen time, active time, lab time, time to the
  first reading, refusals, warnings. Under it, each student's section: the report's items (answer, truth, distance,
  within, checked), the steps' timeline (a bar a step, by the screen's clock, failed ones marked), the events (the
  first reading, checks, warnings, dangers, rollbacks) by time. A submission that does not verify: its row says why.
- **`class.csv`**: the class table as CSV (RFC 4180, UTF-8 with its byte-order mark, as Stage 145's); and
  **`items.csv`**: an item a row (student, item, answer, truth, distance, share, within, checked), for a spreadsheet.

The instructor's machine needs the experiments' catalogue the students had (`--catalogue`, as `chem_tool submission`'s):
a submission names its experiment, and its tutorial comes from the journal's screen work. A catalogue other than the student's
makes another lab report, so the submission does not verify; its why says so, naming the bundle's experiment and the
replay's. `chem_tool submit` presses "submit" with the notebook as the play left it (open or shut).

## 3. Invariants

**D11 (Stage 211): analytics are a replay's.** What `analyse` reads of a submission is what the student's screen
showed: each report item's answer, check and within as the student's own `report.json` in the bundle says (for every
item the student checked), the tutorial's state and step as the bundle's `resume.json`'s screen work holds, the notebook's
entries as its `notebook.json`; the time to the first reading the screen's time of the notebook's first entry. And it
is a function of the bundle alone: the same bundle gives the same analysis, byte for byte in `class.csv` (no time of the
instructor's machine in it). Its self-test: a bundle whose answer is edited (its hashes made to agree) is refused by
D10 and listed as not verified, and nothing else is read from it; an analysis with an item's answer changed after the
replay differs from the bundle's `report.json`.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 211.1 | `Ui::report_judged` (a check's truth worked out without checking); `Ui::lab_view`; `ScreenReplay::inputs` | Done |
| 211.2 | `lab::analytics::analyse`: the submission, the outcome, the timeline (D11); `test_analytics.cpp` | Done |
| 211.3 | `class_html`, `class_csv`, `items_csv`; `chem_tool class` (ctest `chem_tool_class`) | Done |
| 211.4 | GAME_SPEC §13.9, §18 D11; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## Open

- The replay's count of inputs (`ScreenReplay::inputs`) runs forward only: a replay sought backwards does not take
  it back (the analysis plays forward, once).
- A play that gives the lab commands directly (Beer and Lambert's `data/plays/beer.json`: "the commands go to the lab
  directly") does not replay through a screen (D9 replays a screen's inputs and frames), so `chem_tool submit` of it
  makes a bundle that does not verify. A student's screen gives only inputs; `lab_tests.analytics` plays the tutorial
  by its gestures (`LAB_CLASS_OUT=DIR`: its class's files and bundle written there, to look at). Found here, older.
- Rollbacks are counted from the journal, not placed on the timeline: the journal's `open` record carries the lab's
  clock, not the screen's.

- The class's mistakes (refusals by reason, the steps failed most, common wrong answers) and the procedure's deviation
  from a reference: a later stage, with the game's instructor mode.
