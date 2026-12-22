# TDD 712: a liquid's trace held by its room (Stage 712)

Stage 692 made specific_heat's play at 100x dearer: 556 steps where 680 took fewer, 45 in its dearest frame. Stage 703
found why (`docs/TDD_703_WALL_VAPOUR_PACE.md` §2): at "Speed up time" dew forms in the empty measuring cylinder, about
0.2 µg growing to 0.5 mg. Stage 256's rule holds a liquid under 1 % of its cell's matter to 2 % of that 1 % a step. The
cylinder's matter is 0.08 g of air, so the dew may change by about 15 µg a step, and the whole bench steps at 0.07 s.
No reading resolves that dew: the balance reads 0.01 g, the cylinder's marks a millilitre.

The user chose (2026-12-22, inbox request 198 B) a stage that holds such a trace against what a reading resolves, its
design asked first. The inbox chose its design on the user's behalf (request 216, A): one general rule, the larger of
the cell's matter and the liquid its room would hold. Its terms: keep the test, the cylinder's dew at 100x within its
resolution of the 10x answer in fewer steps; report what it does to specific_heat's pace; digests move, land first and
approve after.

**Status: built.**

| Phase | What | Status |
|---|---|---|
| 712.1 | The trace's measure: the larger of the cell's matter and the liquid its room would hold (kernel) | Done (§1) |
| 712.2 | Its test: the cylinder's dew at 10x and 100x (`test_specific_heat_lab.cpp`) | Done (§2) |
| 712.3 | Its records and sessions made again; the readings that moved | Done (§3) |

## 1. What changed

`Simulation`'s guide (`sim.cpp`, `trace_floor`). A liquid's trace was measured against its cell's matter, in quanta. It is
now measured against the larger of that and `room_holds`: the liquid the cell's room would hold at the liquid's molar
volume. The room is a column's volume where the cell has one, else a rigid cell's own volume, else nothing (a cell with
no room of its own keeps the old measure).

- A full vessel: its matter is about what its room holds, so its trace is held as before.
- An empty 100 mL cylinder: 1 % of 100 g, so its dew may change by 20 mg a step, not 15 µg.
- A solid's trace and a dissolved species are untouched.

The design's other choices (request 216): B, a trace held by what the vessel's readings resolve, would give the kernel
the lab's instruments and break the layers; C, a trace held only through the heat it moves, would leave a trace a
reading does resolve unheld.

## 2. The test, and specific_heat's pace

The test follows specific_heat's tutorial to "Speed up time", then runs two copies ten lab seconds, at the 10x and the
100x step's cap, and reads the cylinder's liquid water (`converge_readings`, "cylinder water l g").

| Cap | Steps | The cylinder's water |
|---|---|---|
| 10x | 63 | 0.750 mg |
| 100x | 19 | 0.471 mg |

The two differ by 0.28 mg, a 36th of the balance's 0.01 g. The test holds them within it, and 100x to fewer steps than
10x (at 10x's cap no run takes fewer than 60).

At 100x the dew is again what Stage 680 drew (0.471 mg; 10x 0.725 mg). Stage 692's shorter steps brought it to 0.582 mg,
nearer the 10x answer; this stage gives that back, as no reading resolves it.

specific_heat at 100x, the whole play (`CHEM_PACE_STEPS`, a local probe):

| | 692 | 712 |
|---|---|---|
| Steps | 556 | 365 |
| Steps in its dearest frame | 45 | 31 |
| The dearest frame | step 12 (the dew) | step 15, "The lump into the cup" (the bath's nitrogen 26, oxygen 3, the cap 1) |

## 3. Records

`make records` and `make sessions` on 3deef6b97. Seventeen golden records moved (solution_heat's readings alone); the sessions (demo, pressure) did not.
Thirteen moved within their readings' resolution. Four have readings beyond it, listed for the user (`make approvals`
46-49; land first, approve after):

| Experiment | Readings moved | Beyond | The most |
|---|---|---|---|
| triiodide | 5109 | 64 | funnel_2's conductivity, steps 13-43: 139.7 -> 175.9 µS/cm (41 resolutions); its water 0.116 -> 0.147 g (3.1) |
| magnesium_oxide | 94 | 2 | the crucible, steps 17-20: 401.5 -> 400.7 °C (8.2) |
| separating_funnel | 516 | 6 | the funnel's conductivity, steps 6-13: 231.4 -> 234.9 µS/cm (2.95) |
| partial_molar_volume | 119 | 5 | the flask's water, steps 4-6: 76.957 -> 76.942 g (1.46) |

triiodide's funnel_2 is a drained funnel holding about a tenth of a gram of solution: a trace by its room now (under
1 % of what its room would hold), so it may change by more a step, and the drained amount, and so its
conductivity, moves. That residue is what request 216's C warned of: a trace a reading resolves (a conductivity probe
reads a few drops). It is listed for the user, not held back.

The pace records (`make pace-parts`, `make times-record`) were made again; specific_heat's ceiling stays 703's.

## 4. Open

- None of the stage's own.
