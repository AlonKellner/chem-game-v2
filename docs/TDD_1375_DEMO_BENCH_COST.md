# TDD 1375: the demo's bench at main's cost a step

Owed by Stage 773 (the inbox, q1392): the demo's steps after the bath (step 31 on) cost 1.48x main's (11.78 M
instructions a step against 7.95 M), about 25.6 G of its 100x work. The rest of 773's demo rise (34.5 G) is its longer
lesson ("Dry on the suction", 48 samples, 2,884 steps, 30.8 G), accepted as such (q1310 (a)); this stage does not owe it.

## What costs (a profile of 773 against main, the same lesson to step 34 and 32: +1,015 ms)

| Where | Share | What |
|---|---|---|
| Kernel | 49 % | `EquilibriumSolver::settle` (+246 ms: `project()` solves again on any exact change, `rest_key_`); dew on the 0 C glass (`exchange_gases`, `deposit_on_walls`, `weigh_vapour`, +90); `grow_columns` calling `thermal_state` per layer (+70); `conduct_heat` (+64) |
| Invariants | 18 % | `check_all` (+182 ms), every step at the cap |
| Lab layer | 33 % | below |

The lab layer's, each a vessel's work every step:

| Path | Extra | Why with the new items |
|---|---|---|
| `set_walls` -> `profile_wall`, `face` | +71 ms | skipped by a cell's exact revision: the bath melts, dews, swaps air a few quanta a step |
| `strain_walls` -> `shock::hoop` | +53 | its shortcut is "within 1 K of the room"; a 0 C bath never is; `hoop` follows every new profile |
| `set_knots` -> `walls::inside_between` | +43 | geometry made again every step |
| `swell_liquids` -> `floor_now` -> `glass::Vessel::level` | +38 | every wet vessel's boil-over, a 0 C bath too |
| `set_holds` -> `coat_end` -> `rivulet::down` | +30 | the bath's outside dew's path, geometry, every step |
| `set_brims`, `set_stirring` | +24, +23 | ice and crystals' settling zones |
| `follow_knots`, `check_WP1`/`WP3` | +20, +16 | per wall, per step |
| `set_facings` -> `face` | +17 | the wash standing in the bath |

## The rules to build (general: no item, experiment or species named)

1. A vessel's wall work is skipped by its inputs at the grid they are read at (`WALL_GRID_K`, `WALL_GRID_CM`), not by
   revision, the work fed those same gridded values (as Stage 441's room air); strain skipped where a wall and its
   contacts moved under 1 K since its last read. Expected 15 to 20 % of the extra.
2. Pure geometry kept: `rivulet::down` per item until it moves, `inside_between` per glassware and knot, volume to level
   per glassware at build, a puddle's shape by volume on a grid. 6 to 8 %, no result moved.
3. `floor_now` returns early far below boiling for the heat its floor passes. About 4 %.
4. Kernel: a cell rests while its change since its last solve stays under the guide's floor (`GUIDE_QUANTA`,
   `GUIDE_FLOOR`, `GUIDE_KELVIN`); `grow_columns` reads the kept `thermal()`. 25 to 30 %.

Together the later stretches to about 1.1 to 1.2x main's a step. Measured by `chem_tool pace demo --to N`, both builds,
differenced (instructions, deterministic).

## Measured (this branch, on 1345 and 773)

