# Stage 1852: a settled layer is judged at its own pressure (T1)

Found by Year1 (2027-01-02) on the bench of puzzle 31: 46 g of water under 15 g of cyclohexane on a burner at 0.3 stops the lab near 92 °C, less than two
minutes in: "T1: step 836: transform 138 settles a cell to less entropy, by 1.36e-07 J/K". Any flame, quartz or glass, salt in the water or none. Anyone
may do it in the free lab.

## 1. Why

The water is a layer under the oil, whose weight is a head of 103.6 Pa on it (Stage 428). Its chemistry stands at the room's pressure and that head: the joint
solve, and every affinity. Its `entropy` stands at the top's pressure, without it, so that a head that changes between steps moves no entropy (T2). T1 held a
cell settled by its solve to that entropy. The solve's answer there condensed 23 umol of steam, and the entropy's slope at it was -8.5e-3 J/(mol K): R ln(1 + 103.6 / 101325)
is 8.5e-3. So the answer is the balance at the layer's pressure, and T1 asked for the one at the top's, 12 mK cooler.

Stage 428 had written that the entropy lost so is of second order. It is, and past T1's nJ/K where much steam moves. Builds to 2026-12-24 05:49 run it, those from 12-25 10:19 stop: between
them each layer came to boil at its own boiling point (Stage 1192) and a little liquid got a trace's room (Stage 712). Which of them first brought a
cell there was not looked for: the fault is the check's.

## 2. The mend

`head_potential` (`thermo.hpp`): what a layer's head adds to its potentials over all it holds, J: each condensed species' `potential_over`, each gas's
R T ln((p + head) / p), as the solve and the affinities have them. `check_T1` takes its change over T off the entropy gained. No tolerance is changed; with no
head it is as it was. T1's other half, a reaction's own affinity, read the head already.

It is tighter, too: until now a settling away from the balance, toward the top's, passed.

Nothing of the simulation is changed: no digest moves.

## 3. Tests

- `test_head.cpp`: 5 mol of water and its steam under 2 kPa of head. Settled from either side, no loss; past the balance, or away from it on either side, a loss.
  On main's T1 three of these fail: one false alarm, two wrong ways let through.
- `test_oil_on_water_boils_1852.cpp`: the cup, and with salt water, seven minutes with every check on. Main stops within its seventh wait of 15 s.

Played by script for 15 minutes as well: 3, 15 and 60 g of cyclohexane, with iodine in it, and puzzle 31's bench.

## 4. Left

- 3 g of dodecane on 46 g of water goes past this fault and stops some minutes later on another (P1, water's vaporization off by 3.4e-4 J/mol, step 1521). On main it stops on T1 first. In the error ledger, for Chem.
- `below_cell` and the dry solve's `gains` still compare entropies at the top's pressure. They choose between two answers and can at worst leave
  the rounds to go on; changing them would move records.
