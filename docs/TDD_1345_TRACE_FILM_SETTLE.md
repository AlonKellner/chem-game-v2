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

(to come: each experiment's pace before and after, against main's record)
