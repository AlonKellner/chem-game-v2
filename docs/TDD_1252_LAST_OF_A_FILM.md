# TDD 1252: The last of a drained film (Stage 1252)

GAME_SPEC §6 (Drains), X3. Found by Flow building a puzzle, 2026-12-24.

## 1. The fault

A 50 mL beaker with 1 g of chalk under 60 g of water; 20 g of water with 0.021 mol of hydrochloric acid is poured in
from a second beaker. Some runs over the brim and down the outside. About 12 s on the run stopped: "X3: step 63: cell
18's solution is carried past the activity model's range: ionic strength 222.037 after, 0.386362 before (at most 20)".

Cell 18 is `cup~coat`, the film on the beaker's outside: 2.2 mmol of water with calcium chloride, whose last drop runs
off in that step. A drain given a rate takes the share `rate * step / volume` of the liquid, and of each species that
share rounded down to whole quanta (1e-12 mol). Where the rate is the film's whole volume but for the last bits of a
float64, the share is a hair under 1: a quantum of water stays, and beside it a quantum of each ion. One quantum each of
water, calcium, chloride and hydrogen ion is a solution of ionic strength 222.

It is a matter of the last bits: the same pour held in the builds before Stage 692 and in Stage 890's, whose films
differ by a part in a thousand. The drain itself has rounded so since Stage 27.

## 2. The rule

What stays is a solution or nothing. Before a drain runs, what its share would leave is read in whole quanta, its ions
as the transfer moves them, neutral matter only (`neutral_part`, Stage 63). Where that
is past an ionic strength of 20 and past what it was (by more than X3 allows a rounding), or is dissolved matter with no
liquid (X2), all of the liquid goes. The check's own limit is as it was, and the rule is a little stricter than the
check, which lets a remainder of eight quanta stand at 20.8. It reaches only a remainder of some 1e7 quanta or fewer,
2e-10 g of water; any other drain is to the digit as before.

## 3. Tests

- `test_brim.cpp`: a film of 0.4 mol/kg calcium chloride drained to all but 0 to 100,000 quanta: every invariant
  holds, what stays is a solution, and 1,000 quanta or more are kept.
- `test_over_brim.cpp`: the pour above, for 60 s.

With the rule taken out both fail: the first by X3 at 1 to 5 quanta left and at 20.8 with 8, the second by X3's message above.

## 4. Records

`make verify-check` on a22557d81: 101 experiments, each the same digest for digest: no reading moves and no record is made again.
`make pace-hold`: 84 of 84 experiments' instructions held.
