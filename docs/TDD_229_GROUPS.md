# TDD 229: Groups and each experiment's time (Stage 229)

The roadmap's T-TEACH-7 (`docs/roadmap/TEACHING.md` §10; R-TEACH-9, R-TEACH-10): a group works one unknown on
several machines, their measurements come together in one notebook, and each experiment states how long it takes a
person, so an instructor can fit it to a timetable.

## 1. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| What next | **T-TEACH-7, groups** (over T-ED-5 packs, T-EXP-7 LTI, T-Y1-1 bench-only batch A) |
| How a group shares one unknown | **A group's id and the student's own**: a file's `"seed": "per_group"`; the list asks the group's id, then the student's; the seed from (course, assignment, group); each submission names its group and its student; the class view gathers a group |
| How several machines' rows come together | **Merged in, journalled**: the notebook's "merge a member's notebook" reads another machine's `notebook.json` and adds its rows by a lab command (the journal and the replay keep them); each merged row marked with the member who measured it; the plot and the fit read every row |
| Each experiment's expected time | **A person-paced run plus reading**: verify's person mode counts the screen's own seconds (its gestures, its waits at the speeds the run sets) and each card's reading at a slow reader's pace; kept beside the golden record, shown as "about N min" in the list and on the trust page, held by a ctest |

## 2. Design

### 2.1 A group's seed (GAME_SPEC §13.10)

- `limits.seed`: `shared` (the bench's own), `per_student` (Stage 214), `per_group` (new). `limits.group`: the group's
  id, as `student` is the student's.
- A group's seed: the first eight bytes, little-endian, of SHA-256 over `"chem-group-seed/1"`, the course, the
  assignment and the group, each ended by a zero byte (`lab::group_seed`). Every member's bench the same.
- The screen: a per-group bench asks the group's id, then the student's own (the list's field, twice); both written
  into the bench it opens (`bench_as(bench, student, group)`), so the journal and the submission carry them.
- `chem_tool seed COURSE ASSIGNMENT GROUP --group`; `chem_tool verify --group ID` (with `--student`).
- What the instructor sees: `analytics::Student` gains `student` and `group` (from the replayed bench's limits);
  `class.csv` and `items.csv` a `group` and a `student` column; the class panel's rows ordered by group, a group's
  heading over its members.

### 2.2 A member's notebook merged (GAME_SPEC §13, the notebook)

- `notebook.json` (`chem-notebook/1`) gains `student` and `group` (the lab's limits', where it has them) and, on a
  merged entry, `member`.
- A lab command `merge` (`{"do": "merge", "member": NAME, "entries": [...]}`): each entry a `chem-notebook/1` entry
  (`label`, `value`, `unit`, `seconds`, and `item`, `quantity`, `measure`, `instrument` where it read one), appended
  to the notebook as `NoteEntry`s marked with `member` (a new field, saved and digested). An entry already merged
  from that member (the same member, label, seconds and value) is not added twice. The lab's own entries are never
  touched; the notebook's limit (`NOTEBOOK_MOST`) holds as for any entry.
- `NoteEntry::member` (`""`: the student's own). The notebook's page shows a merged row's member; the plot and the
  fit read every row; exports (`notebook.csv`, `notebook.json`) carry the member.
- The screen: the notebook's "merge" asks the host for a file (`Ui::merge_asked`, the host's open dialog, as the
  export's folder dialog), then `Ui::merge_notebook(text, why)`: the file read, its member its `student` (else
  "member" and a number), the command made. A file not a notebook is refused with why.
- Analytics: a student's `notebook` counts their own entries; `merged` the entries merged in.

### 2.3 Each experiment's time (GAME_SPEC §13.7)

- `VerifyRun` gains `screen_s` (the screen's seconds the run passed: every frame's length, as a person waits through
  them) and `reading_s` (each card's words, its title, text and why, and each report item's label, at 120 words a
  minute: a slow reader's pace, a design value).
- `data/times/ID.json` (`chem-time/1`: `screen_s`, `reading_s`, `minutes`, the person run's), written by
  `chem_tool verify --record` from the person run, read through the catalogue's own `read` (`times/ID.json`), so the
  game and the tool read the same file.
- `chem_tool verify --check`: the person run's minutes against the file's: the same, 0; moved by at most a tenth
  (and at least a minute), 3 (as a reading within its resolution: recorded again); beyond, 1.
- Shown: the list's row "about N min"; the trust page's opening paragraph.

## 3. Invariants

**D17 (Stage 229): a group is one bench.** Every member of a group, opening a per-group experiment, opens the same
bench (the same digest at turn 0) whatever their own id; two groups, two seeds. A notebook merged in leaves the
merging lab's own entries and everything in the world as they were (the digest moves by the notebook alone), and the
replay of its journal holds the merged rows (D5). Its self-test: a member's id fed into the seed (as per-student)
breaks the first; a merge that rewrote an own entry breaks the second.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 229.1 | The group's seed: `per_group`, `group`, `group_seed`; the screen's two ids; `chem_tool seed --group`, `verify --group`; analytics' student and group | |
| 229.2 | The notebook merged: `merge`, `NoteEntry::member`, `notebook.json`'s identity; `Ui::merge_notebook`, the notebook's "merge"; the Godot host's open dialog | |
| 229.3 | The time: `screen_s`, `reading_s`, `data/times/`, `verify --record/--check`; the list and the trust page | |
| 229.4 | GAME_SPEC §13.7, §13.10, §13 (the notebook), §18 D17; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## Open
