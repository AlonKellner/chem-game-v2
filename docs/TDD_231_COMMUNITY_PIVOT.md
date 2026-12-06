# TDD 231: The class layer retired (Stage 231)

The roadmap's pivot from a classroom tool to a community sandbox (T-COM-0). The plan:
`docs/roadmap/README.md` "The pivot (2026-12-06)" and `docs/roadmap/COMMUNITY.md`.

## 1. The user's decisions (2026-12-06)

The user judged the student and teacher features "getting out of hand". A community game is wanted instead:
- replays;
- levels to edit and load, with goals and tutorial-like instructions;
- side-by-side replays and comparisons;
- local feature toggles;
- many players' replays loaded at once, with a way to navigate them;
- nothing tied to a class, such as grading.

| Question | Choice |
|---|---|
| The class features already built | **Retired**: submissions, the instructor's class panel and its tables, per-student and per-group seeds, merged notebooks |
| The lab report (Stages 205, 206) | **Kept**, with every writer (Markdown, HTML, LaTeX, Word) |
| "Local feature toggles" | **Game settings first**; the physics knobs (T-KNOB) a later track |
| A level's rules | **Held while it is played as published.** To allow more, a player edits the level or a copy, which is another challenge; a replay says which challenge it was (T-COM-1) |

## 2. What this stage removes

| Removed | Was | Invariants |
|---|---|---|
| The submission bundle (`chem-submission/1`), its verification by replay, the notebook's "submit", `chem_tool submit` and `submission`, `cg_ui_submission`, `cg_ui_take_submit_asked`, the host's `user://submissions/` | Stage 205 | D10 retired |
| `lab::analytics` (a submission read by replay, the class's tables `class.csv`, `items.csv`, `mistakes.csv`, `class.html`), the in-game class panel and its mistakes page, watching a student, `chem_tool class`, `cg_ui_class_*`, `Ui::report_judged`, `report_checks_made`, `lab_view` | Stages 211, 218, 222 | D11, D13, D15 retired |
| `seed: per_student` and `per_group`, `course`, `assignment`, `student`, `group`; the list's id prompts; `student_seed`, `group_seed`, `bench_as`; `chem_tool seed`, `verify --student` and `--group`; `cg_ui_student`, `cg_ui_set_student`; the host's kept student id | Stages 214, 229 | D12's seed half and D17 retired |
| The lab command `merge`, `NoteEntry::member`, the notebook's "merge", `Ui::merge_notebook`, the journal's input `n`, `cg_ui_merge_notebook`, `cg_ui_take_merge_asked`, the host's merge dialog; `notebook.json`'s `student`, `group`, `member` and the CSVs' `member` column | Stage 229 | (D17) |
| `beer_assignment` and `beer_group` in the catalogue, their golden records and times | Stages 214, 229 | |

## 3. What it keeps and moves

- **Kept as they were:**
  - the journal and replays (D5, D7, D9);
  - the lab report and its writers (`zip.hpp` stays: Word's package is a zip);
  - the exports;
  - the trust page and each experiment's time;
  - the author mode and the inspector.
- **A file's limits are a level's rules.**
  - `debug`, `readings`, `instruments`, `card_values`, `sensing`, `report_truth`, `speed_most` and `supplies` hold
    while the file is open, as before (D12's first half).
  - The screen calls them rules.
- **`procedure_steps` and the edit distance between two procedures move to `procedure.hpp`** (`lab::procedure_steps`,
  `lab::procedure_distance`), with their tests. Side-by-side comparisons (T-COM-5) read where two runs part from them.
- **Formats:** each removed key is refused by its strict schema from now on (`make schema`).
  - A save written before, still holding `limits.student`, `group`, `course`, `assignment` or a per-student seed, has
    them dropped on load (the save's limits read by `limits_from`, which ignores them).
  - A bench or catalogue that names them is refused, with why.

## 4. Invariants

D10, D11, D13, D15 and D17 are marked "retired in Stage 231" in §18 (their ids not reused). D12 keeps its first half:
a file's limits hold while it is open, the strictest wins, the C API keeps the truth.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 231.1 | Submissions and the class (analytics, the class panel, chem_tool `submit`, `submission`, `class`; the C API; the host); `procedure_steps` and the distance moved | done |
| 231.2 | Merged notebooks and the per-student and per-group seeds (limits, the list's prompts, chem_tool `seed`, `verify --student/--group`; the C API; the host) | done |
| 231.3 | The data: `beer_assignment`, `beer_group`, their records and times; the schemas; "rules" on the screen | done |
| 231.4 | The roadmap (`COMMUNITY.md` and the tracks T-COM-0..5), GAME_SPEC §13.9, §13.10, §18, CLAUDE.md, ARCHITECTURE, CHANGELOG; the gate; the user's sign-off | done (signed off 2026-12-06) |

## Findings

- **The tests that moved** (no digest or record but the two retired):
  - `test_limits.cpp`: the student-seed, per-student bench, id-prompt and `verify --student` cases removed; the
    prompt's case is now "a level's rules held while it is open, and gone with it" (D12 at a person's pace through the
    list: no debug, the clock held, reset the same lab, then the unlimited level as a screen that never saw it).
  - `test_unknowns.cpp` and `data/plays/unknowns.json`: the limit cycled is `report_truth` (was the seed's kind);
    "as a student" is "as played" with the debug panel hidden as its rule (marks `ruled`, `as_played`).
  - `test_procedure.cpp` gains the steps and distance case from `test_analytics.cpp` (D15's self-test, kept).
  - `test_groups.cpp`, `test_submission.cpp`, `test_analytics.cpp` removed; `capi/smoke.c` keeps the formats and the
    lab report; the GUT suite keeps the formats remembered, the submission and class tests gone.
- **The incremental replay reader** (`analytics::Reading`, a replay a record at a time within a frame's budget) went
  with `analytics.cpp`: nothing but the class read it. T-COM-3's library rebuilds it on the replay alone (Stage 218's
  TDD and this stage's parent commit hold the pattern).
- The host's `open_replay_text(text, title, frame)` is kept: a journal's text watched, sought to a frame (the library's).


## Open
