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

## The settlings' corpus

The branch's gate found 28 of the 1,534 kept settlings (`native/tests/data/corpus/settled.jsonl`) leaving another state
or another count of rounds or joint solves. Each line's outcome is made again from the same cell, as Stages 539's, 850's,
1135's and 1364's were; no cell is changed. All 1,534 cells still settle (the test holds every one to a settled answer,
and it passes on the remade sample: runner run 52000200086); the 28 are the same cells with a nearby answer or another
count of rounds. The file's text changed on 14 lines (ammine 10, alum 3, precipitate 1; the other 14 settle to the
same state). The most: `alum` step 6, 65,341 quanta (65 nmol) of aluminium hydroxide, in 15 rounds against 9, and
59,014 quanta in 14 against 30; `ammine` step 12, 18,305 quanta (18 nmol) of ammonium ion; `precipitate` by one quantum.

## The records (every experiment's strict run, on the runners, against main's records of 3012e0e76)

`make verify-record` on the stage's tip: 30 of the catalogue's experiments' digests moved, six of them (ammine, batch_settling,
job, soap, standard_addition, yield) with no reading moved at all. Each reading's move against its instrument's resolution,
the largest of each experiment:

- Within the resolution (the record made again here, as WORKFLOW says): combustion_ideal 0.023, mixtures 0.017,
  triiodide 0.017, extraction 0.054, heating_curve 0.034, demo 0.30, copper_cycle 0.93, oxygen_chlorate 0.005,
  combustion 0.004, spin_law 0.001, manometer 0.001, dumas 5e-4, vacuum 4e-4, lechatelier 2e-5, neutralisation 3e-6,
  vapour 2e-9, tap 2e-11, partial_molar_volume 8e-13; alum's digest did not move (its corpus lines do).
- Beyond it, all of them conductivity (uS/cm, resolution 0.005 uS/cm on values of 1e4 to 6e5, a relative 1e-8 to 1e-9):
  quota 2.9e3 resolutions (14 uS/cm on 347,846, a relative 4e-5), iodine_clock 1.2e3 (5.8 uS/cm on 10,662, 5e-4), rate
  143 (2e-6 relative), boiling_point 21 (4e-7), crystal_violet 11 (8e-6), entropy 3.4 (3e-8). The likely cause (not
  measured apart): the cells that hold a liquid solute settle to the nearby balance the matrix now reaches (the joint solves settle where they gave up
  before), and the solution's conductivity sums every ion's amount against a resolution far finer than the settling's
  own. They go to `make approvals` after the land.

## Puzzle 40's film

Stage 1593 (landed 2026-12-26 20:40) tests that cell: the new solver settles it in 3 rounds; the old solver still gives up on
it, and 1577's rule does not mend it. This stage leaves it.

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
  nothing of their steps"): settled in 3 rounds by the new solver (Stage 1593), the old one still giving up. Watch's per-secant share (the
  temperature's share judged against the secant's own move) is not built: the fixed 1e-3 holds and no failure is known
  against it.
