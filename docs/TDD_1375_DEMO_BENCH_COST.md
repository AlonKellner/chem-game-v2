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
| Rule 2 | 88.72 G | 75.77 G, 6,674 steps | 11.35 M (-0.46) | 1.43x |
| Rule 1, the profile (and the knots' reads of it) | 86.32 G, 10,277 steps | 73.61 G, 6,672 steps | 11.03 M (-0.32) | 1.39x |
| Rule 1, the strain | 84.70 G | 72.12 G, 6,672 steps | 10.81 M (-0.22) | 1.36x |

In all, -1.00 M a step from step 31 on (-8.5 %), -7.2 G over the lesson.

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
  (`gridded_share`: the mantissa to 14 bits, 1/16384 at most), the temperatures they pass toward to WALL_GRID_K. The
  profile is kept while those and its cells' temperatures (already on WALL_GRID_K) stand (`Item::profile_key`): a hit
  is the profile made again of the same numbers, so a loaded lab, which makes it fresh, makes the same one. Its hoop
  stress (`shock::hoop`) is read of a new profile alone (Stage 714's `profile_made`), so it follows.
  A 10-bit grid saved 0.07 M a step more and moved the demo's bath's melt by 4 of its readings' resolutions (0.04 g
  of ice over the lesson): what passes, rounded, is a bias held over hours. With 14 bits every reading of the six
  experiments below stays within its resolution.
- **Its strain** (`strain_walls`): skipped where its own cell, its rings and every cell its rings pass heat with stand
  within a kelvin of where they stood at its last full read, and nothing is carried of a contact (the onsets under
  0.05, as the "within a kelvin of the room" shortcut already asks): it stands as last read, hoop and all
  (`Item::strain_read_k`, not saved: a loaded lab reads in full at once, as it reads its hoop).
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

**Its effect on digests**, held to the base build's records as above (every reading within its instrument's
resolution but one session's):

| Experiment | Readings moved | The most, of its resolution | Which |
|---|---|---|---|
| demo | 1,856 | 0.30 | its first warning's time, 1796.56 s to 1796.87 s: the strain rule's (it moves nothing but the strain's notices; the profile alone moved it 0.03) |
| alum | 2,173 | 0.70 | the bath's water and ice, 0.007 g |
| copper_cycle | 1,405 | 3.4e-4 | the beaker's celsius |
| titration | 145 | 6.9e-5 | the flask's pH |
| activity_series | 490 | 5.0e-6 | |
| separate | 237 | 3.1e-6 | |
| demo session | 1,018 | 0.26 | its first warning's time |
| pressure session | 241 | **2.97** | the bottle at the "wait" that ends at its burst (1283.2 s, 0.04 s earlier): its celsius 104.71 to 104.41, its nitrogen 0.2095 to 0.1995 g (1.0); every other reading within 0.04 |

The pressure session's two are a threshold's: its bottle's burst 0.04 s sooner (within its time's resolution), read
just after it while the bottle empties. The profile alone moves them (the strain rule adds nothing there). For the
user (`make approvals`, once its records are made).

### Rule 3: not built

In the counted steps `swell_liquids` is 0.35 % and `floor_now` none: a vessel under 60 C and not swollen already
returns at once except where heat comes in (Stage 867), and then only `fill` and `warn_boil_over`'s kept "safe" walk
(Stage 989) run. A bound that skips that `fill` and is the same result needs what it holds bounded without reading
it: V1 bounds it by its volume and its brim, but the kept safe walk is a hundredth over what it held, never its whole
volume, so the bound would never skip. The warning is of what happens once it boils, so how far below boiling it is
says nothing. Left.

### Rule 4: not touched (Stage 1376 may overlap)

`EquilibriumSolver::settle` is 24 % of the counted steps after rules 1 and 2 (sampled); the draft's profile put
+246 ms of 773's +1,015 ms over main there (`project()` solving again on any exact change, `rest_key_`). A cell resting
while its change since its last solve stays under the guide's floor would save most of that extra: some 1.2 to 1.5 M a
step from step 31 on, by the draft's shares. Left for after Stage 1376 (the guide judging a species by its
components' share).

### Left, outside these rules

Each is general and none moves a result where kept by what decides it:

- `item_read_view` (`watch_reading`, `signals_step`): 6 % of the counted steps, a whole item's view made to read one
  quantity a step.
- `set_stirring` -> `settle_set`, `floored_of`, `whole_of`: 2.4 %.
- `set_brims`: `fill` and `surface::of` of every open vessel a step, 1.9 %.
- `set_puddles` and `follow_puddles`: a puddle's pool made again as its volume changes each step, 1.1 %.
- `glass::Vessel::level`'s search, 0.8 % (above).
