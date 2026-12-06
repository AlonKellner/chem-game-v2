# TDD 238: The settings (Stage 238)

The roadmap's T-COM-2 (R-COM-2; `docs/roadmap/COMMUNITY.md`), GAME_SPEC §13.13, §18 D22. The user's words
(2026-12-06): "local feature toggles". Their answers when the stage began:
- the GPU knob (graphics quality, R-GPU-1) comes in a later stage;
- the rule switches work in the free lab and the player's own levels, and are locked, with "edit a copy", in a
  published one;
- the player's name comes in this stage, written into each journal's header.

## 1. What was there

- **The host's `settings.json`** (Stage 205, 206) kept only the export panel's formats and the last folder saved to.
- **The thread and the governor** were environment variables (`LAB_THREADED`, `LAB_GOVERNOR`).
- **The journal's question** (Stage 200) was asked at every close where something was done.
- **A level's rules** (Stage 214's limits; "rules" on the screen since Stage 231) came from its file and its
  catalogue entry, and were held while it was open. Only the author mode changed them, and only in a file.
- **No name**: the journals carried none (Stage 231 retired the student id).

## 2. What this stage adds

| Piece | Where |
|---|---|
| The preferences as one format, `chem-settings/1`: `player`, `threaded`, `governor`, `journals` (ask, always, never), `export_formats_off`; the host's own `folder` | `schema_tables.cpp` (`settings()`), `data/schema/chem-settings-1.json` |
| The screen holds them, checks a file given it, and says when the panel changed them | `Ui::settings`, `set_settings`, `take_settings_changed`, `player`; the C API's `cg_ui_settings`, `cg_ui_set_settings`, `cg_ui_take_settings_changed` |
| The panel: the experiments list's third view, "settings" beside "replays" | `src/ui_settings.cpp` (`settings_press`, `type_settings`, `settings_rect`, `paint_settings`); locate ids `menu:settings`, `settings:name`, `settings:threaded`, `settings:governor`, `settings:journals`, `settings:format:F`, `settings:edit_copy`, `settings:rule:KEY` |
| The player's name in each journal's header | `Journal(host, lab, player)`, chem-journal/1's `player` |
| The rules set from the panel, each a cycle of values: the debug panel, readings, sensing, the cards' values, the report's truth, the clock's most (none, 1000x, 100x, 10x, 1x) | the lab's command `rules {limits}` (`cmd_rules`: a file's limits but `supplies`, which stay the lab's; sets `instruments` from `readings`); `Impl::set_rule` |
| The host applies what is its own | `ChemLab::read_settings` (chem-settings/1 to the screen; a Stage 206 file's formats read as before), `keep_settings` (whenever the screen says they changed), `apply_settings` (the thread, the governor; the environment variables still turn either off), the close's and a leftover's journal question answered by `journals` |

## 3. Decisions

- **A rule set is a lab command**, not a screen setting. `sensing` and `readings` change what the lab reads and
  are digested, so a replay must set them again: the command is journalled like any other (D22). The screen's
  bench takes the rules too, so a reset keeps them.
- **Where rules may be set:** the free lab, a level of the player's own, any copy or version, and an **open bench**:
  a published level with no tutorial ("The lab, free", "Mercury", "Layers" and three more). An open bench has no
  goals, so there is no challenge to hold; locking it would leave the free lab in the list with no rules to set.
  Only a published challenge (a level with a tutorial) holds its rules, with "edit a copy" beside them.
- **A level whose rules were set is an edited copy of it** (§13.12). Its files are no longer the level's, so the
  screen records it as `level: {id, title, sha256, from}`: `from` is the level itself, or a copy's own source. Its
  replays say "an edited copy of X", never "the published challenge".
- **The lock is the screen's.** The lab's `rules` command runs wherever it is given, so `chem_tool`, a journal or a
  test can set rules on any bench. What a published challenge holds is the panel.
- **`folder` stays the host's.** The screen's settings leave it out and the host adds it when it writes the file.
  The schema test that every declared key is read now also scans the Godot host (`test_schema.cpp`).
- **The name is read at the next launch.** A journal's header is written when it opens, so a name typed during a run
  goes into the next run's journals.
- **A land's twin that fails is not its verdict** (`tools/land.py`, `ci_verdict`). The first pre-land pushed a merge
  whose CHANGELOG held a second header (`changelog_form`). The fixed merge differs by its CHANGELOG alone, so it was
  taken as that merge's twin (Stage 193) and inherited its failure. Now a twin whose run fails while it is waited for
  sends CI to the merge itself (the self-test's case).
- **D22**, claimed with the stage number (with 0a: D21 is Stage 240's).

## 4. Invariant D22

A rule set in the settings is the lab's and its journal's. Set in the free lab, the lab holds it (its view and save,
`sensing` in its digest), the screen's bench takes it, and the journal replays to the same digests. In a published
challenge the panel changes no rule, and the level stays the published challenge (`lab_tests.settings`). Self-test:
a journal whose `rules` commands were taken out by hand replays to another digest, where `sensing` was set.

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | GAME_SPEC §13.13, D22 | done |
| 2 | The lab's `rules` command; chem-journal/1's `player`; chem-settings/1 | done |
| 3 | The panel (`ui_settings.cpp`), the screen's settings, the C API | done |
| 4 | The Godot host: read, keep and apply; the journals' question | done |
| 5 | Tests: `lab_tests.settings` (5 cases, at a person's pace), GUT `test_the_settings_panel_is_kept_and_answers_the_journals_question`, the formats test on chem-settings/1 | done |
| 6 | The user plays it | signed off 2026-12-06 ("Approved, land 238 and proceed") |

## Open

- Graphics quality (R-GPU-1's switch) is the next settings stage.
- A name typed is in the next run's journals, not the one already open (see Decisions).
