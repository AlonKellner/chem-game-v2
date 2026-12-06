# TDD 243: The replay library (Stage 243)

The roadmap's T-COM-3 (R-COM-3, R-EXP-5; `docs/roadmap/COMMUNITY.md`), GAME_SPEC §13.14, §18 D23. The user's words
(2026-12-06): "multiple loaded replays from many players, and a way to navigate them". The plan approved on that day:
a library listing journals from any player by player, level (challenge or copy), length, outcome and rules; sort and
filter; open at a chapter; "jump to the next event".

## 1. What was there

- **The replays list** (Stage 200): the player's own kept journals by date, one opened from its start.
- **Seeking** (Stages 200, 202): a replay goes to any frame, from its checkpoints.
- **A journal's screen's work** at its start and at each checkpoint (every five minutes): the level (Stage 236), its
  bench and tutorial, the tutorial's state.
- **The player's name** in each journal's header (Stage 238).
- **`procedure_steps`** (Stage 222, kept in 231): a command as a step's words.

## 2. What this stage adds

| Piece | Where |
|---|---|
| A journal read from its lines alone: player, frames and time, each level with where it began and was left, its identity, tutorial state and step, rules in words; chapters | `lab/library.hpp`, `src/library.cpp`: `summarize_journal`, `ReplaySummary`, `ReplayLevel` (`outcome`), `ReplayChapter`, `rules_words`, `length_text` |
| D23, held to a replay | `summary_holds` |
| The screen's work where the library needs it: as a level is left (where its tutorial last moved), as one is placed (the next frame), at the mark | `Held::place` (`left_screen`), `follow` (kept), `Ui::frame` (`screen_due`), `Ui::mark_journal` |
| The library: a level played a row, sorted by a column, filtered, its chapters, pages; opened where the level or chapter begins | `src/ui_library.cpp`; locate ids `library:filter`, `library:folder`, `library:sort:COLUMN`, `library:row:N`, `library:chapters:N`, `library:chapter:N`, `library:back`, `library:page:next\|previous`, `library:folder:N` |
| The folders of others' | the settings' `replay_folders` (chem-settings/1); `Ui::add_replay_folder`, `take_replay_folder_asked`; the host's folder dialog, `list_journals` over them |
| "next step" on the replay's bar | `ScreenReplay::next_chapter`; `ReplayBar::chapters`, `next`; locate `replay:next` |
| A level's standing to this catalogue, for a recorded level | `Impl::judge_level`, split from `level_view` |
| The C API | `cg_ui_read_journal`, `cg_ui_replay_asked_frame`, `cg_ui_take_replay_folder_asked`, `cg_ui_add_replay_folder`; `cg_ui_set_journals` takes `[name, label, source]` |

## 3. Decisions

- **A row is a level played, not a journal.** A journal is a whole run of the game, which can hold several levels.
  As rows, each level sorts and filters by its own title and outcome, and opens where it began. A journal with no
  level is one row, "the free lab".
- **Read from the lines, not replayed.** A replay costs the session's own time; the lines are read in about 10 ms
  for 2 MB, the largest kept journal on the user's machine (25 minutes). D23 holds the reading to a replay.
- **The screen's work only where the journal is flushed already.** A record written while a run is held open would
  split it, and a journal kept before would then replay to other records. So the work is written right before a lab
  is placed (the level left, from where its tutorial last moved, the only time its outcome changes), right after one
  is placed (the next frame, before any step) and before the mark. A test checks that each such record sits beside a
  placing or the mark. A journal written before reads as far as its start and checkpoints say.
- **A level is followed by its id.** A rule set from the settings (Stage 238) changes its identity mid-run; the row
  keeps one level and shows what it became (an edited copy).
- **Rows open playing; chapters too.** Stage 218's seek left a replay paused at the frame; here the player chose
  where to start watching (`open_replay_text`'s `play`).
- **Folders, not files.** "add a folder of replays" takes a folder (the platform's dialog), kept in the settings; the
  others' journals are opened in place, by their path. Several journals chosen at once (R-COM-3's "several journals")
  is not built: a folder holds them.
- **Filtering is the game's one search** (Stage 225): each typed word must match a word of the row.
- **D23**, claimed with the stage (0a, 1f, 55 and cd confirmed). 242 is the lean pass's L0, another session's.

## 4. Invariant D23

A journal's summary is its journal's. As a replay of it plays, its frames are the replay's. Where each level it names
was left, the replaying screen shows that level, of that identity, with its tutorial at that state and step
(`lab_tests.library`: a level played to its end, another begun, the free lab). Self-test: a summary with a level's
outcome, its frames or a level's identity changed, and a journal whose last screen's work was edited by hand to say
"complete", are each found.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | GAME_SPEC §13.14, D23 | done |
| 2 | `lab/library.hpp`; the screen's work at a level's edges and the mark | done |
| 3 | The library (`ui_library.cpp`), "next step", the C API | done |
| 4 | The Godot host: the folders, a replay opened where asked | done |
| 5 | Tests: `lab_tests.library` (5 cases: the summary and D23, its self-test, no record split, "next step", the library at a person's pace), GUT `test_the_replay_library_lists_a_folder_of_others_and_opens_one` | done |
| 6 | The user plays it | signed off 2026-12-06 ("Approved, land 243 and proceed") |

## Open

- Every journal is read whole when the list is made (start, a journal kept, a folder added). At 10 ms for 2 MB, a
  folder of fifty long sessions costs half a second at start. Stage 218's incremental reader (a little each frame)
  would spread it; not built.
- Several journals chosen at once, not a folder.
- A filter for rules (as published or not) by words only ("rules", "copy"); no switch.