Every figure is `chem_tool pace demo` (the whole lesson) less `chem_tool pace demo --to 30` (to "step 30"), the
instructions its samples' steps retired, over the steps between: the steps from step 31 on. Main's is 7.95 M a step
(its build at the pace cache's tree). Where a profile is quoted it is `sample` on `chem_tool pace demo`, the samples
under `Lab::run` (the counted steps) alone: the screen's views, played between the samples, are not counted.

| Build | Whole lesson | From step 31 | A step from step 31 | Against main |
|---|---|---|---|---|
| 1345 (the base) | 91.91 G, 10,279 steps | 78.81 G, 6,674 steps | 11.81 M | 1.49x |
| Rule 2 | 88.72 G (-3.19) | 75.77 G (-3.04) | 11.35 M (-0.46) | 1.43x |
| Rule 1, the profile (and the knots' reads of it) | 87.06 G (-1.67), 10,277 steps | 74.30 G (-1.47), 6,672 steps | 11.14 M (-0.22) | 1.40x |
| Rule 1, the strain | 84.98 G (-2.07) | 72.41 G (-1.89) | 10.85 M (-0.28) | 1.37x |
| 1345 merged again (main's Stage 1167, the acetone speck's fix) | 86.31 G (+1.33), 10,277 steps | 73.79 G (+1.38), 6,672 steps | 11.06 M (+0.21) | 1.39x |
| Rule 4 | 84.93 G (-1.38) | 72.79 G (-1.00) | 10.91 M (-0.15) | 1.37x |

In all, rules 1, 2 and 4 take -1.11 M a step from step 31 on (-9.4 % of 1345's), -7.4 G of it from step 31 and
-8.3 G over the whole lesson; the merge of 1345 again (Stage 1167's wet solids under it) gave 0.21 M a step back.

### Rule 2: pure geometry kept (bit-exact)

What a vessel's shape alone decides is worked out once for each of `glass::find`'s shapes (kept as long as the program,
by address: `glass::kept`) and kept for the thread, as `walls::knots_of` and `rings_kept` already are:

- `rivulet::down`: the way from the brim to the foot, walked once; a way cut at a bath's level (`stop`) is the kept
  way cut there, each place's sine its piece's as the walk made it. `rivulet::foot(g)`: where the way ends, what
  `coat_end` reads every step for every vessel's outside dew on the bench (it walked the whole way for its last point).
- `walls::knot_inside(g, j)`: a knot's inside area (`inside_between` of its two heights), each of the 32 once;
  `set_knots`, `knots_held` and `follow_knots`' lays read it where a whole knot is asked. `set_knots` works out a
  vessel's knot heights once, and reads its profile at a whole knot's middle once for each profile made
  (`Item::knots_read`, by `profile_made`).
- `glass::find`: the last 16 found, kept on each thread (no lock, no search through every shape and its name).
- A puddle's shape (`surface::pool`, the sessile law) kept by its cell's revision, the table and the volume asked
  (`Lab::Impl::puddle_shapes`): `puddle_at` asks every puddle's radius for every vessel whose dew runs to the floor.

Not built: `glass::Vessel::level`. In the counted steps it is 0.8 % (`set_outlets`, a frit's or a tap's head every
step), all of it its own search; a volume-to-level table moves bits (the search's level is its bisection's to the
bit) and its memory is wide already (Stage 312, 412). The 1.4 % the draft's profile showed under `floor_now` is the
screen's (`item_view`, `bubbles_into`), not a step's.

**Its effect on digests: none.** Held to the base build's own records (`chem_tool verify ID --modes strict --record`
by the base, `--check` by this one): demo, separate, copper_cycle, alum, activity_series and titration "the same,
digest for digest", and both sessions (demo, pressure) "reproduces its record, digest for digest". (The branch's own
`bench/verify` holds 773's records, which 1345 moved already: demo against it, 2,054 readings moved, the most by 45.9
of its resolution, the same with the base build and with Rule 2's; so the base build's records are the reference.)

### Rule 1: a wall's work by its inputs on their grid

- **Its profile** (`profile_wall`): each segment's inputs on the grid they are read at, before the profile is made of
  them: what passes in and out (W/K a metre) and what holds heat (J/K a metre) to a share of their own size
  (`gridded_share`: the mantissa to 20 bits, a millionth at most), the temperatures they pass toward to WALL_GRID_K. The
  profile is kept while those and its cells' temperatures (already on WALL_GRID_K) stand (`Item::profile_key`): a hit
  is the profile made again of the same numbers, so a loaded lab, which makes it fresh, makes the same one. Its hoop
  stress (`shock::hoop`) is read of a new profile alone (Stage 714's `profile_made`), so it follows.
  The grid's width is a bias held over hours, so it was chosen by what it moves: 10 bits (0.07 M a step cheaper than
  14) moved the demo's bath's melt by 4 of its readings' resolutions (0.04 g of ice over the lesson); 14 bits moved the
  pressure session's sealed bottle's burst 0.04 s sooner and its readings just after it by 3 resolutions; 20 bits move
  none past a fifth of one and cost 0.03 M a step more than 14.
- **Its strain** (`strain_walls`): skipped where its own cell, its rings and every cell its rings pass heat with stand
  within a kelvin of where they stood at its last full read, nothing is carried of a contact (the onsets under 0.05,
  as the "within a kelvin of the room" shortcut already asks), and its ratio is far from its thresholds: under the
  warning (or, warned, over its re-arming at 0.8 of it) and under a crack, by twice what a kelvin moves it through its
  glass and along its wall (`stiffness + E alpha` over its strength). It stands as last read, hoop and all
  (`Item::strain_read_k`, not saved: a loaded lab reads in full at once, as it reads its hoop). Without the margin
  the demo's first warning (a strain's) came 0.3 to 0.74 s late, as the read waited for a kelvin's move; with it,
  every warning is on time and the cost is the same to 0.01 M a step.
- **Not built: the rest of `set_walls`' skip.** Its key is still each cell's revision (Stage 75), and each wet
  contact's read keeps its liquid's matter revision (Stage 256: `into_water` reads the liquid's own properties). The
  bath's ice melts, dews and swaps air every step, so the work runs every step; what is left of it is mostly reading
  its inputs (an activity, a floor's boil, a fill), 3 to 4 % of the counted steps. To skip it by the grid, the
  liquid's properties `into_water` and `densest_span` read would be read on a grid of their own and fed to them so,
  in place of the matter revision.

Why the profile is still made so often: of 78,365 profiles made over a pace of the demo (every sample, both speeds),
the inputs that moved were what passes in (in 75 % of them), the cells' temperatures on 0.01 K (the flask on its
burner, the wash bottle cooling in the bath, the crucible) and what passes out. Those vessels warm or cool by more
than 0.01 K a step; on that grid their profiles are new each step.

**Its effect on digests**, held to the base build's records as above: every digest moves, every reading within its
instrument's resolution.

| Experiment | Readings moved | The most, of its resolution | Which |
|---|---|---|---|
| alum | 2,068 | 0.17 | the bath's water, 439.3817 to 439.3834 g |
| demo | 1,942 | 0.065 | the bath's ice, 27.5395 to 27.5389 g |
| copper_cycle | 1,572 | 7.5e-4 | the funnel's water |
| titration | 105 | 6.9e-5 | the flask's pH |
| activity_series | 454 | 4.3e-6 | |
| separate | 220 | 3.3e-5 | |
| demo session | 984 | 0.0098 | the flask's crystals |
| pressure session | 174 | 0.12 | the sealed bottle's celsius just after its burst |

The ice baths' melt is the largest: a bath's ice melts by what its walls pass over the whole lesson, so a grid's bias
there is summed over hours (above). Each moved record is made again at the land (`make records`), within resolution.

### Tests

- `chem_tool verify ID --modes strict --check` against the base build's own records (demo, separate, copper_cycle,
  alum, activity_series, titration) and `chem_tool run data/sessions/NAME.json --check` (demo, pressure), each rule's
  build: above.
- `tools/check_lab_state.py` (ctest `lab_state_declared`): every new member declared (`puddle_shapes`, `profile_key`,
  `knots_read`, `knots_read_of`, `strain_read_k`: derived, made again as a lab loads).
- lab_tests on GitHub's runners (`make remote-check AREA=lab LSF=...`): test_rivulet, test_walls, test_shock,
  test_puddles, test_over_brim, test_glassware, test_lying, test_bath, test_cold_deposits_lab, test_condensation_lab,
  test_shell, test_crucible_lab, test_pressure_lab, test_copy, test_soot, test_resting_lab: 162 of 163 cases passed. The
  one failed, test_puddles' "an acetone puddle ... in dry air it is gone within the hour" (gone in 4200 s, not 3600),
  fails the same with the base's sources (1345's tip, built here: gone in 4200 s, its coldest -36.95 C): not this
  stage's. (1345 merged again carries its fix: it passes below.)
