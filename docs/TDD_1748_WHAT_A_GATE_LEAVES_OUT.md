# TDD 1748: what a gate leaves out is said, and six more walks are walked in parts

Tooling only: no behaviour of the lab, no digest and no row of `bench/smooth/` moves. The Judge's decision, 2026-12-29.

A branch's gate leaves out the tests over its time limit, and so does the train that lands it. Stage 1673 changed the hand's rounds and
landed with three such tests broken (`puzzle_help.8`, `kept.1`, `kept.2`), found on main within hours.

## What is built

| Phase | What | Test |
|---|---|---|
| 1 | `make ask` warns, and never refuses, where a stage changes the hand's, the pour's or the frame's rounds (`ask_gate.HAND`: `ui.cpp`, `ui_controls.cpp`, `hand.cpp`, `hand_player.cpp`, `lab_pouring.cpp`): how many tests over the limit its gate left out, to run on purpose and name | `ask_gate.py --self-test` |
| 2 | A gate's line on what it left out said "a train or main runs them". A train leaves them out too: it says main alone does | `test_gate_cache.py` (the line's other words) |
| 3 | ksp, triiodide, precipitate, copper_ore, vinegar and buffer are walked in parts (Stage 1688's `PARTS`): each was cut by its limit in main's walk 52483729929. The shard `long`, with two hand-set limits, is gone | `smooth_record.py --self-test`: every item once, four at most in a long shard |
| 4 | The walk names the tutorials it does not see since no experiment has them: pour_apart, puzzle 1's guidance (`reported:1798416443`) | the same |
| 5 | `make inbox-rule PLACE=7,11-13`: one ruling on several places, each held to all it is held to alone; nothing is ruled where one of them waits for none | `review_gate.py --self-test` (`grouped`) |
| 6 | A place whose text changed after a ruling is shown with that ruling, and with the text it was given on; it is pending all the same | the same (`ruled_once`) |
| 7 | `make ask` names every picture of its evidence made before the branch's last change to `native/` or `engines/` (their tests apart), in the ask; it never refuses (the Judge, 2026-12-29: Stages 1685 and 1722). A copy made later without its date counts as new, and the changes to `data/` are not looked at | `inbox.py --self-test` (`self_test_1748`) |
| 8 | A ruled place in the stage's own lines whose text changed comes back with what stands there now, followed from the commit its ruling was asked at; before, it came with nothing, and `no_less` had nothing to compare (the Judge, request 1989). Not found: `no_less` is refused, saying so | `review_gate.py --self-test` (`changed_since_ruled`) |

## Why Stage 1722 needed five ruling requests

Requests 1969 to 1973, 13 places. The first five were found in one round. All the others followed from a mend: 6, 7, 9 and 10 are 3, 2, 4 and 5 with
their text changed, 8 is 6 changed again, and 11 to 13 are the rest of place 2's reading, deleted as its refusal ordered. They were not missed in the first round: they stood then
(place 2 read `(void)most_open;`). So the first round is left as it was, and what is built is phases 5 and 6.

## Two ways not taken, measured

**A pick by the map.** The rule, written before any number: of the tests left out, the 20 that run the rarest of the lines a stage changes. The
bar, set by the Judge before the numbers: 1673's three among them, then the reds that earlier stages left on main.

| Stage | Red on main after it | Rank |
|---|---|---|
| 1673 | puzzle_help.8, kept.2, kept.1 | 1, 5, 6 |
| 1345 | alum_lab.4 | 8 |
| 890 | layers_boil_user.3, layers_boil.1 | 49, 51 |
| 1575 | verify_golden.flames | 64 |
| 779 | drop_body.3, plume_bugs.2 | 104, 113 |
| 1393 | puzzles_1301.2 | 209 |
| 1412 | recorder.1 | not in the map |

It names 1673's three and 1 of the 8 others, for 33 to 72 runner minutes a stage. It was not tuned. It is flattered: the map is of 2026-12-29
(289667b99), not of each stage's day, and tests with no measured time were ranked only where they were one of the reds. That each of the older eight was
left out at its own gate was not checked.

**A sister of `make kernel-check`**, every long lab test where the hand's files change: 268 tests, 518 runner minutes for the 226 with a measured
time (not run; the longest alone is 11 minutes). By its files it would have run 6 of the 11. Main finds them within hours and the owner mends
forward, so it is not built. What would change that: three more lands within a week whose reds on main were tests left out so, counted in the
error ledger.

## The parts, measured

| Walk | Its parts, by steps: seconds on a runner |
|---|---|
| buffer | 1-9: 1388, 10-end: 1520 |
| copper_ore | 1-21: 1445, 22-end: 1223 |
| ksp | 1-13: 1605, 14-19: 1837, 20-20: 1678, 21-21: 10800, 22-22: 5267, 23-25: 2823, 26-end: 2997 |
| precipitate | 1-2: 1081, 3-end: 1424 |
| triiodide | 1-14: 2679, 15-20: 2851, 21-26: 2556, 27-32: 1512, 33-34: 3051, 35-40: 2978, 41-42: 1492, 43-end: 3242 |
| vinegar | 1-8: 1071, 9-end: 972 |

Each part named here was walked to its end (runs 8c8d6f1aa, 0ad39b273 and 8d35e5199 of this branch) but ksp's step 21: it gets 6 s of the screen's
walked in 3 h, so its walk is cut there and says so; 10800 is its limit, not a measured time (the ledger's `reported:1798578697`, Speed's).
triiodide from step 41 on was walked as one part, 4685 s; its two parts are that walk split by when each step began. ksp and triiodide's
times before (867 and 1306) were of walks that had been cut.
