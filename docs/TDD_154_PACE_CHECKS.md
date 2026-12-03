# TDD 154: A pace sample checks as the screen does (Stage 154)

GAME_SPEC §3 (Speed across the board, the floors). Found by the refactor session's Stage 149 (its cost by the step's
parts, `docs/TDD_149_CORPUS.md`): `chem_tool pace`'s samples checked every invariant on every step. The user,
2026-12-03: "Mirror the screen". A stage that changes no behaviour of the game: every digest, and every pace record's
steps, stay.

## What was there

- **The screen checks one step a frame.** `Ui::frame` (`ui.cpp`) runs its frame's span with the lab checking the
  first step against every invariant and none of the rest, unless "check every step" is on (Stage 68).
- **A pace sample checked every step.** A sample is a lab copied by save and load (Stage 132), and a loaded lab
  checks by default; `sample` never said otherwise. Checking was half or more of a sample's cost in eight of twelve
  experiments the refactor session measured (titration 57 %, precipitate 50 %), so `data/pace.json`'s CPU and the
  survey's "22 of 69 under 10x" were of a costlier run than a player's.

## Design

- **A sample checks the first step of each frame** (`pace.cpp`'s `sample`): a frame at 10x spans the 10x step's
  cap (1/6 s of the lab's), counted from the sample's start; a step that begins at or past a frame's start is
  checked, the rest not. Checking changes no state, so a sample's steps are what they were, step for step.
- **The record again**: a survey (`tools/pace_survey.py`), `tools/check_pace.py --record`: the CPU's figures move, the
  steps do not. Stage 149's "check" share is now what a frame's one checked step costs (the redesign's T-CORE-2 brings
  it down).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 154.1 | `sample` checks as the screen does; the steps the same as the record | Done |
| 154.2 | The survey, `data/pace.json` recorded again, the documents; the commit gate, the pre-land, the user's sign-off | Done (signed off: "Approved, land") |

## Measured

**The survey** (2026-12-03, main at 6753c4fcd with this stage; `tools/pace_survey.py --jobs 6`, six side by side):
71 experiments, **6 under 10x** (22 of 69 with every step checked): ammine 0.6x (its washing: copper hydroxide forming
in the wash, 2,196 steps; the equilibria), alum 2.6x, bell_jar 3.2x (the equilibria, 89 %), copper_cycle 3.9x,
activity_series 7.1x, peroxide 9.0x. Past 10x now: the thermometer (15.8x), precipitate (12.5x), the titrations
(redox_titration 10.6x, vinegar 13.2x, conductivity 15.6x, antacid, standardise), buffer, ksp, quota, demo,
magnesium_oxide, combustion, yield, hardness. Every experiment's steps the same as its record, step for step;
`data/pace.json` recorded again (its CPU's alone moved). Where a frame's one checked step goes: up to 31 % of a sample
(conductivity), most often under a quarter.