- Rule 4, on 1345 merged again: `chem_tool verify ID --modes strict --check` against that tip's own records (demo,
  separate, copper_cycle, alum, yield, titration, buffer, activity_series) and the demo session: above. On GitHub's
  runners, chem_tests' invariants, equilibrium (its new case: a brine ten microkelvin warmer rests unsolved, a kelvin
  warmer is solved again, a retable forgets), guide_dry_grains, corpus, film_settle and alum: 74 entries passed; lab_tests'
  test_puddles, test_filter_cake, test_tutorial, test_guided, test_copy and test_bath (a copy and a save, loaded, go on
  as the lab: D2 with what each solve left saved) in one run: 68 of 68 cases passed. `data/schema/chem-save-2.json`
  written again (`"solved"`).

### Rule 3: not built

In the counted steps `swell_liquids` is 0.35 % and `floor_now` none: a vessel under 60 C and not swollen already
returns at once except where heat comes in (Stage 867), and then only `fill` and `warn_boil_over`'s kept "safe" walk
(Stage 989) run. A bound that skips that `fill` and is the same result needs what it holds bounded without reading
it: V1 bounds it by its volume and its brim, but the kept safe walk is a hundredth over what it held, never its whole
volume, so the bound would never skip. The warning is of what happens once it boils, so how far below boiling it is
says nothing. Left.

