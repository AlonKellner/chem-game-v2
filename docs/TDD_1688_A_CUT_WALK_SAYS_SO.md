# TDD 1688: a walk cut by its limit says what it did not see

Tooling only: no behaviour of the lab, no record of an experiment and no row of `bench/smooth/` moves. The Judge's decision,
2026-12-28 03:00.

Main's smoothness walk (SM1) gives each experiment a time limit. In the whole walk before this stage (run 52168371311) ten were cut by it:
extraction, glassware, job, standard_addition, yield, ammine, solubility, separating_funnel, and the two with longer limits of their own
(Stage 1136), ksp and triiodide. A cut walk wrote nothing: the check said "no walk to read", what it had found was lost, and nobody
could tell how far it got.

## Measured

On the runners, four walks at once with a thread each, as main walks (run 52212959930, 311 runner-minutes):

| Walk | Seconds | |
|---|---|---|
| ammine | 3222 | whole |
| separating_funnel | 3687 | whole |
| solubility | 4335 | whole |
| yield | 5629 | whole |
| glassware | 6197 | whole |
| standard_addition | 8822 | whole |
| job | past 9600 | in step 17 of 20 |
| extraction | past 9600 | in step 23 of 52 |

ammine, separating_funnel and solubility end inside the old 4500 s here and were cut on main: a runner's pace varies. The 102 walks that
ended in run 52168371311 took 1976 minutes of walking together. hardness, conductivity, copper_ore and activity_series took 4033 to 4279 s: next to be cut.

Those cut at 9600 s were walked again in parts (run 52233892530; one thread, four at once), every part to its end:

| Walk | Parts, by steps (seconds) | Together |
|---|---|---|
| extraction | 1-12 (1023), 13-17 (5336), 18-23 (2950), 24-29 (5032), 30-35 (4257), 36-43 (4618), 44-end (6896) | 8.4 h |
| job | 1-12 (4257), 13-16 (4427), 17-end (5847) | 4.0 h |

extraction shows 12 rows in this run (made before Stage 1690): nine the record has, and three it has not (step 20 the screen's own,
29 funnel_3, 38 flask_1), behind the step where main's walk was cut; job none. The first walk of main in parts says which stand.

## What is built

| Phase | What | Test |
|---|---|---|
| 1 | `chem_tool smooth --seconds S` ends itself and writes what it found, with `cut`: the step, of how many, and how far into the play; a long walk says every ten minutes how far it is | a walk of effusion cut at 6 s, read by the check |
| 2 | `smooth_record.py check`: a cut walk is judged on what it saw; a row of a step it did not finish is not "gone"; it is never a pass and never written as a record; the last line names every experiment not seen to its end. `smooth_blame.py` takes a cut walk for no judgement | both self-tests |
| 3 | A limit by the measure: `tools/ci/walk_seconds.json` times 1.35, at least 4500 s, at most 10800 s. The measures are main's walk of 2026-12-27 and the run above. ksp and triiodide keep theirs until Speed makes them cheaper | self-test |
| 4 | `chem_tool smooth ID@A-B`: the steps A to B alone. `PARTS` names the walks cut so; their parts are read as one experiment, and one part cut, without a file or missing leaves the whole not clean | self-test; capillary in parts 1-2 and 3-99 found the whole walk's two rows, the same to the digit |
| 5 | `smooth.yml`: the shards `long1` and `long2` for the walks measured past 4500 s, four at most in one | self-test: every item once |

## A part finds what the whole walk finds

Walked whole and in parts on the runners (run 52234299332), capillary here:

| Experiment | Parts | Rows of the whole walk | Lost | Extra | Moved |
|---|---|---|---|---|---|
| capillary | 1-2, 3-end | 2 | 0 | 0 | 0 |
| galvanic_cell | 1, 2, 3-4, 5-end | 4 | 0 | 0 | 0 |
| seed | 1-3, 4, 5-end | 3 | 0 | 0 | 0 |
| syringes | 1-3, 4-end | 3 | 0 | 0 | 0 |
| yield | from 14 alone | 8 of its 12 | 0 | 1, see below | 0 |

A row at the seam is not lost: a part looks 60 frames past its last step, and galvanic_cell's step 5, seed's step 4 and syringes' step 4
have theirs in that second, found by both parts and counted once (`seams`). One difference is left, of a count that fails nothing: a whole
walk counts a change like one just found under that one, a part that begins after it does not know it and finds it again (syringes' step 4:
2 frames for 1).

A part's first frame has no looked-at frame before it, and yield from step 14 found a change of 118 there that the whole walk has not.
yield's step 13 walked alone looks at that same frame and does not find it. So a change in a part's first frame counts only
where the part before did not look at it to its end, or found it too (self-test).

## Cost

Main's whole walk before (run 52168371311): 892 runner-minutes, 4.6 h from its start to its end, and four or more of its walks cut.
After: about 1070 runner-minutes by the measured seconds, about 5 h, everything walked to its end but ksp and triiodide (they
may be cut still, and then say so). It is a forecast: the first walk of main after the landing is its measure. The schedule is
every 6 h; `max-parallel` stays 4.
