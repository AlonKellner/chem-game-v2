# TDD 1303: a supply asked for more than its circuit passes runs at its voltage (Stage 1303)

Asked by the inbox (2026-12-25), after Stage 1283 left it open: potassium iodide split between graphite rods with the supply
set to 1 A at 30 V ended unsolved, which since 1283 is an assertion (debug and sanitizer builds stop). A player can set it.

## 1. What was wrong

The law was right, and it has a solution. A supply is a constant voltage with its current held under its limit (Stage 139), so
where its electrodes cannot pass the current it runs at its voltage. Graphite's anode has one couple that oxidizes, iodine's, at
its limit: 0.846 A in Stage 1179's step 23. At 30 V the rest of the voltage, some 25 V, stands over that interface.

The solve did not get there. It moves an interface at most 4RT/F, 0.1 V, a round, and has a hundred rounds. With 1283's step and
2000 rounds the same network is solved in 259.

## 2. The mend

The hold on a step is a first caution, not the law: it doubles after each round it held whole, and halves with a step the
co-content's search halved, never under its first 0.1 V. The search on the convex co-content (Stage 1283) keeps a long step safe.
No limit moves: the tolerances and the hundred rounds are as they were.

| The step-23 network, rounds | 1283 | with the hold doubled |
|---|---|---|
| 0.3 A, 6 V | 30 | 23 |
| 1 A, 6 V | 25 | 56 |
| 1 A, 12 V | 81 | 25 |
| 1 A, 30 V | not in 100 (259) | 24 |
| 3 A, 30 V | not in 100 (253) | 23 |

At most 56 rounds in the twenty settings tried (0.05 to 3 A, 2 to 30 V).

Its cost, in instructions on the Mac (`check_pace.py --hold`), beside Stage 1283's build it starts from: battery 18.23 G against
18.56, electroplating 8.18 against 8.18, iodide_electrolysis 3.21 against 3.30, specific_heat 12.52 against 12.52. All six
experiments with a circuit are held to `data/pace.json`. Battery stands at 1.17 of its record and electroplating at 1.21 on both
builds: 1283 read 1.06 and 1.13 before main was merged into it, so that rise came with main's other stages.

## 3. The tests

- `test_circuit_solve.cpp` (Stage 1303): 1, 3 and 10 A asked at 12, 30 and 60 V: the current is the anode's couples' limit
  within a thousandth, the supply within 0.01 V of its setting, every node balanced. The limits were set before the run, after the
  probe above had been read.
- `game/test_supply_lab.cpp` (Stage 1303): the lab's bench at 1 and 3 A and 30 V for 20 s: no assertion, constant voltage said,
  less current than asked, everything conserved.

## 4. Records

The six experiments with a circuit, made again on the runners (run 51712071746), beside Stage 1283's: every reading within its
resolution, so there is no list for the user. All six digests move (the solve's last bits). Readings: battery 36 of 249, the most by
3.3e-7 of its resolution (pot1's pH); electroplating, galvanic_cell, iodide_electrolysis, nernst and specific_heat, none.

On main with 1283 landed (3a50de2f1), four of the six are byte for byte main's (electroplating, galvanic_cell, nernst, specific_heat);
battery's and iodide_electrolysis's digests are this stage's.

The lab's test, on the runners: asked for 1 A and 3 A at 30 V, the bench passes 0.868 A, constant voltage said, everything conserved.

## 5. Open

- **Graphite's anode past iodine's limit.** In a real cell water is oxidized there, and the carbon itself: oxygen comes, and the
  25 V over one interface does not stand. The table has no oxygen couple for graphite. It needs a measured exchange current and
  slope for oxygen on graphite, a data stage of its own: until then the current stops at iodine's limit, too low past it.
