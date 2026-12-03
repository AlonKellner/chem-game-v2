# TDD 162: Settled within the range's edge (Stage 162)

Main's verification failed after Stage 160 (`!! main's verification failed`, the sanitizer gate):
`chem_tests.solution.14`, a flask of copper sulfate boiled dry over a flame, stopped at invariant P1 at step 71,463:
"cell 0 is not at the equilibrium of water_vaporization: affinity 888.756 J/mol, still 888.756 after 213 quanta".

## What happened

The flask stands at the activity model's range (an ionic strength of 20, GAME_SPEC §10) while it boils down: the
solve holds it at the range's edge (`Equilibrium::bounded`), and Stage 158 rounds such a cell's whole state to the
range's side. But the solve stands at the edge as near as its numbers come, a part in 1e13 of an amount, and rounding
to the range's side gains a fraction of a quantum of each species. At that step the gain was less than the solve's
own error: the whole state stood 0.004 of a quantum of water past the edge (its ionic strength
20.000000000000153). Past the edge nothing holds a cell (`within_range`), so P1 asked the whole of the water's
evaporation of it.

## The fix

`EquilibriumSolver::settle`'s `make_whole`: where the solve is at the edge, the whole state's ionic strength is read
by the measure the step and P1 read (`cell_mixtures`), and while it is past the most, the species that takes the
measure down furthest goes one quantum further that way, the sums kept. A state that cannot be brought within the
range is no answer, and the cell is the step's own settling's.

## Why the stage's own checks did not see it

A core test's `sim.set_checking(true)` stops at an invariant only in a build where an assertion aborts (Debug, the
sanitizer tree). In the release tree a violation is reported and the test goes on, so Stage 160's sweeps of
`ctest` in `build-core` showed this test passing. The lab's tests are not so: they ask `lab->failed()`. The
redesign's plan asked `make gates` before T-CORE-6 landed; it was not run. For a stage that changes the kernel's
behaviour, the core's tests in the sanitizer build are part of its own evidence.

## Tests

- `equilibrium: a flask of copper sulfate boiled down ... (Stage 162)`: the cell as it stood, warmed 0.02 J at a
  time through 400 settlings: each left within the range by `ionic_strength`. Without the fix it stops at the 210th
  (20.000000000000046).
- The corpus's whole states: every cell held at the range is left within it (five of them).
- `chem_tests` in the sanitizer build, every entry.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 162.1 | The failure reproduced in the sanitizer build; the cell's state; the cause | Done |
| 162.2 | The fix; its tests; the core's tests in the sanitizer build | Done |
| 162.3 | The gate, the pre-land, the land (a fix of main's verification: the project's standing rule, "fix it on a branch and land the fix") | Done |
