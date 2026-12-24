# TDD 1071: a node with no slope is closed alone, and Newton goes on

GAME_SPEC §6 (the closure of joined vessels). Main's pace hold failed at 63c86248b after Stage 992: `syringes` at 100x, its dearest lab minute 1.39 of its record
(Watch). No limit is raised and Stage 992 stands.

## The cause

- One step of the twelve in "Push one" (the pair of air syringes; 0.08 s) took all of it: 98.9 M instructions against 13.9 M, 1,874 evaluations against 139
  (Pack's counts, step by step). Stage 780, unrelated, tipped the same step.
- In it the hose's gas stood over both its syringes' pressures and gave all it holds either way. What it leaves over is then the same at any pressure of its own: a
  residual of 3.77 mL, its slope nought.
- Newton has nothing to go by there. The rescue closed every node in turn, the plungers after the hose, against pressures not yet theirs; nothing came shorter, and it
  gave up. `close_pressures` took the plungers' moves by degrees: nine stages, every one failing on the same node, some 1,300 evaluations. The nested solve then found it.
- It is no new failure: without 992 the same happens at 10x. Which step falls into it is a hair's matter; a picometre of a wall's length moved it to 100x.

## The mend

`close_newton`: where no step lowers the residuals, the **flat** nodes are closed first and alone, the others left where they stood, and Newton goes on from there. A node is
flat where, by its own slope, its whole pressure would not close it. Where that lowers nothing, all is as before.

Closing them at each iteration's start instead was tried: 221 M at 100x against 210 M, and more solves by degrees. Not taken.

## Measured

| `syringes`, the dearest lab minute, M instructions | main | mended | limit |
|---|---|---|---|
| at 100x | 283.5 | 202.2 | 255.1 |
| at 1x's cap | 1,035 | 879 | 1,426 |

In the trial build with Stage 992's rule off, 100x read 202.6 M against 209.8 M with it: the edge is gone from there, not moved.

**The test** (`test_closure.cpp`): forty pushes, each a microlitre off the next, at steps from a hundredth of a second to one. Before: 20 of 40 left to the nested solve. After: none.
The jerked hands' tests pass, no solve left short.

**Not mended**: a solve is still taken by degrees now and then (72 in those forty pushes, 71 before), at some 40 to 110 evaluations. The nested solve still serves some of the jerked
hands' solves on water.

## The records

Every experiment was run on GitHub's runners: no reading moved beyond its resolution (113,456 of 101 experiments), and in one alone did any reading move at all,
`thermometer_ideal`, its pressure by 0.006 of its resolution. **Its record alone is made again.** 85 others' digests differ from main's records with every reading as it was. That is not
all this stage's: nine were made with main's own build (63c86248b), and all nine part from main's records, eight of them (`boyle`, `buffer`, `charles`, `dilution`, `henry`,
`ksp`, `rate`, `syringes`) equal to this stage's digest for digest. A record may stand so far behind its build (GAME_SPEC §20, "the same run"), and changed here each would be made again by
every train that carries it, so they are left as main has them. `syringes` is the same on this Mac and on the runners, digest for digest. The two sessions' records are unchanged.
