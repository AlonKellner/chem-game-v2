# TDD 645: what comes to float keeps its picture (Stage 645)

GAME_SPEC §11 "What floats" (Stage 485), §12.8 and §18 SM1. The inbox's, on the user's behalf (2026-12-20): the four SM1
rows that Stage 589's wall heat brought (freezing_ideal steps 8 and 9, freezing_point step 12, specific_heat step 4).
The way chosen (inbox question 74, A): a pile that comes to float keeps its shape; any spreading from physics, not a
tuned number; specific_heat 4 studied here, split off if it is a cause of its own.

## 1. The rows

Walked on the runners on main at faa93e73a (runs 50671510021, 50676498489, 50680419813):

| Experiment | Step | Thing | By eye | Tiles | The lab's clock |
|---|---|---|---|---|---|
| freezing_ideal | 8, Below 0 C, still liquid | the bath (its tile reads "water") | 8.7 | 2 | 68.137 s |
| freezing_ideal | 9, The jump back | water (the real lab's tube) | 6.3 | 1 | 211.000 s |
| freezing_point | 12, The jump back | water | 6.5 | 2 | 203.710 s |
| specific_heat | 4, The warm water settling | warm | 10.7 | 2 | 7.783 s |

Each is at once at the walk's floor (frames of 0.3 ns, under one tick of the lab's clock): a switch, not a change drawn
too coarsely. `LAB_SMOOTH_STUDY`: each differs in the scene's lies and shapes by the 1e30 a slab's "none" is (the
§12 slabs of SLABS_LIE).

## 2. Found

- **The bath (freezing_ideal 8).** Its 110 g of crushed ice stands on its floor as a heap, its apex over the brine,
  until the meltwater fills its pores (§11 "A pile its liquid cannot bear"); at 68.13 s it floats, 78.2 mL of it, at
  once. The underside comes off the floor without a jump (Stage 485's test), but the picture jumps: grounded, the
  sediment's bed and heap; floating, a level slab hung under the liquid's surface, from the surface less its bulk to
  the surface (`slabs_of`: `hangs`). Floating ice stands partly over its liquid; the slab has none of it over.
- **The tube (the jump back, freezing_ideal 9 and freezing_point 12).** Not a block (`block(x)` false throughout) nor
  aground. At 211.000 s the real lab's water is at -9.85 C with no ice; a step later (211.87 s) it holds 1.4 g at
  -0.19 C: the freezing is fast, as in a real tube. What is at once is the first speck: a slab a hair thick at the
  surface, and a ray that ends at the liquid's surface takes the colour of any slab within 2e-3 cm of it (the shader's
  `stratum_of`), whatever its thickness.
- **The bath, closer** (the walk's picture, enlarged): before, the ice a heap whose apex stands a centimetre over the
  brine; after, a level top at the brine's surface. At 67.5 s the floor holds 9.9 mL of salt and 78.3 mL of ice in two
  strata; a step later the salt alone (its strata cleared, `follow_strata`), the ice a slab under the surface. Floating
  ice in this brine is some 0.8 under (0.917 against about 1.15): the slab took its top down by a fifth of its bulk,
  some 0.9 cm, and its apex away.
- **specific_heat 4**: a lie at once on the warm cylinder just after its pour; the scenes either side differ in more
  (the screen moves on), cause not yet found.

## 3. The way (inbox questions 74 and 75: the floating heap here, a hair of a slab seen through in Stage 646)

- **A floating place floats about its waterline.** What a liquid bears floats with the share of its bulk its density
  over the liquid's (its solids' mass over the liquid's density, over their volume) under the surface and the rest over
  it, as Archimedes has it. At the depth that just bears it that is where it stood: the liquid then just fills the pores
  of the part under (§11 "A pile its liquid cannot bear"), so its underside is on what lies under it.
- **It keeps its heap.** Its top stands at the angle of repose it stood at on the floor. A grain pile's angle of repose
  does not depend on gravity, so buoyancy alone does not slump it: there is no spreading to give a rate to (the inbox's
  "a rate from physics": physics gives none).
- Drawn: a slab may stand over its liquid's surface, and carries its heap's cone, in the pass and the truth alike.

## Open

## 4. Phases

| Phase | What | State |
|---|---|---|
| A | The four rows walked, each cause | in progress |
| B | A floating pile drawn as the heap it is, lifted; a hair of a slab coloured by its thickness | |
| C | specific_heat 4 (or its own stage) | |
| D | Records; the look; the inbox's sign-off | |
