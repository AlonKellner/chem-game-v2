# TDD 1345: the trace film's settle

Stage 773 brought the lessons' carried films: a cake's liquor on a tip, a bed's into a dish, dried there on hot glass or
cooled in the room. Its pace (q1310, the inbox) owed the truly slower share, what each step cost over main's at the same
steps: yield about 50 G, separate 26 G, copper_cycle 178 G, demo 50 G, and alum's third part, 14x its record's longest
command. Stage 1345 pays it from the kernel, where it was spent: the step's settle of a dried microgram film.

## The cause

Replayed alone (the settlings' corpus, `chem_tool pace --corpus`, made again as `test_corpus.cpp` makes a line, the solve
on), copper_cycle's cooling dish at "Out, to cool": 0.5 g of copper under 48 ug of water, 1e-7 mol each of bisulfate,
magnesium, nitrate and chloride, four salts crystallizing from it, at the activity model's range's edge (20 mol/kg).

| What | Before | Why |
|---|---|---|
| A solve's rounds | 57 to 75 | The solve began free of the range's edge though the cell stood at it (ionic strength 0.99999 of it). The first round, the ideal slope's, took the film far past (its water up a sixth, its last sodium nitrate dissolved): the bound then held, and a score of part steps (take 0.001 to 0.3) came back, the salts leaving and joining at each rest |
| Solves a step | 16 (8 passes, a solve and a dry solve each) | Stage 256's passes go on while each crystallizes something: at the edge each freed ten quanta of the film's 1.77e6 of water, and every pass ran, every step |
| separate's dish | 30 to 71 rounds a solve | A dried dish keeps a dozen quanta of water on its salts (ions a quantum each, at the edge): the solve crawled to that speck in part steps |

## The rules (general: no experiment, species or vessel named)

1. **A round's step that would take a cell within the range past its edge is taken to the edge, and the edge holds
   from the next round** (`equilibrium.cpp`, `open_from`: the point found by halving the step, `TO_EDGE` 40 times). The
   rounds' slope is an ideal mixture's; at 20 mol/kg the coefficients turn faster than it says, so a full step from a
   film just inside the edge went far past. With it, two smaller rules of the same hold: the edge binds only past it by
   more than the numbers can tell (`EDGE_NOISE`, 1e-12 of the range's sums: a cell let go at the edge stands at it to a
   part in 1e16, either side, and bound again at once on that noise), and a solid joining at rest lets the hold go
   where its multiplier pulls the other way (a film held at the edge while its salt joins, its water fixed, as the dry
   solve's is, otherwise crawled). A first try, beginning a solve held where the cell met it at the edge, kept a salt
   film in dry air from crystallizing (`test_alum.cpp`, Stage 256's): the dry solve's answer lies inside the range.
2. **The dry passes end when a pass moves the cell by no more than the step guide's floor** (`settle_cell`): a pass whose
   dry solve and solve moved no species by more than GUIDE_FLOOR of the cell's matter, or GUIDE_QUANTA, is the film drying
   slower than passes can help; the next step's settling takes it on.
3. **A speck of liquid, fewer quanta than GUIDE_QUANTA, is left to the step's own settling** (a reaction at a time, to its
   quanta), as Stage 560 leaves a speck of mixed liquid: no solution the activity model can say.

## Figures

`chem_tool pace ID` at the 10x cap, in instructions (G); main's record is `data/pace.json` on main. The truly slower
share (b) is what a run cost over its samples at main's cost a sample (main's work over its samples): the longer lesson's
samples at main's pace are (a), unchanged here.

| Experiment | main's record: work, longest sample | 773 at the gate (q1310) | 773 with its trace rule | 1345 | (b): 773 at the gate, 1345 |
|---|---|---|---|---|---|
| yield | 7.5 G, 0.59 G | 106.6 G, 30.6 G | 71.1 G, 8.43 G | 56.2 G, 6.52 G | 81.4 G, 31.8 G |
| separate | 4.2 G, 0.58 G | 42.2 G, 2.88 G | 42.2 G, 2.88 G | 21.5 G, 1.13 G | 24.0 G, 3.3 G |
| copper_cycle | 27.9 G, 5.11 G | 197.1 G, 23.6 G | 211.8 G, 22.7 G | 88.0 G, 5.68 G | 124.0 G, 15.0 G |
| demo | 31.1 G, 1.05 G | 91.5 G, 2.77 G | 91.6 G, 2.77 G | 92.1 G, 2.79 G | 33.3 G, 33.9 G |
| alum | 365.2 G, 4.41 G (233 steps) | | 435.4 G, 63.2 G (1531 steps) | 403.4 G, 56.0 G (1514 steps) | |

copper_cycle's longest sample is main's own again ("It turns black", 5.68 G against 5.11 G): its cooling dish's worst
sample (+420 s), 22.7 G, runs at 31 lab seconds a CPU second against 5.4, some 4 G, the settle still most of it (63 %):
the film's few rounds a solve, a step. separate's cooling dish runs at 120 to 180 lab seconds a CPU second against 43.

## What is left

- **demo** is no film's: its samples run at the cap, each step's cost half again main's in the lab (`lab` 40 % of a
  sample against main's 30 %): the bench's four new things (the suction flask and its pump, the crucible, the ice bath,
  the wash) are stepped every step. A lab stage's, not the kernel's.
- **yield**'s pour (379 steps a sample against main's 85) is the hot beaker's wet bed: its temperature and the funnel's
  water hold the step, real transients of 1167's kept liquor on hot gauze.
- **alum**'s burner step (1514 steps against the record's 233) is held by the step guide, not the settle: the dish's
  carried acid liquor, 15 mg of water on a gram of alum (a quarter of its matter, no trace), heated fast; the guide holds
  each species of it by its own share, and its aluminium hydroxo ion (172 quanta, 5e-6 of its aluminium) and hydrogen
  ion, set by the solve again every step, hold it most (960 and 161 of 1514 steps). Measuring a species the fast solve
  sets by its components' share would free it; that changes the guide for every solution (a titration's pH is such a
  species), a stage of its own.
