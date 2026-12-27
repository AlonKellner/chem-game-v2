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
- (Chem's lead, after the gate's freeze below) A secant is read only across a move its numbers can carry: the change of
  ln n more than `SECANT_LEAST` (the square root of the doubles' epsilon, a finite difference's least step) of the
  logarithms' size. A species near rest moves by a few parts in 1e16 a round while its activity still turns with the
  others'. Over that, the quotient is rounding over rounding, as large as it likes; a step divided by it stands still,
  and the rounds run out. Under it, the last slope is kept, and so is the point it was read from, until the species
  has moved that far.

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
  - The funnel's cell through those steps with the slope off (main's run; Watch asked, to show neither value is the
    truer). It cools evenly, about 0.25 K a step at steps of 0.11–0.13 s (some 2 K/s: some 0.09 g of liquid at 61 C
    against its glass at 52–54 C). No jump: the record's 60.284 is step 2282's, 1393's 60.535 step 2281's:

    | lab step | t (s) | step (s) | funnel (C) | its liquid (mol) |
    |---|---|---|---|---|
    | 2277 | 252.861 | 0.0668 | 61.5772 | 5.0334e-3 |
    | 2278 | 252.970 | 0.1092 | 61.3306 | 5.0316e-3 |
    | 2279 | 253.085 | 0.1142 | 61.0819 | 5.0298e-3 |
    | 2280 | 253.204 | 0.1189 | 60.8327 | 5.0280e-3 |
    | 2281 | 253.328 | 0.1244 | 60.5820 | 5.0262e-3 |
    | 2282 | 253.458 | 0.1301 | 60.2844 | 2.1999e-4 (the rest aloft, 4.805e-3 mol, at 60.47 C: running out) |

- `layers_boil_line.2` (Stage 1192, the user's two-layer beaker in a full boil) failed on the gate's Linux runner,
  a4d2d8841: the lab froze from frame 600, every value the same frame after frame. It failed on the gate's own retry
  and on a remote check of the whole file, and passed on this Mac and in two later Linux runs whose test file printed
  more. Main's digests at frames 0 to 600 are the same on Linux and on this Mac, and so are 1393's in those later runs
  (frames 0, 1, 10, 100, 300, 600, three plays in one process alike). The unfloored secant, rounding over rounding, is
  the one part of the change that could give a slope as large as it likes; with its floor, `sulfate` on 1364's tree is
  still 1.46 G (72.7 G in all), and the boil, residue and corpus tests pass here.
- Records after the floor, made again on the runners: one experiment beyond its resolution, `ammine`, listed for the
  user. Every step ends on the same lab step through step 21. Step 17's wash liquor in the crucible reads
  931.43 µS/cm against 931.11 (64 of its resolution, 0.03 %). The suction drying (step 22) ends 8 steps later
  (17806 against 17798), and from then on the bath's water is 0.088 g heavier (8.76 of its resolution). The salt
  collected moves by 0.002 of its resolution. Nothing else moved beyond its resolution; the sessions moved within theirs.
- The gate on 3864c330e failed chem_tests.equilibrium.4 (6 corpus cells, mostly water and steam, moved again when solved
  from their own answer, 3 allowed): a species whose last move was too small to read a slope from kept a steep slope, and
  the rest test read its damped step. The rest test now reads the step the ideal slope would take (the damped step times
  the slope's factor): at the answer both are nought, and a damping can no longer pass for rest. Floors tried: 8 ulps
  x 1000 (4 cells moved), the ideal slope reset below the floor (2 moved, but a settled cell took 8 rounds, 6 allowed);
  the square root of epsilon with the undamped rest passes all of chem_tests.equilibrium.
- The undamped rest, first as every species' step times its slope, left copper sulfate over the activity model's range
  with no pentahydrate (lab_tests.debug.2: 21.6 against 20): a slope read this round is the step's own, and the bound's
  column governs the rest in a held cell. The factor is now only for a slope kept from older rounds (its own move under
  SECANT_LEAST), in a cell that is not held at the range.
- Records made again on the runners after the rest change, compared with main's own records (merge base 5d0b41bb9e):
  `antacid`, `lechatelier`, `copper_cycle` and `sulfate` read within their resolution of main's (1.5e-06, 0.00064,
  2.1e-05 and 0.00026 of one at most), the first three on the same lab steps, sulfate three lab steps later from step
  22 on. `ammine` alone is beyond its resolution, made again and listed for the user: 6350 readings moved, the most by
  3.77 of its resolution (the bath's water, 169.57 to 169.61 g); the crucible's conductivity at step 17 reads 931.11
  against 931.43 uS/cm on main (64 of its resolution, though 0.03 %), and the suction drying ends 8 steps later. Its
  cause is not traced: the drying's end moves by steps, and the conductivity moves before that with the same step count.
  (A first reading of these five was against this branch's older records, from before Stage 1364: copper_cycle then
  4.59, antacid 3.07, sulfate 3.59, lechatelier 1.93.) The sessions moved within their resolution (8.9e-06 of one at most).
- Sulfate's owed row (Stage 1364's, 3.25 G at 10x and 1.59 G at 100x) is cleared on the gate of ffb9416b3, run
  51938644235, whose pace job on the runner says it is no longer dearer than its record (`make pace-work ONLY=sulfate
  PAID=51938644235`, Stage 1539).
