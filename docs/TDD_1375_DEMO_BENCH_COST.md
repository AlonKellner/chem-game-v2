# TDD 1375: the demo's bench at main's cost a step (draft)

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
