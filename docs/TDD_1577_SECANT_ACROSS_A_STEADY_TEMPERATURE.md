# Stage 1577: a species' secant slope is read only across a round where the temperature stood

GAME_SPEC §8. Fixes main's red since Stage 1393 landed (9315c741e): `lab_tests.puzzles_1301.2` ("puzzles: 40, salt from
two that bite"), on the 1800 s wait of the acid boiled alone: `P1: step 2461: cell 2 is not at the equilibrium of
hydrogen_chloride_dissolution: affinity 37.8736 J/mol, still 30.1615 after 373 quanta`.

## Measured

- On main before 1393 (aea7caa27c) the test passes (acid 0 g of water, soda 1.99 g, both 2.32 g of salt); on 9315c741e
  it fails at that step. Same test, same bench, only 1393's solve between.
- `CHEM_EQ_TRACE=1` on the failing run: the last solve before the failure is a film of 3.4 mmol (water 2.5 mmol,
  hydrogen and chloride ions 0.27 mmol each, a trace of hydrogen chloride), begun at 302 K on the hot dish. Its rounds
  swing the temperature by a hundred kelvin (302, 438, 321, 471 K), `moved` grows to 1e9 quanta, `take` falls to 2e-6
  and the solve ends on "the rounds take next to nothing of their steps", the cell left 37.9 J/mol off its hydrogen
  chloride balance.

## The cause

Stage 1393's `stiff` is a secant: the activity's change since the last read, less the ideal part, over the amount's
change. Across rounds whose temperature moved by a hundred kelvin, the activity's change is mostly the temperature's
(the coefficient's own temperature dependence, and the enthalpy of mixing in the activity), not the species' own
amount's. The quotient is the temperature's slope laid on the amount's: `stiff` far above its true value, the step
`d / stiff` far too short, and the solve cannot close the temperature's gap.

## The change

`EquilibriumSolver::open_from` (`src/equilibrium.cpp`): a species' secant is read only where the temperature stood,
within `SAME_KELVIN` (a thousandth of itself, 0.3 K at 300 K) of where the last read was made. Over more the slope is
the ideal one (`stiff` 1) and the point it is read from is this round's, so the next read is across a steady
temperature. Boiling and drying solves, whose temperature moves by 1e-3 K a round at a boiling point (380.3652,
380.3635, 380.3622 K), keep the 1393 slopes; the sulfate crucible's film that Stage 1393 mended is to keep it (the pace below).
- No case for hydrogen chloride, films or the dish: the rule is that a slope read across a change of the temperature
  is not the amount's own.
- The threshold is the one number, a thousandth of the temperature, and it is chosen from the physics, then seen on the
  one case: over a change dT the log activity moves by about (h_excess / RT)(dT / T), with h_excess / RT of order one
  to ten in a strong film, so at a thousandth the temperature's share of a secant is of the order of 1e-3 to 1e-2,
  small beside the change of ln n it is read over. A boiling solve's rounds move the temperature by 3e-6 of itself;
  the failing film's by 0.1 to 0.5.
- Seen on puzzle 40 (the only case that failed): 1e-4 passes, 1e-3 passes, 1e-2 fails (its rounds of smaller swings
  still read a slope off the temperature's). A decade each side of the pass is not a knife's edge, but the number is
  not fitted finer than that.

## The exit that made it a failure is still there

"The rounds take next to nothing of their steps" (`CRAWL`) ends a solve that is not at rest whenever `stiff` is too
large for any reason. Counted on chem_tests `equilibrium*` (9 cases, all pass): 41,216 exits by that door, 41,214 with
some active species' `stiff` above 1. The door is common and `project()`'s own rounds finish the cell after it (P1 holds
in every one of those cases); the counter cannot say which cells P1 would fault, the lab runs do (the named tests
below). Not grown here: a next stage, where at that door `stiff` goes back to 1 and the solve goes on, so 1393 can
never end worse than before it.

## Tests

- `lab_tests.puzzles_1301.2` (Stage 1301) is the test that fails first, on main as it stands.
- Holds: Stage 1393's own (`chem_tests` equilibrium, `lab_tests.debug.2`), the sulfate rows, and every record
  (the gate's).

## Records

The commit gate's quick tier on 07eeacefc failed three entries on one record, `bench/sessions/pressure.jsonl` (its
digest at command 2, step 247: `chemsim_run`, `pressure_session`, `chem_tool_tables_in_play`). `make sessions` made the
sessions' records again (the Mac's), every reading within its instrument's resolution of the record's:
- `demo`: 257 readings moved, the most by 5.1e-06 of one resolution.
- `pressure`: 98 readings moved, the most by 0.000355 of one resolution (the flask's water at 89.3314825, 1.3e-08).
No other session or experiment record moved in the quick tier. Their digests are the digests of a solve that ends
elsewhere in its last quanta, not a changed reading.

The pace (the Mac, sulfate, the dearest of Stage 1393's gains): the rule costs 0.1 % at 10x and 0.7 % at 100x against
main with the rule off (1.399 G to 1.400 G; 1.2455 G to 1.254 G; its whole 69.03 G to 69.23 G).

## Findings left in Stage 1600 (Stage 1595, dropped)

The measured cause and what a mend at the crawl exit did not cure: `docs/TDD_1600_THE_LIQUIDS_OWN_SLOPE.md`, "What is left".
