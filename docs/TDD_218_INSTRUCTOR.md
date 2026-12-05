# TDD 218: The instructor in the game (Stage 218)

The roadmap's T-EXP-6, its second part (`docs/roadmap/EXPORTS_AND_REPLAY.md` §4; R-EXP-5, R-TEACH-3). Stage 211 made
`lab::analytics` and `chem_tool class`: a class's submissions, each verified and read by its replay (D11). This stage
puts the same analysis in the game: the instructor opens a folder of submissions from the experiments' menu, reads the
class and each student on the screen, and watches any student's session from any moment of it.

## 1. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| Where the instructor opens it | **The experiments' menu**, beside the replays: "a class's submissions…" asks for a folder. One game for students and instructors (Stage 214's limits may later hide it from a student's build) |
| What the view adds to Stage 211's report | **Watching from any moment**: a student's step or event opens their visual replay (Stage 200) sought to it; "back" returns to the class. The class's mistakes, the instruments used and a procedure's deviation are later stages' |
| A submission that does not verify | **Watched up to where it differs**, marked as not verified; it counts in none of the class's figures |

## 2. Design

### 2.1 Read a little each frame (`lab::SubmissionCheck`, `lab::analytics::Reading`, `lab::analytics::Class`)

A submission's replay takes a second or more; a class of thirty, a minute. The screen never waits on it: the reading
is cut into steps (a record of the journal replayed), and the screen takes as many each frame as fit in a budget of
the frame's time. Nothing depends on where the cuts fall: a student read in one call or a thousand is the same, byte
for byte in `class.csv` (D11 extended).

- `SubmissionCheck` (`lab/submission.hpp`): Stage 205's verification as an object: `open` (the manifest, every entry
  held to it, the journal opened), `step` (one record replayed), `finish` (the rest replayed, the mark's digest, the
  files the replaying screen made held to the bundle's). `verify_submission` is it, run through.
- `analytics::Reading`: one submission read: `work(deadline)` steps it until the deadline or its end; `done()`; its
  `Student`. `analyse` is a `Reading` worked to its end.
- `analytics::Class`: the submissions added by name, read in the order added; `work(seconds)` reads on for at most
  that long of the machine's time; `read()` (how many are done), `students()`, `journal(i)` (a submission's journal,
  for watching).

### 2.2 Where each moment is (`Student`, `Step`, `Event`)

Each step and event keeps the replay's frame where it happened (`frame`), so watching can seek there exactly
(`ScreenReplay::seek`). A submission that does not verify keeps, beside why, whether its journal can be watched (it
opened as a screen's) and the frame where its replay stopped agreeing with its record (none: it agreed to its end,
and a file in it differs). Nothing else is read from it.

### 2.3 The screen (`Ui`: the experiments' menu, the class panel)

- **The menu**: the replays' list gains "a class's submissions…" (`take_class_asked`: the host asks for a folder).
- **The class** (`class_open(title)`, `class_add(name, bundle)`): a panel over the bench, as the menu is. While it
  reads: "reading 3 of 12". The class's table, a row a student (as `class.html`'s: the file, the experiment, verified,
  within, the tutorial, screen and active time, the first reading, refusals, warnings), paged; a row chosen shows the
  student.
- **A student**: the report's items (prediction, answer, truth, distance, within, checked), the tutorial's steps as
  bars on the screen's clock, the events by time; "watch from the start". A step's bar or an event chosen asks the host
  to watch from its frame (`take_class_watch`: the student and the frame). A submission not verified: why, in the
  warning's colour, and "watch up to where it differs".
- "close" ends the class; "back to the class" from a student.

### 2.4 The host and the C API

- `cg_ui_take_class_asked`; `cg_ui_class_open(ui, title)`, `cg_ui_class_add(ui, name, bytes, size)`;
  `cg_ui_take_class_watch(ui, &student, &frame)` and `cg_ui_class_journal(ui, student)` (borrowed).
- The Godot host: the platform's folder dialog (Stage 205's `dialogs`; headless or none, `user://submissions/`), every
  `.zip` in it read and added in name order; a watch opens the journal as Stage 200's replays do (the catalogue the
  game has), sought to its frame, titled with the file (and "not verified" where it is not); "back to the lab" returns
  to the class as it was left.

## 3. Invariants

Where an event's frame is: the frames played before the record that made it (a press, or a frame). Sought there,
the replay shows the moment before it; its next frame shows it. So a watch opens paused just before the moment, and
play shows it happen.

**D11 extended (Stage 218)**: a class read a little each frame is the class read at once: `class.csv`, `items.csv` and
`class.html` the same byte for byte whatever the budget. **D13 (Stage 218): watching is the analysis's moment.** A step
or event watched seeks the replay to the frame where the analysis saw it: there, the replaying screen shows what the
event says (a step's: the tutorial at that step; the first reading's: the notebook's first entry; a check's: the
report's checks counted). Its self-test: an event's frame moved one back is found (the screen there does not yet show
it).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 218.1 | `SubmissionCheck`; `analytics::Reading`, `Class`; frames on steps and events; D11 extended | Done |
| 218.2 | The menu's entry, the class panel, a student, watching asked; the C API | Done |
| 218.3 | The Godot host: the folder, the submissions read, watching and back; GUT | Done |
| 218.4 | GAME_SPEC §13.9, §18 D13; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## Open

- A watch seeks from the journal's start (`ScreenReplay::seek`: forward, record by record): a long session's late
  event takes as long to reach as its replay takes to play headless (some seconds for an hour). Seeking by the
  journal's saves (`seek_by_saves`, D2) would be quicker where saves continue as their labs.
- A row names its file; Stage 214 puts the student's id in the opened bench's limits (in the journal): a later stage
  can name the student.
- The class's mistakes, the instruments used and a procedure's deviation from a reference (the user's later choices).
- The host's `open_class` once took its folder by reference to `class_folder_` and assigned it to itself: godot-cpp's
  `String` emptied on self-assignment, and the class read nothing. By value now (found by the GUT test).
