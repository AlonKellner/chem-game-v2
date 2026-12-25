# Stage 1478: a spill takes its share of the solution's own volume

Found by Critic (2026-12-25, the review ledger's C-19), by a fuzzer of random benches (`review/critic/fuzz`, seed 57).

## 1. Why

A rigid cell that holds more than its volume and its brim spills the excess: a share of its solution, the excess over the
solution's volume (GAME_SPEC §6 Overflow; Stage 27). `Simulation::spill_out` took that volume as the larger of two
readings, the solution's (`fill.condensed` less its solids and its walls) and its liquid's alone:

    solution = max(fill.condensed - solids - walls, liquid)

A solution is larger than its liquid alone when its solutes' volume is above nought, and the first reading is taken. Where
their volume is below nought the solution is the smaller, the second is taken, and the share is too small by their ratio:
each round of the overflow leaves that part of the excess in the cell. Aluminium sulfate's ions are such (Al3+ -45.3
mL/mol in the data): at 0.32 mol/kg the solution is 0.56 % smaller than its water. Three rounds (Stage 411) leave
0.0056^3 of a step's excess, 1.8e-7 of it, where the overflow means to leave a ten-billionth of the volume under: past a
step's excess of some 0.04 mL the cell is over its brim and V2 fails.

In the lab (the fuzzer's seed, reduced): 341.6 g of water with 0.108 mol of aluminium sulfate poured, all of it, into a
50 mL beaker: "V2: step 239: rigid cell 6 of 7.45539e-05 m^3 holds 8.03215e-05 m^3 of solids and liquids". Water, sodium
chloride at 1 and 5 mol/kg, magnesium sulfate, sucrose, and aluminium sulfate at 0.03 mol/kg passed.

A debug build stops there; a release build reports it and goes on with a beaker a hair over its brim.

## 2. The mend

`sim.cpp`, `spill_out`: the solution's own volume where it is known (above nought), its liquid's alone only where it is
not. A share of a solution is that share of its volume (at one temperature its volume is of the first degree in its
amounts), so one round then takes the excess, as it does for a solution larger than its liquid; the second and third
are Stage 411's, for the temperature a spill leaves.

No data moves. GAME_SPEC §6 Overflow says which volume the share is of.

## 3. Tests

`test_brim.cpp`, "a solution smaller than its liquid alone ... poured past a beaker's brim spills to it: V2 held": the
lab's case in the kernel (a 74.55 mL cell with a 5.77 mL brim, a drain of 10 mL/s, 2056 steps), every invariant on every
step, and the cell left within a billionth under its volume and brim; sodium chloride beside it. Written first: on the
old arithmetic it fails at the first step that overflows ("step 484: V2 ... holds 8.03239e-05 m^3"). With the mend both
end at 80.32390 mL of 80.3239 (to the eleventh figure). The 17 cases of the brim, the expansion and the drain pass.

## 4. Records

A solution larger than its liquid alone spills as it did, to the bit (the first reading was already taken). An experiment
that spills a solution whose solutes' volume is below nought would move; the gate and the records check say whether any
does, listed here.

## 5. Beside it, not this stage

Aluminium sulfate's own volume in the game looks wrong (a 10 % solution's density about 1 % over the handbook's): the
ledger's lead under C-19, to be held to a fetched source before it is a finding.
