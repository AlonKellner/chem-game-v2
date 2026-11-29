# TDD 112: Side by side (Stage 112)

## The request

While Stage 110 (electrochemistry) was planned, the user asked (2026-11-28): "If this introduces any horizontal
asymmetry in some vessels, make sure to simulate them as two connected horizontal cells/vessels, each with its own
layers as usual, but also there could be a gradient between those horizontal cells, for example voltage, or
concentration, or temperature, or color. It should be represented visually and in the simulation, the horizontal
gradient should have a role like all gradients so far." Electroplating puts two electrodes in one beaker: the anode's
side grows bluer, the cathode's paler. GAME_SPEC 0.112.0.

The user's choices (2026-11-28):
- split **where an asymmetry arises** (a general mechanism; the electrodes are Stage 110's);
- **one rule for current through any solution**, each ion by its transport number (Stage 110's);
- **this mechanism first, on its own**, then Stage 110 on top of it.

| Phase | Topic | Status |
|---|---|---|
| 112.1 | Spec (§6 Side by side, §12, §18 L2, §20); the lock exchange's source read and its row verified | Done |
| 112.2 | The core: two chains under one top, side edges, split, join and hold, the sideways processes, L1 and L2 | Done |
| 112.3 | The lab: views, walls, save and load, the digest, a bench set out split, the experiment `sides` | Done |
| 112.4 | The drawing: each side's band table, the side picked in the vessel's frame in both tracers, O1, the signature | Done |
| 112.5 | Docs, `make gates`; the user's sign-off | Done (signed off: "Approved, merge and proceed") |
| 112.6 | A porous divider and the experiment `divider` (the user's request) | Done |
| 112.7 | The exchange by height, the sides one again by height (the user's test) | Done |
| 112.8 | The gradient across as a profile (the user's proposal; adaptive columns set aside) | Done |

## 112.1 What there was

A vessel was one column (Stage 47): its top (its wall, its gas, its uppermost liquid) and one chain of layers under
it; `find_columns` walked one chain a top; the lab's `layers_of` one chain; the scene drew its layers as level bands
read by the screen's y alone.

## 112.2 The core (`src/strata.cpp`, `src/world.cpp`, `src/invariants.cpp`)

- `CellMeta::share`, `side`, `held` on a split vessel's layers; `Edge::side` between every layer of the left and every
  layer of the right (liquid and solid, no gas path, no column edge: nothing that reads columns or gas paths changes).
- `find_columns` gives a `Column` per chain (its share and side from its head) and a `Sides` per split vessel (the side
  edge between each two of their cells). `levels_of` reads a side's heights at its volume over its share.
- `Simulation::split_vessel(top, share, held)`, between steps, refused for a sealed vessel: a block of spare layers,
  a right chain as long as the left, each layer's right share of all it holds across, the vessel's uppermost liquid into
  a place at the top of each side. `join_vessel` over a step (each of the right's layers into the left's at its height;
  `World::unsplit` closes the emptied right as the step ends: a transfer ran along the edges it closes, so not sooner,
  C7). Joined at the step's start once every two facing layers are alike, unless held (`hold_sides`); a sealed one at
  once. `grow_columns` keeps a spare under each side and links any side edge missing (a bench builds none).
- The top keeps a **surface film** over both sides (evaporation and gases dissolving, as a top's liquid; at most
  0.25 mm and a tenth of the liquid); what comes into it past that is shared out by share (`share_out`), before each side
  stratifies; the film never merges with, overturns into or is split from a side's layer, and a pour's jet is not run
  into a split vessel.
- `sideways()` after both sides stratify: one level; the **lock exchange** at Rotunno et al. 2011's constant state
  (0.4746 √(g′H) at half the depth, `docs/DATA_SOURCES.md`); a stirred vessel's turbulence across; Fick's and Nernst and
  Planck's law across each overlap (`diffusion_moves`, the column's own, factored out, the same to the bit); the top
  sized over both sides. Side edges' conductances set in `configure_columns`. The overflow counts a split vessel's
  sides and top once and spills from each side by share.
- **The closure** (Stage 89, `src/closure.cpp`; chem-game-v2-8d's finding): an open split vessel at a conduit's end is
  one node of both sides' parts, each lifted up its own side (`Node::over`), what stands at a port ordered by height
  over both sides (`Part::bottom`, `column_bottoms`). A sealed vessel is never split, so no closed node is.
- **L1** walks every chain under a top; **L2** (new): a left and a right, every layer on its column's side at its share,
  the shares the whole, neither side past its share while the other holds anything, a side edge only between the
  sides of one vessel.

Gates (`native/tests/test_sides.cpp`, eight cases): the partition's offset and length against the disc segment's
closed form; a split and a join, every species and the energy exact, the layering kept on each side; the lock
exchange's current in a step (the model's against the closed form at the source's constant state, within 2 %) and a minute on (both sides
layered, the copper half on each); the film and the share-out, the two surfaces at one level; the side edge's
conductance k A / dx and the sides' temperatures coming together; a syringe drawing 20 mL through a conduit at a split
beaker's foot from both sides, every invariant on every step; alike sides joined, held ones not, a sealed vessel
never split; L2 fires on a layer on the other side, a side past its share and a side edge within one side.

## 112.3 The lab (`src/lab.cpp`)

- `chains_of` (each side's layers in order) and `layers_of` (all of them): a vessel's whole, fill and contents are both
  sides'. `ItemView::split` and `layers_right`: each side from the film down.
- The walls (Stage 53): each side's layers stacked at its share, its lowest on its share of the floor (a burner heats
  both sides), each ring meeting each side's layers on its arc of the wall (acos(−u)/π), the film at the surface.
- `push_surface` leaves a split vessel's film (what lands is shared out by the step). A drain leaves from one side.
- Save and load (`"side": [share, side, held]` on a layer, `"side": true` on an edge) and the digest, both only when
  present: a lab with none saves and digests as before.
- A bench's vessel `"sides": {share, held, left, right}` (each side's layers from the top down; `contents` the film).
  The bench `data/benches/sides.json` and the experiment `sides`: blue copper sulfate beside water, beside them the
  same layered.

Gates (`native/tests/game/test_sides_lab.cpp`): the bench read as two columns, the blue under the water on both sides
five seconds on (the right holds half the copper); saved and loaded, the same digest after; a burner warms both sides'
floors.

## 112.4 The drawing (`src/optics_scene.cpp`, `shader/optics_pixel.glsl`, `src/optics_reference.cpp`)

The left's bands are the body's own table; the right's a table in a set of their own, its index in the last place of
the own table, the partition's offset in the last place of its. `side_rows` picks the side from the place turned back
to the vessel upright (`band_rows`, `liquid_at` and `heat_of` take the place, x and y); the truth calls the same
`liquid_at` with its crossing. Each side's levels hold its layers at its share; the right's temperatures by height are a
contents' table in its set. The right's table and every band's rows are in the body's signature. O1 holds the right's
table and its offset to their ranges.

Gate (`native/tests/game/test_sides_optics.cpp`): set out, the left L* 41 b* −62 (blue), the right L* 88 (clear); five
seconds on, the right blue low and clear high; the pass's own colour the truth's on each side (O2).

## 112.6 A porous divider (the user's request after the gates)

The user, 2026-11-29: "I don't have an experiment where there's a horizontal gradient, so I don't really know what it
would look like then, with both vertical and horizontal gradients at the same time." Chosen: a divider that holds the
sides apart, lifted in its experiment; its slowing from a measured source.

- **The core**: `CellMeta::Divider` (thickness, formation factor, conductivity) on every layer of a split vessel
  (`World::set_divider`, `Simulation::set_divider`: held while it stands, held no more once lifted; L2 every layer's its
  column's). While it stands no lock exchange and no stirring across; what is dissolved crosses at a path dx + L F
  (its slab at D / F in series with the liquid), heat through dx / k + L / k_bed. The two surfaces still level: a
  3 mm frit of 40 % porosity passes a millilitre a second under 2 mm of head (Darcy).
- **The data** (`data/walls.json`'s `divider`; `docs/DATA_SOURCES.md`): formation factor 3.4 ± 0.2 and porosity 0.40,
  Bolève et al. 2007's glass-bead packs as Thanh et al. 2019 give them (medium: a secondary source, a loose pack for a
  sintered frit); its conductivity Zehner and Schlünder's bed of glass spheres in water; 3 mm thick, design.
- **The lab**: `divider {vessel, on}` (on a mixed vessel it splits it in halves; off lifts it), the selected vessel's
  button ("divider" / "lift divider", `divider:<id>`), a bench's `"sides": {..., "divider": true}`, the condition
  `divided`; saved, loaded and digested with it.
- **The experiment** `divider` (`data/benches/divider.json`, `data/tutorials/divider.json`): green nickel sulfate over
  blue copper sulfate on the left, water on the right; the clock at 600x blurs the green into the blue beside the clear
  water; at 1x, lifted, the blue runs under the water.

Gates: `measured: a porous divider holds two solutions side by side...` (ten seconds behind it 0.0008 % of the copper
across; the first step's crossing against next to no divider 1.394 times, the closed form's (dx + L F) / dx 1.394;
lifted, the blue runs under the water); the series conductance and L2 on a layer's divider (`test_sides.cpp`); the bench
behind it, lifted, set down a mixed beaker, saved and loaded (`test_sides_lab.cpp`); its picture, green over blue beside
clear water, pass and truth alike (`test_sides_optics.cpp`); the experiment strict, as a person and free
(`test_experiments.cpp`).

## 112.7 The exchange by height (the user's test)

The user, 2026-11-29: "when I remove the divider - the liquids don't settle to a smooth situation, the separation is
still crisp, and the layers on the two sides are at different heights, not reaching a reasonable equilibrium." The
cause: the lock exchange compared the two sides' mean densities and stopped once they were equal, which leaves their
layers at different heights. Chosen with the user: the settling first, then adaptive columns across (the next stage).

- **The exchange by height** replaces the lock exchange: the two sides' pressures by height over 32 slices (cut at
  every interface), the offset that leaves no net flow by bisection, each slice at c √(|Δp| / ρ), c = 0.4746 · 3 / √2
  (two even halves: the flux across their lock Rotunno et al.'s, within 0.02 % at 32 slices). Each layer gives what its
  slices carry; what arrives **lands at its neutral height** (`intrude`): merged into a layer alike it, else a layer of
  its own between the lighter over it and the denser under it (room made there).
- **One again** once alike by height (`alike_sides`): the heights at which the densities differ by more than a
  twentieth of the vessel's range (at least 0.1 kg/m³) under two of the thinnest layers, and the contrast at each
  height over the depth under a steep step's.
- **A stale column** (found on the way): a layer's share changed without the world's topology, so the simulation kept
  its columns with the left at half the cross-section once joined, its top never sized again; the top boiled.
  `World::set_side` now counts a change of share or side as one of topology.

Gates: the current in a step 1.882 mL against the closed form's 1.882; green over blue beside water, lifted: one
column within two seconds, the water over the green over the blue (`test_sides.cpp`); in the lab, the bench `sides`
one layered column within five seconds, the bench `divider` lifted one column of water over green over blue at 20 C
(`test_sides_lab.cpp`).

## 112.8 The gradient across as a profile (the user's proposal)

After the settling, the user chose adaptive columns across (columns split where neighbours differ steeply, as layers
do; at most 16, none under 1.5 mm). Built (branch `stage-112-columns-wip`): a split vessel's K columns, splitting and
merging between neighbours, the exchange by height between each two; it ran at some 12 ms a step on one beaker (an
explicit step across narrow columns is bound by what a column holds, and every boundary's difference was read twice a
step) and was not yet passing. The user then asked (2026-11-29): "Can we just directly represent each cell and the
gradient step between them in a way which would be closely equivalent to actual multiple cells, but without
simulating the actual separate cells? ... making the two liquids two sides situation a simple four cell simulation."
Chosen: the profile across in this stage (the adaptive columns set aside), the vertical layers' gradient a later stage;
the profile alone everywhere (a reaction or an instability within a gradient not resolved: §20).

- **The core**: `Edge::age` on a side edge (`World::set_age`), a step older each step its two layers face each other
  with liquid, none once they do not. `diffusion_moves` across an age: each species as at its own path, the closed form
  of two uniform media meeting over the step, dt √(π D) / (√(age + dt) − √age), no longer than the two sides'
  middles' distance; a divider's slab in series. Saved, loaded and digested with the age (where it is not nought).
- **The lab and the drawing**: the view's `across_mm` (2 √(D age), D what is dissolved's by its moles, the age the
  side edges' mean) and `across_left`, `across_right` (each side's share of the difference: half each, or less by a
  divider's slab); the right's table's set holds them; the pass and the truth mix the two sides' bands by the
  error-function profile (`liquid_at`, `across_cm`, `erfc_of`); O1 holds them to their ranges.

Gates: `measured: what is dissolved crosses between two liquids side by side as the closed form of two uniform media
meeting...` (ammonia water beside water behind a divider of next to no thickness: 5.21e-4 mol across in two minutes
against the closed form's 5.32e-4; two cells' law alone 8.9e-6); the divider's slab against an old gradient (1.394
against 1.394) (`test_sides.cpp`); the divider bench ten minutes on, the water by the divider b* -3.9 against -0.7 a
little further, the pass's own the truth's (`test_sides_optics.cpp`).

### What a cell holds, and what is drawn (the user's question)

The user asked whether the cells only appear diffused or really exchange matter, and whether the reactions are right.
They do exchange it: every step what crosses moves as real quanta between the two cells, at the closed form's rate,
held to every invariant. Each cell holds its own matter and what has crossed into it, and reacts on that as one
uniform liquid, as every cell does; the drawing alone shows where in it the crossed matter lies (the profile), exact
for plain diffusion as an absorbance is linear in what absorbs. A reaction whose rate or threshold depends on the
local concentration within the gradient (a precipitate or a complex where two solutions overlap) runs at the cell's
mean instead, its product throughout the cell, and is drawn so (§20). Considered and dropped: a zone cell between
each two (the user: it is one more cell, the same averaging a level finer); closed-form reaction fronts; real cells
where a boundary reacts (for an experiment that needs one; none across a vessel in the curriculum yet). The user's
choice: the cells react on their contents, the rendering shows the gradient.

### Seen in the game (the user's test)

The user saw no gradient in any layered or split vessel. Rendered directly with the truth, states set out without
simulating them (the user's direction: simulate less time): ten layers graded as an error function show green to blue
in bands; the divider bench and the sides bench with their gradients across two hours old show a soft edge a few
millimetres wide, the water by the divider faintly tinted. The drawing is right; a liquid's diffusion is slow (about a
millimetre in ten minutes, a centimetre in fourteen hours) against a beaker 90 pixels across (0.8 mm a pixel), and
the lab's cost keeps its clock from 600x, so a session sees lab minutes; without a divider the sides layer within a
second. The user agreed.

## 112.5 The gates

`make gates` (through the gate queue): every gate passed (last at 75aefda and its docs: the profile across); the
sessions' goldens unchanged (a vessel not split is as it was, to the bit). The step's cost on the demo: 1,438,417
instructions a step, +2.0 % against main's at 94b4bb4. The demo has no split vessel: the cost is the lab's, `layers_of` building each vessel's chains as a list of
lists and the walls' two maps a vessel (a cache of a vessel's chains by the topology's version would take it back).

## Open

- The partition is no surface, and a divider is not drawn (a frit seen edge-on is a white line: scattering in a body is
  its solids' or bubbles' rows, the body's own; a divider's strip in both tracers is a renderer change of its own); a side is picked by the vessel's half-width at a share other than a half (exact for
  halves, the one used).
- A bench set out already diffused (its layers graded, its gradients across of an age), to show what lab hours make.
- The vertical layers' gradients as profiles too, drawn smoothly rather than in bands (the user's proposal; a later stage: Stage 47's thin layers and every
  golden). Within a profile a reaction where two reagents meet, or a zone turning unstable, is not resolved (the
  user's choice).
- A tipped split vessel's sides at an upright one's levels; a pour's jet into a split vessel; a drain from both sides
  by share.
- Main's closure (Stage 89's open ends), not this stage's: a solution drawn through a conduit at an open vessel's foot
  draws nothing unsplit and lets the entropy fall (T2) split; pure water is drawn cleanly. Gone on chem-game-v2-8d's
  Stage 94 (an open vessel's port by its column's heights, run by its heads; their stage-95 test draws copper sulfate at
  its own strength). Rebased on it, the split case is run again with the solution: a T2 then is in this stage's order
  across the sides.
- Stage 110: the electrodes split their beaker and hold it; currents through each side by the ions' transport numbers.
