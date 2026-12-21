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
- **specific_heat 4: a cause of its own, the pour's start.** Its tutorial's step 4 has no gesture: the find is step 3's
  "pour" click's first frame of the lab (its 7.783 s; a frame of 31.8 ns, two of the lab's ticks, after the clock stood
  still for the panel). The scenes either side do not hold the same bodies: every body past the third moves by hundreds
  of pixels, one more in the after (the stream the pour starts), and the cylinder gains a liquid's lie. Steps 2 and 6
  (the other panel pours, into the cup) each end in the same find, at the vessel poured into: the cup's first water
  stands whole in it at once (the walk's picture at 12.6 s). Nothing floats in any of them: the row is the panel pour's
  first frame, split off (Open).

## 3. The way (inbox questions 74 and 75: the floating heap here, a hair of a slab seen through in Stage 646)

- **A floating place floats about its waterline.** What a liquid bears floats with the share of its bulk its density
  over the liquid's (its solids' mass over the liquid's density, over their volume) under the surface and the rest over
  it, as Archimedes has it. At the depth that just bears it that is where it stood: the liquid then just fills the pores
  of the part under (§11 "A pile its liquid cannot bear"), so its underside is on what lies under it.
- **It keeps its heap.** Its top stands at the angle of repose it stood at on the floor. A grain pile's angle of repose
  does not depend on gravity, so buoyancy alone does not slump it: there is no spreading to give a rate to (the inbox's
  "a rate from physics": physics gives none).
- Drawn: a slab may stand over its liquid's surface, and carries its heap's cone, in the pass and the truth alike.

What the code does:

- **The lab** (`slabs_of`, `lab_pouring.cpp`): a place that hangs at the liquid's surface keeps its solids' volume and
  mass; it is drawn about its waterline, `under = mass / (rho_liquid * volume)` of it under (clamped to 0..1), its
  underside `waterline - under * bulk`. `ItemView::over_ml` is what of its solids stands over the surface (cm^3 of
  their own), taken from the liquid's level where the scene finds it. `follow_strata` keeps `Item::afloat` as what
  comes off its floor first lay (where its grains arrived, its slope, whether it rained: the deposit that held the most
  of what floats), saved and not digested; it is cleared when nothing floats. A surface slab carries its `apex` and
  `slope`.
- **The scene** (`optics_scene.cpp`): the liquid's level holds `condensed_ml - over_ml`; a slab's levels over the
  surface take as much more of the vessel's room. A surface slab with a slope stands as its deposit would alone on the
  floor (`contents::stack_of`, `contents::lying`): its flat part to a level and the cone over it, lifted to its place.
  The cone goes in the shape block's nineteenth and twentieth vec4s (`RAFT_LIE`; `SHAPE_BLOCK` 18 to 20), drawn where
  it was by Stage 553's rule with the slabs.
- **The pass and the truth** (`optics_pixel.glsl`, `optics_trace.cpp`, `optics_reference.cpp`): over the liquid's
  surface a slab's levels and the cone are the solid (medium 4, `SEDIMENT`); the cone is a ninth inside surface
  (crossing 9, its normal the pile's); a ray that ends in it takes its top slab's colour (`stratum_of`).

- **What would reach under the floor** (its waterline less its share under, below the floor): it fills its liquid and
  the floor holds it, its liquid in its pores, drawn as before to the surface (salt water's ice in a tube, before it is
  a block: drawn lifted, its top stood 1.45 cm over the block's that followed; held, it comes to be a block moving at
  most 0.013 cm a second, ctest `freezing_lab.5`). A body's slabs stand over its surface only where something floats
  over it (the lie's `RAFT_LIE + 7`): else its top slab is drawn past the surface and cut by it, as before.
- **A column's bands** leave out what stands over the surface (`layered_ml`), as its liquid's volume does: else every
  boundary under a floating layer was drawn some 0.01 to 0.02 cm low (ctest `density_column.3`).
- **The pass's cost.** The cone is met by its levels (`raft_met`: a root between its base and its apex is a crossing
  into the solid, so no two probes of the medium as `inside_nearer` makes), and tested in the floor pile's one
  `inside_cone` (over the raft's base nothing of the floor stands); a slab over the surface is the same `slab_at` as one
  under it. Every pass within 2 % of its budget (the most +1.85 %, CORNERS_GROUPS), recorded
  (`tools/pass_budget.json`, `tools/shader_budget.json`: 27 lines, one function, `raft_met`).
- **Tests restated:** a floating layer's top held to the surface (`strata_lab.17`, `density_column.1`) is held to its
  waterline instead: polypropylene's share under it 0.905 / 0.998.

Walked again (freezing_ideal, on this machine): step 8's row is gone and no row is new; step 9's is 16 samples by 6.1
(19 by 6.3 before), the tube's first hair of ice (Open).

## Open

- **A hair of a slab seen through** (freezing_ideal 9, freezing_point 12): the first ice in the tube is opaque at any
  thickness. Scoped as Stage 650 and deferred (inbox question 87, on the user's behalf, 2026-12-21: a deep renderer
  problem, and the rows it would touch are a real sudden event, the dendrites forming within a frame, so it would make
  them fainter and may not clear them). What is known, for a later attempt:
  - *Today.* A ray that meets a slab of what lies off a floor (Stage 485's creams and beads, this stage's floating heap,
    the first ice) stops there as a solid: in the per-pixel trace twice (the group's trace, `inside_medium` returning 4:
    `r.solid`; and the body's own crossing, `slab_met`), and in the CPU truth (`medium_at`: SEDIMENT). Its colour is its
    grains' deep reflectance (its `SEDIMENT_SLABS` key), whatever its thickness.
  - *The physics.* Ice in water barely scatters: its index 1.31 against 1.33. A slab 1 cm deep of 100 um grains packed
    to a third scatters some 90 a cm, nearly all of it forward (g near 1 for a relative index of 0.98): a transport
    depth tau' of about 0.1 to 1 — seen through, where it is drawn opaque white. A cream of dense grains in air-free
    liquid is deep (tau' over 5) and right as drawn.
  - *The design (option A of question 87).* A ray goes into a slab whose transport depth over its thickness is under
    the deep limit, in place of stopping: along its chord e^-tau' passes, and Stage 457's two fluxes, `diffused(1 -
    e^-tau', r_wet)`, add the room's light (its row the wet one, Stage 457's `mie::wet_reflectance`). tau' from its
    grains: their Mie transport extinction as Stage 457's cloud's, their size the solid's own, their index against
    its liquid's. A deep slab stays exactly as it is (bit for bit there). The body's haze path (`haze_along`, by height
    through `held_at`) cannot hold it as it is: it carries one cloud's colour a body, not a slab's own solid. Both trace
    paths and the truth; the pass's budgets likely 1 to 3 % more; pictures move only where slabs are thin. Size L.
  - *Option B, ruled out:* a thin slab's colour paled by the two fluxes' thin limit with rays still stopping: cheap,
    still nothing seen through it, still wrong for ice.
- **Two bath rows this stage shows** (freezing_point, both of the ice-salt bath; taken with the inbox's request 85). The
  heap at its waterline shows what the slab pinned to the surface hid:
  - *Step 11, 49 s* (13.2, 6 tiles; main's step 11 water row, 13.0, 4 tiles, the same moment, named by another tile): the
    floor model's. The bath's ice stands at its threshold (the liquid it needs to float 60.106 mL, the liquid there
    60.136 mL) and `aground` is yes or no, so its 78 mL lift in one step. Owner: Stage 650, the pile leaving its floor
    at a rate.
  - *Step 12, 168 s* (9.9, 5 tiles): not the floor model. The ice is afloat before and after, its slab the same across
    the step the walk flags (31.47 to 161.99 mL); in the next lab step (168.23 to 169.04 s, one step of 0.8 s at the
    play's speed) the stirring lifts 42 % of it into the liquid (Stage 513's lifts, `settle`: the rising set's held
    share 0 to 27 mL). The lift is a rate, Kynch's zones over the step, but the walk read no lab state inside that
    step. Owner: Smooth's next SM1 stage (the inbox, 2026-12-21), which owns main's other standing rows; to the step
    guide (a process telling the guide what drives it, T-GEN's F7) if it finds that the cause. Its record row carries
    the owner (`tools/smooth_record.py` keeps a row's `owner` while the row stands).
  - *Recorded at the sign-off* (`make smooth-record ID=freezing_ideal,freezing_point APPROVED=1`, run 50753632408):
    the two rows above, and two more not this stage's: freezing_point step 12 water (6.5, 2 tiles) and freezing_ideal
    step 9 water, the real lab (6.1, 1 tile), main's own walk at c6509e5a3 (run 50715737092) finding both as new. They
    are "the jump back", the first ice in a freezing tube (inbox q75; request 82's attribution): owner Liquids. Their
    likely ends: the slab's opacity by its thickness (Open, above), or accepted as a real sudden event (dendrites form
    within a frame), the user's call. Gone: freezing_point steps 8 water, 9, 11 water and 14; freezing_ideal step 8.
- **A panel pour's first frame** (specific_heat 4, with its steps 2 and 6): the stream and the first liquid in the
  vessel poured into stand whole at once. The pour family's, not what floats: told to the inbox with this stage's
  sign-off.

## 4. Phases

| Phase | What | State |
|---|---|---|
| A | The four rows walked, each cause | done |
| B | A floating pile drawn as the heap it is, lifted (the hair of a slab: its own stage) | done |
| C | specific_heat 4: the pour's start, split off | done |
| D | Records; the look; the inbox's sign-off | |