### Rule 4: a cell near what its last solve left rests (GAME_SPEC §8 "Taken")

`Simulation::project` solved an open cell afresh on any exact change of it (Stage 64's `rest_key_` keeps only a cell
left exactly as it was found at rest). Now each open cell keeps what its last solve left (`Simulation::SolvedAt`: its
amounts, its temperature, the pressure the solve read). A cell is not solved again while both hold:

- every species within the step guide's floor of that state (GUIDE_FLOOR of the cell's matter, or GUIDE_QUANTA),
  none come from nothing or gone; its temperature within GUIDE_KELVIN; the pressure the solve reads within GUIDE_FLOOR;
- no fast reaction would move a quantum of it: each the cell holds anything for (`fast_by_`) asked by `reach`, as the
  step's own settling asks it, to one quantum.

It then rests (`rest_key_` kept) as a cell the settling found nothing to move in. The drift is measured from the last
solve, not the last step, so a slow one is solved once it passes the floor. A sealed or pressed cell and a speck
(Stage 1345) keep none and are taken as before; `retable` (a knob's laws) forgets every one. It is state: a save holds
it (`"solved"`, from 1375, not digested: what the cells hold is, and this decides only whether a cell near it is solved
again), so a loaded or copied lab rests where the saved one would (D2: test_copy, test_bath's saves pass). Nothing
changes a cell but what changed it before: a rest moves nothing, and the solve and the settling are as they were.

**The variants, measured** on the demo (the merged tip, `pace demo` whole, a switch in one build):

| Variant | Whole lesson | Against none |
|---|---|---|
| None (the solve on any change) | 86.22 G | |
| A: near its last solve, the solve skipped and the step's own settling (a reaction at a time) takes it | 86.82 G | +0.60 |
| B (built): near it, and no fast reaction would move a quantum: it rests; else solved | 84.87 G | -1.35 |
| B, the reaction found moving last asked first | 85.00 G | -1.22 |
| Near it alone: rests (no reaction asked) | fails P1 at step 1,238 | |

Of 413,000 solvable cells asked over a pace of the demo, 301,000 (73 %) stood near their last solve; 158,000 of those
rested (no reaction moved a quantum), 143,000 had one that would and were solved. The other 103,000 had a species past
the floor (5,000 the temperature, 1,500 a species come or gone, 2,000 never solved). Asking every reaction costs some
5,400 instructions a cell (B's check, made and ignored: +1.64 G); a near cell's solve, what a rest saves, some 19,000.
So the solves rule 4 takes away are the cheap ones, of cells near their balance: the dear ones are cells that moved,
and the draft's 1.2 to 1.5 M a step (read off the solve's share of a profile) was never in near cells. Asking the
reaction that moved last first saves nothing (a cell that rests asks every one). Resting near cells without asking
breaks P1 (a cell left off its balance by a whole quantum: the demo's flask, water's vaporization at -6.8 J/mol).

**Its saving** (`chem_tool pace ID -v`, the whole lesson, instructions; the merged tip with and without rule 4):

| Experiment | Without rule 4 | With it | Saving |
|---|---|---|---|
| demo, the whole lesson | 86.31 G, 10,277 steps | 84.93 G | -1.38 G (-1.6 %) |
| demo, from step 31 | 73.79 G, 6,672 steps: 11.06 M a step | 72.79 G: 10.91 M a step | -1.00 G, -0.15 M a step (-1.4 %) |
| yield | 57.47 G, 4,586 steps | 56.90 G | -0.58 G (-1.0 %) |
| separate | 20.36 G, 3,313 steps | 20.16 G | -0.20 G (-1.0 %) |
| copper_cycle | 78.07 G, 4,637 steps: 16.84 M a step | 64.64 G: 13.94 M a step | -13.44 G (-17.2 %) |
| alum, to step 19 | 194.80 G, 12,004 steps | 193.43 G | -1.38 G (-0.7 %) |
| alum, the whole lesson | 394.65 G, 19,168 steps | 390.89 G | -3.76 G (-1.0 %) |

copper_cycle's is the large one: its solutions hold many fast equilibria together (copper's ammines and hydroxide,
ammonia's protonation, the carbonates, water's ionisation), so a near cell's solve there is dear, and its cells stand
near their balance for many steps between gestures. The demo's near cells are cheap to solve (water and its salt, the
bath's ice): rule 4 gives it 0.15 M a step of the 3.1 M it is over main's, not the 1.2 to 1.5 the draft read off the
solve's share of a profile.

**Its effect on digests**, held to the merged tip's own records without rule 4 (`verify ID --modes strict --record`
by it, `--check` with the rule):

