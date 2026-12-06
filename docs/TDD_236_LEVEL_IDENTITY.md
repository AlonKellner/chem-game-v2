# TDD 236: A level as a challenge (Stage 236)

The roadmap's T-COM-1 (R-COM-1; `docs/roadmap/COMMUNITY.md` §3), GAME_SPEC §13.12, §18 D20. The user's words
(2026-12-06): "Playing a level as-is should not allow to change the rules, but the player may edit the level or a copy
of it to allow some things. In the future, think of levels as potential challenges - some people would want to know
if you solved it without changing the rules, so if you edited something they would know it's a different challenge
when they load it to replay."

## 1. What was there

- **A level's files travel with its replays already.** The screen's work (chem-screen/1, Stage 196) holds the bench
  as text (the entry's rules and seed joined, Stage 214) and its tutorial; a journal writes it after every lab placed
  and at its checkpoints (Stage 200). So a replay plays without the viewer's catalogue.
- **The screen knew its level by content.** `shown_now` matched the bench and tutorial against the catalogue; the id
  was never written.
- **Rules are held while a level is open** (D12): nothing in play turns one off. The author mode opens a published
  level's bench as a new one (kept only under a name of the player's, never a published id: Stage 220).

## 2. What this stage adds

| Piece | Where |
|---|---|
| The identity: SHA-256 over `chem-level/1\n` and the canonical JSON of `{"bench", "tutorial"}` (keys in order, no space; the tutorial `null` for none) | `lab/level.hpp`, `src/level.cpp`: `level_sha256` |
| Each catalogue entry's identity, and a copy's `from` | `Ui::Impl::Experiment::sha256`, `from_id`, `from_sha256` (`parse_catalogue`); the entry's `from` in chem-experiments/1 |
| The level shown and what it is to this screen's catalogue | `LevelView`, `LevelStanding` (Free, Published, Yours, Copy, Version, Unknown), `LevelView::said`; `Ui::level`, `Impl::level_view` (`src/ui_level.cpp`) |
| Recorded with its files | the screen's work's `level: {id, title, sha256, from?}` (chem-screen/1); read back as `level_record`, held while the files it was set with are shown |
| The replay says it | the replay's bar: "replay: NAME - TITLE: the published challenge" (or what it is) |
| A copy names its source | `Author::from` (set by the list's row and `Ui::author` from the entry: a published one itself, a copy its own `from`); `author_keep` writes `from` into the entry; the row's button "edit a copy" ("edit" for yours); the author's bar "authoring a copy of TITLE" and "a published level is not changed: kept under your own name, this copy is another challenge" |
| The identities from the shell | `chem_tool levels [--data DIR]` (`hosts/headless/levels.cpp`): "ID SHA256 TITLE" a line; ctest `chem_tool_levels` |

## 3. Decisions

- **The identity is the files', not the id.** Two ids with the same files are one challenge; a copy kept unchanged is
  the published challenge (the author mode writes items, so a copy's text is another even unchanged: in practice a
  copy is another identity).
- **In the screen's work, not the journal's `open` record** (the plan said `open`): the lab layer knows nothing of
  levels, and the files the identity is made from are the screen's work's already. Every replay's start and
  checkpoint carries it.
- **The identity is made again from the files** wherever it is read; the one recorded is kept as `recorded`, and one
  that is not its files' is said ("its files were changed after it was recorded"): a journal edited by hand is never
  the published challenge.
- **The order a replay's level is judged in:** its identity against the viewer's levels (published, then yours), then
  its `from` (an edited copy of X, where the viewer has X as it was copied), then its id (another version of X: the
  game's data changed since, or a copy of a version the viewer does not have), else a level the viewer does not have.
- **A copy's tutorial** (with Stage 234's `Author::tutorial`, kept as `NAME/tutorial.json`): the list's "edit a copy"
  and `Ui::author` give `author_open` the published level's tutorial too, so a copy carries it (merged after the
  sign-off, once 234 landed; `lab_tests.level`).
- **D20**, not D18 or D19: Stages 234 and 237 took them (a recording is its play; a text panel edits text and order only) as the stages ran.

## 4. Invariant D20

A level's identity is its files': the same bench and tutorial the same identity, made again from a journal's screen
work on any machine and the one it recorded; a rule, the seed, an item or the tutorial changed gives another; a replay
of a published level says "the published challenge", of a kept copy "an edited copy of" its source, of a level not in
the viewer's catalogue "a level you do not have" (`lab_tests.level`). Self-test: a journal whose bench was given
another seed by hand, its recorded identity left, is "another version", and the recorded identity is said not to be
its files'.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 236.1 | `level.hpp`: the identity, pinned (Python's hashlib over the same canonical text); `chem_tool levels` | done |
| 236.2 | The catalogue's identities and `from`; `Ui::level`; the screen's work's `level`; the replay's bar | done |
| 236.3 | The copy: `Author::from`, `from` kept, "edit a copy", the author's bar | done |
| 236.4 | Docs (GAME_SPEC §13.12, D20, roadmap, ARCHITECTURE, CHANGELOG); the gate; the user's sign-off | done (signed off 2026-12-06) |

## Open

- The replays' list in the menu does not yet show each journal's level: the replay library (T-COM-3) reads it.
