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

**The other caller measures the same way.** `spill_out` has two callers: `overflow`, whose excess is already the
solution's own volume over the brim, and `run_off`, a wall's wet film over its hold, which measured what the wall held
by its parts (each liquid's molar volume). The two measures on the two sides of one division were hidden by the old
rule's "larger of the two". With the share taken of the solution's own volume and the excess still measured by parts, a
film smaller than its parts by more than its hold (ethanol and water: up to 3 % under the two apart, on a hold of 1e-12
m^3) had an excess larger than itself: the spill took all of it and left the wall dry. `run_off` now measures what the
wall holds as `fill_of` does, as the spill does: the hold is the film's own volume.

No data moves. GAME_SPEC §6 Overflow says which volume the share is of.

## 3. Tests

`test_brim.cpp`, "a solution smaller than its liquid alone ... poured past a beaker's brim spills to it: V2 held": the
lab's case in the kernel (a 74.55 mL cell with a 5.77 mL brim, a drain of 10 mL/s, 2056 steps), every invariant on every
step, and the cell left within a billionth under its volume and brim; sodium chloride beside it. Written first: on the
old arithmetic it fails at the first step that overflows ("step 484: V2 ... holds 8.03239e-05 m^3"). With the mend both
end at 80.32390 mL of 80.3239 (to the eleventh figure). The 17 cases of the brim, the expansion and the drain pass.

`test_brim.cpp`, "a wall's film of ethanol and water, smaller than the two apart, runs off to its hold and keeps it: the
wall is not left dry": a ring of glass wet with 2 uL of ethanol and water, one to one by moles, over a hold of 0.02 uL,
its spill a pool; three steps, every invariant, and the film's own volume (`fill_of`) the hold within 0.2 %. Written
after the gate's failure below, before the mend was built. With the run-off's old measure (the same binary, by a switch
taken out before the commit) the film is nought after the first step, on each of the three (`0 == Approx(2e-11)`): the
wall left dry. With the mend it passes, and the brim's 11 cases with it (5637 assertions).

## 4. Records

A solution larger than its liquid alone spills as it did, to the bit (the first reading was already taken).

**The gate's first run failed on `mixtures` alone, and the fault was this stage's** (run 51859506167 on fd7610f418: 143
readings moved, the most by 33.4 resolutions: the ethanol tube's conductivity at steps 12 and 13, 0.000687637 to
0.000572870 uS/cm; its water 0.1405 to 0.0843 g). Traced with a build that printed every spill under both rules
(the old rule by a switch, the same binary): the experiment's spills are five cells' (three tubes' and a flask's
overflow, and one wall's run-off), and four of the five were the same under both rules to the third figure (0.5645 and
0.5651 mL, 0.1426 and 0.1439, 0.0423 and 0.0424, 0.0980 and 0.0982). The fifth, the ethanol tube's wall into its
liquid, was not: 1505 spills of 0.927 mL in all under the old rule, 952 of 0.877 mL under the new. That wall's film is
ethanol and water (its own volume 0.969 to 1.000 of its parts'), its hold 1e-12 m^3; from its second spill on, the
excess by parts (6.74e-11 m^3) was more than the film's own volume (6.68e-11), so the new rule took the whole film where
the old left the hold, and the wall, dry every other step, ran off half as often and twice as much (1.34e-10 m^3 a
spill). That is the mismatch of §2, mended there.

**With the mend `mixtures` is within its resolution of main's record**, made again on the runners on the stage's merge
with main (37ab1e2e05; run 51877059244, its strict play ok, 30 gestures): 124 readings moved, the most by 0.208 of its
resolution (the bath's water at steps 11 and 12, 138.4167739 to 138.4146964 g against 0.01 g; at step 10 by 0.185; every
other by 0.0101 or less: the bath's ethanol at step 10, 0.001776588515 to 0.001675982803 g, the fifth's water at steps 11
and 12, 6.162929795 to 6.163016453 g), and one reading is new: the bath's carbonate at steps 11 and 12, one quantum
(6.0008e-11 g against 0.01 g), where it had none. The wall runs off 1505 times again (the probe build of before the
merge). What moves it: the wall keeps its hold by the film's own volume, not by its parts (up to 3 % more of 1e-12 m^3).
The record is made again (a moved reading within its resolution): `mixtures`.

## 5. Beside it, not this stage

Aluminium sulfate's own volume in the game looks wrong (a 10 % solution's density about 1 % over the handbook's): the
ledger's lead under C-19, to be held to a fetched source before it is a finding.
