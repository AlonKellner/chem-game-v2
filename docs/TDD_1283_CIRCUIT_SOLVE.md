# TDD 1283: the circuit's nodal solve, held across its interfaces, searched on its co-content

## 1. The flaw

Stage 1179 (Stage 783's stack on today's main) failed the supply lab's split at 0.3 A (`test_supply_lab.cpp`'s 21st, Stage 155) at
step 23: J3, "a segment's current is not its potential's fall less its diffusion potential over its resistance". Its numbers, by a
probe of the merged build (run 51685157251): 0 A, a fall of 0 V, a diffusion potential of -1.93e-7 V, 1.566 ohm, and no terminal's
volts. The step's solve had failed, and `Simulation::conduct` pushed a record with no current and went on; J3 was its only sign.

The solve (GAME_SPEC §9), probed at that step (run 51686504114): 11 nodes, 20 branches, its worst node 12.0 A off where its largest
current was 11.7 A, after its 100 rounds. Main's build at the same step solved (run 51686526780), in 45 rounds; so did every other
step of both. What 1179 moved was a hydrogen couple's equilibrium by 0.16 mV.

Why, by a copy of the solve in Python fed the probed branches (it fails 1179's step and solves main's, as the C++ does):

- The first guess puts each metal at its first interface's equilibrium and every other node at nought. The cathode's metal and its
  terminal are then tied to the rest only by interfaces at their limits (slopes of 1e-15 to 4e-11 S) and by the supply at its
  current's limit (a slope of nought), and carry the supply's whole 0.3 A. Their Newton step is 1.5e8 V.
- The step was scaled so that no node moved more than 4 R T / F (0.103 V): by 7e-10, so the leads' 10 and 11.7 A were never mended.
- The line search judged by the residual's squares and, after 40 halvings with no fall, took the step anyway; falls at rounding's
  floor (1e-16 of 377 A²) counted as falls. The solve walked at rounding's floor until a slope crossed by chance; main's did at
  round 7, 1179's at round 84, and ran out of rounds.
- After that, the potentials a few volts from the first guess took a round each tenth of a volt: 35 of main's 45 rounds a step.

## 2. The mend

`circuit.hpp`'s `CircuitBranch` and `solve_circuit`: the nodal solve apart from `Simulation::conduct` (a test can give it a network);
`src/circuit.cpp`:

- **The step is held across what reads it**: no interface's or diode's voltage moves more than 4 R T / F a round (their
  exponentials are what the limit was for). A node's own potential is not held: a part of the network tied to the rest by nothing
  that conducts moves whole.
- **The line search is on the co-content.** Every branch's current rises with its voltage (a resistor's; a supply's `-amps
  tanh((volts - dv) / (ohms amps))`; a diode's; an interface's Butler and Volmer capped both ways, J2's, its exponentials' clamp
  flat beyond), so the network's co-content is convex and the residual f is its gradient. A step d = (J + floor) \ f has f · d >= 0;
  it is halved while the residual at its end is against it, f(next) · d < 0 (it passed the least along it). No integral is needed,
  and a flat plateau of the squares does not stop it.
- **A round with no step ends the solve** (40 halvings that each pass the least: rounding's floor), judged then by Stage 155's
  stalled rule, as before. No step is taken that does not fall.
- **A circuit left unsolved is an invariant's failure**: `CHEM_ASSERT` (debug builds stop; release reports through the error sink
  and goes on with no current this step, as before).

No limit moves: `CURRENT_TOLERANCE`, `CURRENT_SHARE`, `CURRENT_STALLED`, `NEWTON_ROUNDS` and `NEWTON_FLOOR` (10⁻⁹ S, the step's
direction only) are as they were. Levenberg and Marquardt's damping was tried first (raised tenfold where a round finds no fall of
more than 1e-9 of the squares): it solved the step, but on a sweep of 150 networks of this shape (the supply 10 mA to 3 A, 1 to 12 V,
each couple's equilibrium within 10 mV and its exchange current within tenfold) it failed 15 (the node-held solve 17), and never
needed raising once the line search was on the co-content.

| Phase | What | Test |
|---|---|---|
| 1 | `solve_circuit` apart, the branch in the header | the gate, every circuit test |
| 2 | the step held across interfaces and diodes; the search on the co-content | `test_circuit_solve.cpp` (Stage 1283) |
| 3 | an unsolved circuit asserted | every debug and sanitizer run |
| 4 | the records | §4 |

## 3. The tests

`test_circuit_solve.cpp`, its limits set before it ran:

- Stage 1179's step 23 as probed, every bit (run 51692363759: each branch to 17 figures, its rods' temperatures too): solved; the
  supply passes its limit's current within a millionth, and the leads carry it; every node balanced within 1e-10 of it.
- The same network at every setting of its supply from 50 mA to 1 A and 2 V to 12 V: solved within a hundred rounds.

On main's solve (the same tests with this stage's step and search taken back out: run 51693616315) both fail: the step-23 network
is not solved, and nor is 1 A at 12 V. With this stage's (run 51692310936, before the probe's 17 figures; again in its gate): both
pass. The Python copy: the step-23 network in 30 rounds where main's took 45.

## 4. Records

The six experiments with a circuit (battery, electroplating, galvanic_cell, iodide_electrolysis, nernst, specific_heat) made
again on the runners; copper_cycle and activity_series (no circuit) checked beside them.

Made on the runners (run 51696153236), every reading within its resolution; no list for the user:

| Experiment | Digest | Readings moved | The most, of its resolution |
|---|---|---|---|
| battery | moved | 36 | 4.2e-5 (pot1's conductivity, 17737 uS/cm, steps 6 and 7) |
| electroplating | moved | 27 | 5.1e-5 (the beaker's conductivity, 145987 uS/cm) |
| galvanic_cell | moved | 0 | |
| iodide_electrolysis | moved | 0 | |
| nernst | moved | 0 | |
| specific_heat | the same | 0 | |
| copper_cycle, activity_series | the same | 0 | |

Pace (`make pace-hold LOCAL=only`, the Mac, before the records): 6 of 6 held to `data/pace.json`; of their records battery 1.064,
electroplating 1.126, galvanic_cell 0.995, iodide_electrolysis 1.04, nernst 1.0, specific_heat 1.096.

## 5. Open

- **A demand past every couple's limit**: the supply lab's split at 1 A and 30 V, or 3 A at 30 V, is not solved by either solve
  (the Python copy).
  Graphite's anode has no couple past iodine's anodic limit (1260 A/m², 0.81 A over its rod), and no oxygen's; the voltage it takes
  lies past the exponentials' clamp (300), a step of 0.1 V a round. Whether graphite wants water's oxidation is the chemistry's
  (T-CORE-18's owner); the solve now says so, by its assertion, where before it passed no current.
