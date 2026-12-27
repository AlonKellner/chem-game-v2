# TDD 1660: the search for a reason stops at the first that serves

No behaviour of the lab, no record and no limit moves: `chem_tool shares` alone.

**What happened.** copper_cycle's shares were not measured after any land since Stage 773 moved them: each try ran into its limit (3 hours,
then 45 min since Stage 1643), twice a land, and its shares stood as pending. Stage 1643 put it down to a step waiting for ever. That was
wrong. Each run's line, printed on a runner (52124572150), said:

| runs | what | CPU |
|---|---|---|
| 1 | the lesson as it is | 15 s |
| 2 | every reason off: does not play | 19 s |
| 38 | each reason off alone: 5 stop it, so they are subjects | 20 s each, 93 s at most |
| 1 | every reason off but those subjects: does not play | 156 s |
| 33 of 34, when the 45 min were up | the same with each of the 34 left on in turn | some 215 s each |

The last row looks for the first reason, in the catalogue's order, whose being on lets it play. It was the second of the 34. The other 32 were
played for nothing: two hours of CPU.

| Phase | What | Test |
|---|---|---|
| 1 | `lab::shares::first_that_plays`: asked in order on its threads, none begun past one that plays; the same answer on any threads | `test_shares.cpp`, 1, 2, 4 and 8 threads |
| 2 | `measure` uses it. What the threads began past the answer is forgotten, so nothing hangs on their timing; what was spared still counts against the players' budget, so every experiment keeps the players it had | the experiments that search, held to their record on a runner |
| 3 | Each run's line: which reasons are off, its CPU, the lab's time, and why it did not play | |

The budget (1200 s of CPU) still counts a run at the cost of the lesson as it is, 15 s, where a run with most reasons off takes up to 240.
