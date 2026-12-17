# TDD 558: a solution spun to its gradient

T-SEP-8's two experiments (`docs/roadmap/SEPARATION.md`; R-SEP-2, R-SEP-6), which waited for a rotor (Stage 508) and for a column
read by height (Stage 474). The user's choice (2026-12-17): these first, emulsions (T-SEP-13) after.

## Phases

| Phase | What | Status |
|---|---|---|
| 558.1 | Sources read: sugar's volume, diffusion and index; ethanol and water's index | Done |
| 558.2 | Both solutions spun in the kernel: what they show; the two faults they found (§2, §3) | Done |
| 558.3 | `spin_a_solution`, `ethanol_rises` (year 2): strict, by hand, free, by keys | Done |
| 558.4 | Records, docs, the user's look | Done: signed off 2026-12-17 |

## 1. What is spun

| | `spin_a_solution` | `ethanol_rises` |
|---|---|---|
| Each tube (5 mL, MLS-50) | 2 mL of 4 % sucrose, 2 cm tall | 4.5 mL of 20 % ethanol by mass, 4 cm tall |
| The run | 50,000 rpm, 96 h | 50,000 rpm, ten days |
| M (1 − v̄ρ) | +127 g/mol: outward | −7 g/mol: inward |
| Drops, over the tube's floor | 15, 9, 3 mm: nD 1.3359, 1.3389, 1.3453 | 40, 3 mm: 1.3491, 1.3459 |
| The answer | 334 g/mol (342.3) | 4.5 % by mass (4.5) |

**How long.** Sugar's molar mass read of the drops is 235 g/mol after one day, 324 after three, 335 after ten: four days are at
rest to a hundredth. Ethanol's column is twice as tall and its pull a twentieth: at ten days the two
ends are some nine tenths as far apart as at thirty. Ten are told as ten, and not as its rest.

**The molecule's mass read 2 % light** is the index's last figure (1e-4 in 0.0029) and the four days. Real sugar would read
2 to 3 % light besides, by its activity, which is ideal here (§20 `dissolved_sugar_ideal`).

## 2. A split that weighed something (the kernel)

With 2 mL in an ultracentrifuge tube the world's entropy fell by 1e-6 J/K in a step (T2), for sugar, ethanol and plain salt
alike; `isopycnic`'s 4.5 mL never had shown it. The column's weight is booked in its ledger as its potential energy before a step less after.
That energy took each layer's mean of ψ by three points over the layer, which is exact in a cylinder and not across a tube's round
foot: cutting one layer there in two moved 1.6e-4 J on paper, and the liquid paid it in heat.

`mean_between` takes the mean run by run of the column's shape (64 rows, straight between them), where three points are exact. A
layer and its halves then weigh the same however it is cut. Each layer's head (Stage 428) reads the same mean. A column within one
run, as a beaker's is, keeps its bits. Ten solutions, salt, sugar and ethanol among them, ran up,
72 h and down with T2 held.

## 3. The index of liquids that shrink

Ethanol and water take up to 3.5 % less room together than apart (Stage 427), and Lorentz and Lorenz's rule is over the room they
take. The refractometer and the picture had the shrinkage for solutes and not for liquids: 30 % ethanol read 1.343 where an Abbe
reads 1.353. With it, 1.354. What is left (0.001) is the rule's: over the mixture's measured density it is as high. Measured points
and numbers: `docs/DATA_SOURCES.md`, "Sucrose, and ethanol and water's index (Stage 558)".

## 4. The notebook

On a bench read by instruments, "+ index" was refused: `reading` listed the quantities an instrument reads, and the refractometer
and density meter (Stage 474) were never added. `isopycnic` has its student write the index down by hand, so no experiment had
pressed it. A device's reading is now whatever its kind states (`KindDef::stated`); its name, unit and format are one table
(`display`), where an index was shown in grams.

## 5. The lid

In all five spinning experiments one thing changed at once (SM1): the lid, up in one frame and down in the next, over 25 tiles. It
is now one slab whose foot stays on the housing and whose height follows the screen's clock over half a second (`Lid`, the pattern
of Stage 547's supports). A lid turned round half way goes back from where it stands. The lab's lid is open or shut at once as
before: no digest moves.

## Tests

`native/tests/game/test_spun_solution.cpp`: the measured index of ethanol and water; sugar's density, index and diffusion; salt
and ethanol in a round foot for two days with every invariant held; sugar's mass and ethanol's rise off the bench; the three
devices' readings noted. `test_smooth_screen.cpp`: the lid let down, raised and turned round.

## Open

- Sugar's activity (a neutral solute's λ) is nought. Stage 552 puts the activity models behind one interface, where it belongs.
- A solution's index does not move with its temperature.
