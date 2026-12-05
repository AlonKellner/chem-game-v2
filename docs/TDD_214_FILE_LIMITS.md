# TDD 214: Limits a file declares, and a seed per student (Stage 214)

The roadmap's T-ED-3 (`docs/roadmap/EDITOR.md` §2.7, `TEACHING.md` §3; R-ED-7, R-ED-8, R-TEACH-1): a bench, a
tutorial or an experiment may declare `"limits"`, which the game applies while that file is open and no longer; a
file may ask for a seed per student. **Bit:** every digest, record and golden as it was (no file declares limits
before this stage); the bench's, tutorial's and catalogue's schemas gain the `limits` key.

## 1. What was there

- One sandbox build. Everything was open to the player: the debug panel and its export (the whole resume point), a
  tutorial card's live value (`now 1.509 g`), the report's truth after a check, every speed to 1e6×, every supply.
- `readings: "instruments"` (Stage 50) was a bench's alone; monitors, controllers and goals read the truth
  whatever it said (GAME_SPEC §19, "By instruments, monitors ... still read the truth").
- A bench's `seed` drew its unknowns and its instruments' offsets; every student opening it drew the same.

## 2. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| Which limits | **All but `knobs`** (no feature knobs exist yet: T-KNOB): debug, readings and instruments from any file, card values, sensing, the report's truth, the most speed, supplies |
| A student's seed | **The file opts in; the game asks the student's id** once and the host keeps it; the seed derives from the course, the assignment and the student; `chem_tool seed` and `verify --student` make any student's again |
| The C API's truth | **The screen only** (and the debug export): the C API, saves and journals keep the truth. Limits guard an honest student; integrity comes from the seed, consistency and replay |
| Files that disagree | **The strictest wins**: a tutorial or an entry may tighten its bench's limits, never loosen them |

## 3. Design

### 3.1 The limits (`lab/limits.hpp`)

