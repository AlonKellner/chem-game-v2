# TDD 1532: a pour settles to its balance

**Spec:** GAME_SPEC §8 (the fast equilibria together), §18 P1 and T1. The review's C-32 (Critic, 2026-12-25): a flask of manganese
sulfate and potassium dihydrogen phosphate poured into a bottle with a little sodium hydroxide, then a wait, stops a build
that holds its invariants: "P1: step 24: cell 6 is not at the equilibrium of neutralisation: affinity 13982.7 J/mol, still
13854.3 after 365 quanta". A sweep of one recipe's amount found a second fault, T1, "settles a cell to less entropy, by
1.08e-9 J/K". Both are older than Stage 692 (a build of 2026-12-24 12:32 has them).

## Causes (`native/core/src/equilibrium.cpp`)

| Fault | Seen in | Cause | Mend |
|---|---|---|---|
| P1 | 1 of 130 recipes | A round that would use a solid up is cut to where the solid ends: `m + take step`, with `take = m / -step`, is nought or, as the product rounds, a part in 1e16 of `m`. That speck (manganese hydroxide, 7e-24 mol) then cut every later round to 1e-16 of its step: given up after 17 rounds, the reactions one at a time used their 1,024 rounds without coming to rest | a solid left with under 1e-15 of what it was in the round (`SPENT`) is used up |
| T1 | 16 of 130 recipes, one in eight | The answer is made whole; a conserved sum that does not divide is brought to by rounding one of its species the other way. A species "the answer holds none of" was passed over by `> 0`, and an amount known by its logarithm is never nought: permanganate, 1e-27 of a quantum, was made one, by five iron(III) becoming iron(II), some 320 kJ/mol of that quantum | a species the cell does not hold and the answer holds under 1e-3 of a quantum of (`TRACE_QUANTA`) is rounded up only where no other brings a sum nearer |

Neither tolerance moves: T1's allowance (1e-9 J/K and 8e-16 of the entropy) was right to refuse a quantum of 1.08e-9 J/K.
A species that is not there stays the last resort, not forbidden, so no cell that was solved is refused.

## Tests

- `test_equilibrium.cpp` (Stage 1532): the two cells as the steps met them, one at 400 amounts of its last solid, one at
  400 temperatures over 0.2 K: every one solved, none with permanganate, none to less entropy than T1 allows. On main's
  solver 6 of the first 400 are unsolved, 46 of the second hold permanganate and 2 fall under T1's allowance.
- The pour replayed over 520 recipes (a's contents times 0.8 to 1.2): P1 0, T1 0 (main, 130 recipes: 1 and 16).

A fault of one recipe in a hundred needs a sweep, not a case: Critic's one recipe passed on builds that hold the fault.

## Records

Every experiment's strict run was held to its record on a runner: nothing passes its resolution. Of the 23 with a reading
moved at all, 22 are moved by the same figures on main's own solver (their digests had moved before this stage). One is
this stage's: `gravimetric` (822 readings, the most by 0.0285 of a resolution; on main 830, by 0.0224), whose record is
made again.