| Experiment | Readings moved | The most, of its resolution | Which |
|---|---|---|---|
| alum | 1,477 | 0.283 | the bath's water, 439.3031 to 439.3003 g (its ice 2.8 mg more) |
| demo | 1,336 | 0.012 | the bath's water, 432.6064 to 432.6063 g |
| copper_cycle | 198 | 0.067 | the flask's celsius, 31.732 to 31.739 C |
| yield | 116 | 0.021 | the beaker's celsius |
| separate | 31 | 2.8e-9 | |
| titration | 6 | 5.2e-10 | |
| buffer, activity_series | none | | the same, digest for digest |
| demo session | none | | reproduces its record, digest for digest |

Every reading within its resolution; none moved past a third of one, so the rule stands as built. The ice baths again
take the most: a bath's ice melts by what its cell's settling takes each step, summed over the lesson, and a rest
leaves a joint balance to the reactions' own quanta. (alum's figure is the measuring build's, the rule behind a switch:
the built one gives every other experiment's the same to the reading, and its own alum check ran past this machine's
five minutes while it was full.)

What is left of rule 4's ground: the demo's dear solves are of cells that moved past the floor or have a reaction to
move (a bath's ice melting, a wash cooling, air swapped): 103,000 and 143,000 of its 413,000 asked. Solving those
cheaper (a solve warm-started from the last one's answer, or the step's settling for a cell with one reaction to
move) is the solver's own work, not a rest; and asking every reaction to rest costs 5,400 instructions a cell, which a
cheaper test (the affinities of all at once, of one activity evaluation) could cut.

### Left, outside these rules

Each is general and none moves a result where kept by what decides it:

- `item_read_view` (`watch_reading`, `signals_step`): 6 % of the counted steps, a whole item's view made to read one
  quantity a step.
- `set_stirring` -> `settle_set`, `floored_of`, `whole_of`: 2.4 %.
- `set_brims`: `fill` and `surface::of` of every open vessel a step, 1.9 %.
- `set_puddles` and `follow_puddles`: a puddle's pool made again as its volume changes each step, 1.1 %.
- `glass::Vessel::level`'s search, 0.8 % (above).