One object, declared once (`schema_tables.cpp`'s `limits()`), a key of a bench, a tutorial and a catalogue's entry:

| Key | Values (default first) | While it holds |
|---|---|---|
| `debug` | `true`, `false` | `false`: no debug button, no debug panel, no export of the resume point from it |
| `readings` | `"truth"`, `"instruments"` | as a bench's `readings` (Stage 50), from any of the three files |
| `instruments` | `{quantity: false}` | each quantity named withheld: the readout shows no line of it, the notebook records none (`ph`, `us_cm`, `celsius`, `kpa`, `reads_g`, ...: a `Quantity::what`) |
| `card_values` | `true`, `false` | `false`: a tutorial card and a goal card show no live value (`now ...`) |
| `sensing` | `"truth"`, `"instruments"` | `"instruments"`: monitors, controllers and goals read what an instrument reads (`lab::reading`), nothing where no instrument reads; a sensing part's editor offers only what an instrument reads |
| `report_truth` | `"after_check"`, `"never"` | `"never"`: a checked report says right or wrong and why, not the truth; no truth in the exports, the lab report or the tutorial's results |
| `speed_most` | a number in [1e-6, 1e6] | the clock runs no faster: the slider, the keys and a resume held to it |
| `supplies` | a list of supply ids | the cabinet holds only those |
| `seed` | `"shared"`, `"per_student"` | `"per_student"`: the seed derives from `course`, `assignment` and the student (3.3) |
| `course` | a string | the course's key, for the seed |
| `assignment` | a string | the assignment, for the seed (default: the experiment's id) |

- **The strictest wins** (`strictest(a, b)`): `false` over `true`; `instruments` over `truth`; `never` over
  `after_check`; the least `speed_most`; the withheld quantities and `per_student` joined; the supplies' lists
  intersected. `course` and `assignment` are names, not strictness: the entry's over the tutorial's over the
  bench's.
- **Held by the lab.** The screen joins its files' limits (the entry's, the tutorial's, the bench's) into the bench
  it opens (`limits`), so the lab holds them: saved (`chem-save/2`'s `limits`), written back by `Lab::bench()`,
  carried by every journal's `open` and checkpoint records and a resume point, restored on load and reset. A replay,
  a resume and a submission's verification need nothing outside what they carry. Digested: `sensing` (it changes
  what parts do), `readings` (already, by the lab's instruments) and the seed (already); the others change the
  screen alone, saved and not digested. A lab with no limits saves and digests as before.
- **While the file is open and no longer.** Choosing another experiment, opening another bench or a save opens a
  lab with that file's limits alone; none outlives its lab.
- **The screen only.** `Lab::report`, `cg_lab_report`, `cg_ui_report`, saves and journals keep the truth (the
  user's choice; R-ED-7: "integrity does not rest on hiding").

### 3.2 Where each applies (the survey, 2026-12-05)

- `debug`: `paint_debug`, `debug_press` (`ui_reports.cpp`), `Ui::locate("debug...")` refused, no export taken.
- `readings`: `Lab::open` (the bench's own `readings` and its limits' joined).
- `instruments`: `lab::reading` (`notebook.cpp`) gives nothing for a withheld quantity; the readout's lines.
- `card_values`: `tutorial.cpp`'s check `now`, the goal card's `now` (`ui_paint.cpp`).
- `sensing`: `Lab::Impl::reading` (`lab_items.cpp`), the one function monitors, controllers, signals and goals read;
  `quantities_of_kind`'s materials (`conditions.cpp`).
- `report_truth`: `check_report` (`ui_reports.cpp`): the truth not kept, so the screen, the exports, the lab report
  and the resume point have none to show; the tutorial's results lines.
- `speed_most`: `clock_speed`, `set_speed`, `step_speed`, a resume's speed, the slider's track.
- `supplies`: `Lab::open` keeps only the supplies listed.

### 3.3 A seed per student

- `lab::student_seed(course, assignment, student)`: the first eight bytes of SHA-256 (`lab/sha256.hpp`) over
  `chem-student-seed/1`, then the three, each ended by a zero byte, little-endian. The same three give the same seed
  on every machine; any two students differ.
- **Asked once.** Choosing an experiment whose limits say `per_student` while the screen knows no student: the
  experiments' list asks "your student id", typed and Enter, and then opens it. The screen keeps the id
  (`Ui::student`, `set_student`; the C API's `cg_ui_student`, `cg_ui_set_student`); the Godot host keeps it in its
  settings file, so it is asked once on a machine.
- **Into the bench.** The screen writes `limits.student` and `limits.assignment` (the entry's id when the file
  names none) into the bench it opens; `Lab::open` draws the seed from them in place of the bench's `seed`. So the
  journal's `open` record and its saves hold the student, the course and the seed, and a submission replays alone
  (fe, Stage 211's reader).
- **A shared seed** stays the default (group work, lectures). A per-student bench opened with no student (a host
  calling `Lab::open` with none) is opened at its own seed.
- **The instructor's side.** `chem_tool seed COURSE ASSIGNMENT STUDENT` prints the seed; `chem_tool verify ID
  --student S` plays an experiment as that student's bench.

## 4. Invariant

- **D12** (GAME_SPEC §18): a file's limits hold while it is open and no longer. Opening a limited experiment then an
  unlimited one leaves the screen as one that never saw the first: the same paint of the same lab, every limit at its
  default. A per-student experiment reopened as the same student (by choosing it again, a save, a journal's replay,
  `chem_tool verify --student`) is the same lab, digest for digest; as another student, another seed. Self-test: a
  screen that kept a limit past its file (corrupted on purpose) is caught.

## 5. Tests

- `lab_tests.limits` (new, `native/tests/game/test_limits.cpp`): each limit's parse and its strictest join; each
  limit's effect through the screen (`Ui::locate`, the paint's labels, a check's report); a limit gone with its file
  (D12) and its self-test; the save and `Lab::bench()` round trip; a per-student experiment: asked once, its seed,
  its replay; the student prompt played at a person's pace.
- `lab_tests.schema`: the three schemas printed equal their files (made again: the `limits` key).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 214.0 | The spec: this TDD, GAME_SPEC §13.10 and D12 | Done |
| 214.1 | `lab/limits.hpp`: parse, strictest, `student_seed`; the schema key; the lab holds them (save, bench, digest) | Done |
| 214.2 | The screen's limits: debug, card values, report truth, speed, instruments withheld; the files' limits joined as the screen opens them | Done |
| 214.3 | The lab's limits: readings from any file, sensing, supplies | Done |
| 214.4 | A seed per student: the prompt, the C API, the Godot host's settings, `chem_tool seed`, `verify --student` | Done |
| 214.5 | An example (an assignment in the catalogue); docs; gate; pre-land; sign-off | Example and docs done; pre-land and sign-off next |

## Open

- **`knobs: "fixed"`** waits for the feature knobs (T-KNOB-1).
- **Consistency grading** (the answer from the student's own readings) and **grading by replay** (`chem_tool grade`)
  are T-TEACH-1's.
- **A teacher mode** only if teacher features clutter the student's screen (R-ED-8): none yet.
