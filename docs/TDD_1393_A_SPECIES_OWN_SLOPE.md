# Stage 1393: the joint solve steepened by each species' own activity coefficient

GAME_SPEC §8. Owed by Stage 1364 (hydrochloric acid's gas) for its sulfate rows, the inbox's q1427 A and q1444 A:
- "A joint solve that is quick on a cell of a few quanta".
- The inbox's condition: no trimming of traces and no threshold; the general solve is to be quick.

## The cause

On 1364's tree (e0b7648515), `CHEM_EQ_TRACE=1 chem_tool pace sulfate --to 27`: 593,454 solves, 2.04 M rounds. 3,143
of them ran to their 64th round and gave up.
- Each of those is a clean two-round swing in the dried crucible's strong film: water 2.0e-6 mol beside chloride
  3.1e-7 and hydrogen chloride 2.1e-7.
- The water's step alternates -0.53 and +0.44 (of its logarithm), the hydrogen ion's +0.93 and -0.77, the state back
  where it was every other round.
- The rounds' slope is an ideal mixture's: ln a_i moves as ln n_i less its sums'. In that film the water's activity
  coefficient turns with the amounts as steeply as the ideal part does, so a full step overshoots and the next comes
  back.
- Stage 297's swing rule takes such a swing at full steps only. These steps were cut (`take = 2 / most`), so it never
  applied. Stage 1364's try, the rule after cut steps too, ended the swing but not the rounds (2149, then 2214).

## The change

`EquilibriumSolver::open_from` (`src/equilibrium.cpp`) gives each species a `stiff`: 1 plus its own activity
coefficient's slope, d ln gamma over d ln n. It is found from the last round's change (a secant): the activity's change
less the ideal part (the amount's change less its sums' by `K`), over the amount's change. The species' row in the
reduced system (`spread`'s weight) and its step are the ideal ones over `stiff`. That is Newton's with the
coefficient's own slope on the diagonal, the rest as before.
- A slope that flattens (a dilute ion's coefficient falling as the ionic strength grows) is left to the ideal one,
  which overshoots nothing there. `stiff` is never under 1.
- A species shared by strata that do not mix (Stage 532) keeps the ideal slope: its activity is one stratum's and its
  amount all of theirs, so their ratio is no coefficient's slope. With it, extraction's "Shake it" cost 1.32 of its
  record; without it, 1.03.
- No threshold, no trace trimmed.

## Readings

| | before | after |
|---|---|---|
| sulfate on 1364's tree, dearest sample | 3.11 G instructions (step 27) | 1.45 G (step 21) |
| its whole play | 78.9 G | 70.7 G (71.1 G before 1364's gas) |
| at 100x, dearest | 1.26 G | 1.28 G (the solve 27 % of it: q1444's row) |

- `make pace-hold` on main with the change: 86 of 86 held.
- `test_corpus.cpp`: every kept settling as it was, rounds and all.
- On 1364's tree, within resolution: hydrate (digest for digest), titration_curve, demo, salts_ph, freezing_point.
- sulfate moved beyond its resolution, in 1364's own records: the dried crucible's water, 4.9e-5 g where the solve gave
  up, 7.2e-11 g where it now comes to rest, and its temperature at "Until it is dry" by 0.36 K. Those are 1364's
  records, not yet main's: when both are on main, made again and listed for the user (make approvals).
- The branch's gate compares every golden on main.
- The sessions' records made again (`make sessions`): pressure (133 readings moved, the most by 0.125 of its
  resolution) and demo, each within resolution.
- `test_residue_dries.cpp`'s second case (Stage 944's diagnosis, Pack's) turns, as its own comment foresaw ("a fix
  turns this round"). Alum's residue at 447 C kept 0.163 g of liquid water with the potassium and the acid. That was
  T-CORE-PSC's fault: the solve swung at the range's edge and gave up. Now it holds 6.8e-9 g after 300 s. Pack agreed
  (2026-12-25) that this is the fault fixed, not water lost; KHSO4 at 447 C keeps no liquid water. The check's sense
  changes: under 1e-3 g. Pack's condition, that it dried and was not lost: every hydrogen atom is still the cell's, to
  the quantum, and the air's steam grew 0 to 0.0122 mol from 0.0090 mol of liquid water (the dehydrations' water
  beside it). The case is retitled. The first case (dilute acid at 450 C, no way for the acid to leave) is still a
  diagnosis.
- The golden records made again on the runners (`make verify-record`). Every experiment's readings are within their
  resolution but copper_cycle's, listed for the user (`make approvals`):
  - steps 12–14, the funnel: 60.284 to 60.535 C (2.51 of a resolution);
  - step 14, the dish: 47.369 to 47.539 C (1.71);
  - steps 15–16, the beaker: 42.300 to 42.175 C (1.25).
  - **Its cause** (found before the ask, as Watch asked; one binary, the slope switched off and on):
    - To step 11 the two runs differ only at the solve's own tolerance, the largest reading 0.36 of a resolution (a
      conductivity, a part in 1e8).
    - Step 12, "Until it has drained", waits for a condition. It ended at the lab's step 2281 with the slope and 2282
      without, and every reading from then on is taken one step apart.
    - The funnel, cooling as it drains, is a quarter of a degree from itself a step later.
  - Not early rest: rest judged by the unshrunk step gives the same 60.536. Not the liquid-going test either: judged
    by the unshrunk step, the same. Neither answer is the truer. The wait's end is a step either way, and the solve's
    tolerance decides which.
