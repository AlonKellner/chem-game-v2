# TDD 163: The pace floors under a gate's load (Stage 163)

GAME_SPEC §3 (Speed across the board, the floors). A stage that changes no behaviour of the game: no digest, no
record, no figure of `data/pace.json` moves; what changes is how `tools/check_pace.py` holds the floors and records
them.

## What was there

- **One run against one survey.** A `pace_<id>` entry ran `chem_tool pace` once and failed where its worst sample's
  CPU fell under half the record's. The record was one survey's, taken on a quiet machine.
- **Stage 160 (chem-game-v2-8d) found** that a quiet survey's floors fail under the gate's load: `pace_separate` and
  `pace_solution_heat` came to 0.47 of the record, against the 0.5 asked, in two gate runs in a row (the gate at
  `-j 12`). Their steps were the record's. Stage 160 recorded the CPU as the slowest of three surveys, by hand.

## Design (the user, 2026-12-03: "Record slowest + rerun", after consulting the redesign session)

- **The record is the slowest of several surveys** (`check_pace.py --record SURVEY...`, `recorded()`): each
  experiment's CPU figure, at each cap, the least of the surveys' (rounded as before); its steps the same in every
  survey, or nothing is recorded (the steps are the run's own: a difference between two surveys of one build is a
  determinism bug, and is named). An experiment incomplete in any survey is left out, as one incomplete in the one
  survey was. One survey records exactly what it did.
- **A run short in its CPU alone is run once more** (`judged()`): where every miss is the CPU's (at either cap), the
  entry runs `chem_tool pace` a second time and fails only if that run misses (anything: its CPU, its steps, an
  unfinished tutorial). A miss in the steps or an unfinished tutorial fails at once, with no second run. The 0.5
  share stays.
- **What it does not hide**: a slowdown the steps show (the algorithmic kind) fails at once; a slowdown of the CPU
  alone fails where it shows in both runs. What a second run can hide is a cost that shows under contention and not
  alone (a cache-sensitive change), judged acceptable by the redesign session and the user.
- Considered and not taken: a lower share for every run (0.4: it weakens the floor everywhere); a floor scaled by the
  machine's load (fragile); a floor in instructions retired (`lab::work_done`, nearly load-free; offered to the
  user, not chosen now).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 163.1 | The spec (§3); `check_pace.py`: `judged()` (the second run), `recorded()` (the slowest of several surveys, the steps alike); self-tests, each shown to fire on a broken rule; `pace_survey.py`'s usage | Done |
| 163.2 | The gate, the pre-land, the user's sign-off | Done (signed off: "Approved, land") |

## Verified

- `check_pace.py --self-test`: eleven cases of the second run (one run where within; two where the CPU alone is short,
  passing or failing by the second; one where steps are over, the tutorial unfinished or both steps and CPU short; the
  same at 100x's cap) and four of the record (the slowest of two, steps differing refused at either cap, an experiment
  incomplete in one survey left out, one survey as itself). With the second run removed five cases fail; with a
  second run after any miss, four.
