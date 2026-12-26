# Stage 1600: the joint solve's matrix holds a liquid species' own slope

GAME_SPEC §8. `Simulation::solve_together` (Stage 63) solves the cell's fast equilibria together by a Newton of up
to 32 iterations; the matrix `m[i][j]` is the slope of reaction i's affinity in reaction j's extent. It summed the
Aqueous and Gas species of each reaction (the ideal slope, ln x = ln n for a solute, ln n − ln N for a gas) and
skipped every other phase. A liquid species is in the cell's one liquid mixture (`affinities()` reads
ln x = ln n − ln N over the whole liquid; the strata enter only the excess), so a solute that has a share in a
liquid of its own (iodine into iodine_l) had no slope of its own there.

## Measured (requests: Chem, Inbox; main 9315c741e then 59e91d3738)

- Profile, triiodide's dearest step (16, "Shake it", 190 G over 673 lab steps): 93 % in `project()`'s old loop, 62 % of
  that in `solve_together`: 23,008 calls, 22,636 (98.4 %) run all 32 iterations and return false (everything thrown
  away); the 372 that settle do so at iteration 1.
- Counter build (scratch, runner; chem_tests solution\*, equilibrium\*, \*iodide\*): 408 calls, 98 settled, 310
  never. An early exit on a residual that stops falling (after iteration 3, not under 0.5 of the value three
  before) cut 10 of the 98 settled calls (k < j: e.g. k 3, j 8), so it was dropped, and no other rule was sought by
  its test cases (Chem's ruling): the residual of a Newton that has found its basin first rises or plateaus.
- Matrix against a central finite difference of the affinities in each extent, at iterations 0 and 3, on the 16 calls
  every 25th (h = max(10 quanta, 1e-3 of the reaction's smallest amount), both signs): every entry with m != 0 agrees
  to the third figure but one. The diagonal of iodine_aq <=> iodine_l: fd/m 13.228 (n_aq 1.879e8, n_l 1.533e7 q;
  1 + n_aq / n_l = 13.26) and 9.642 in call 300. Entries with m = 0 differ by under 2e-5 of the row's diagonal.
  At iteration 0 the liquid holds 2 quanta: the step was 1e8 times too long.

## The change

`solve_together`: `liquids` (the cell's non-wall Liquid species, the way `gases` is) and `liquid_total`; in each
`m[i][j]` the terms of Liquid species join those of Aqueous and Gas ones, `nu_i nu_j / n_s`, minus
`(sum nu_i)(sum nu_j) / N` over the liquid species, as the gas's. Off-diagonals too, so two solutes crossing into the
same liquid are joined through it; symmetric, never negative on the diagonal. No exception by name or for water: a
pure liquid gives 1/n − 1/n = 0, the aqueous solvent next to nothing. `joint_tried()` and `joint_settled()` count the
solves (`clear_counts()` clears them).

Left out, on purpose: the mixture's own excess (NRTL) slope, and an activity coefficient's ionic-strength slope.
After the change the same table over 12 calls: 203 entries with m != 0 compared, 180 within 3 %, 23 not: 16 of them
m of about 4e-11 against an FD of 0 or 1e-14 (below an affinity difference's floating-point noise), 1 at 3.0 % (call
275's (0,0)), 6 the hypobromous / hypobromite pair sharing hydrogen ion: 9 %, 8.7 % and 60 % of entries of 5e-8 to
7e-9, four to five orders under the diagonals. Call 25's 3 % pair of the first table did not show. Both are an
activity coefficient's slope, a later stage's (1589's second derivatives).

## Tests

- chem_tests `equilibrium: a sealed two litres of sodium iodide and bromide ... (Stage 1600)`: the 75th call's cell
  (sealed, 2 L; its temperature taken as 20 C), `Simulation::equilibrate()`; at least half of the joint solves
  settle. With the mend taken out (scratch branch): "joint solves tried 45, settled 0". On the mend: passes.
- Before, 98 of 408 solves settled; after, 299 of 308, 1,140 iterations against 9,954.

## Pace (the Mac, `chem_tool pace`, instructions; main 59e91d3738 against main plus the mend)

- triiodide, step 16: work_most 187.4 G -> 16.4 G (-91 %), work_all 366.8 G -> 141.0 G (-62 %); x100 186.6 G -> 16.0 G
  and 305.2 G -> 79.9 G. Steps 5889 / 673 both.
- extraction 22.75 G -> 22.80 G (+0.2 %), soap -2.7 %, emulsion -2.3 %, ammine -1.1 %, yield +1.6 % against the
  records; on main as it is: demo -0.4 %, yield -0.0 %, ethanol_rises -0.4 %, isopycnic -0.0 %, spin_a_solution
  -0.2 %. Demo's +10.9 % against its record is main's own (1393, 1577), not this stage's.
- The two debts of the Inbox (yield's step 14 "The rest of the powder": 648 most_steps against 85 owed; demo's step 39
  "The liquor through": 10279 all_steps against 6433), on a scratch merge of this stage with Stage 1345: unchanged.
  Not paid by this stage; they are another cause (Pack traces yield's step 14).

## The settlings' corpus (Stage 149)

The branch's gate found 28 of the 1,534 kept settlings (`native/tests/data/corpus/settled.jsonl`) leaving another state
or another count of rounds: those of `alum` (step 6 "Sulfuric acid", step 5 "Until the foil is gone"), `ammine`
(step 12 "Pour it through", steps 7 and 9) and `precipitate`. Each line's outcome is made again from the same cell, as
Stages 539's, 850's, 1135's and 1364's were; no cell is changed. 14 lines changed in their words (the other 14 settle
to what they left, in the same rounds). The most: `alum` step 6, 65,341 quanta (65 nmol) of aluminium hydroxide, in
15 rounds against 9, and 59,014 quanta in 14 against 30; `ammine` step 12, 18,305 quanta (18 nmol) of ammonium ion; the
two of `precipitate` by one quantum. Alum's lines move by under 1e-7 mol, ammine's by under 2e-8 mol: within what the
experiments' instruments read. The corpus test passes on the remade sample (runner run 52000200086).

## What is left

- 9 of 308 solves still never settle (before: 310 of 408).
- The ionic-strength slope of the hypobromous / hypobromite pair (above) and the excess slope.
- Stage 1577 / 1595 findings, written here as Chem asked: the film of puzzle 40's last solve (3.4 mmol: water
  2498200106 q, H+ and Cl- 267739398 each, one HCl, energy -757266408075, 101325 Pa, open, 302 K) is solved only with
  1577's `SAME_KELVIN` rule: with it off puzzle 40 fails (P1 at step 2461). A mend at the crawl exit (stiff back to
  1 where some active species' slope is above 1, the solve goes on) does not cure it: at the exit no slope is
  steepened (bound 0, x[edge] 0); the cap that holds `take` is "most > 2" on water from round 5 on (take 1.3e-3 down to
  2.2e-6, water's step about 1e8 to 1.8e9 quanta, the temperature stuck at 471 K after a 302 -> 438 -> 321 -> 471 K
  swing in the first four rounds). The exit's mend fired 41,214 times in the equilibrium tests alone and was dropped.
  The same cell run alone (`equilibrium_open` on main plus 1577) still gets no answer ("the rounds take next to
  nothing of their steps"): an open miss, Chem's, in the new solver's corpus. Watch's per-secant share (the
  temperature's share judged against the secant's own move) is not built: the fixed 1e-3 holds and no failure is known
  against it.
