# TDD 753: a gas's layer, one cell with a profile by height (Stage 753; plumes P3, T-SEP-14)

GAME_SPEC §6 (Gas layers), §4 (a vessel's mouth). The plumes track's third stage, on Stage 721 (P2) and 706 (P1).

The user, 2026-12-21: "Gasses don't really plume above open vessels... up if it's ligther then air, down if it's
heavier." T-SEP-14 (`docs/roadmap/SEPARATION.md`): the headspace's gas layers, taken by the plumes track (the inbox,
2026-12-22).

The inbox's question 286, on the user's behalf (2026-12-22): "A: one gas cell with a profile by height, the user's own
rule for gradients. Let whatever sits at a height read the profile there: the mouth, the plume, the tint, and later a
candle at the bottom. That gives B's benefit without a second cell." (The user's rule of 2026-12-19: a gradient is one
cell with a profile, or two cells with a gradient between, never many cells.) Next: the candle put out by poured carbon
dioxide; then T-SMELL-6.

## 1. Phases

| Phase | What | Where |
|---|---|---|
| 1 | A gas cell's layer: its gases, its height, its mouth's, its mixing (rates); what lies as it, its age (state) | `chem::CellMeta`, `World::set_gas_layer`, `gas_at`, `settle_layer` |
| 2 | The exchange reads a layered cell's gas at its mouth's height | sim.cpp `exchange_gases` |
| 3 | Each vessel's layer set: its own gases beyond the room's air, its gas's height and its lip's (tipped), its mixing | lab_vessels.cpp `set_exchanges`, `gas_density_at_mouth` |
| 4 | A vessel tipped over another opens into it: what it pours lands in the other's gas | lab_vessels.cpp `gas_around` |
| 5 | Saved and digested (a save with none as before): what lies as it, and the gases, heights and mixing the lab set last | state_tables.cpp `gas_layer`, `gas_layer_at`; lab_save.cpp `build_cells`, `World::Builder::set_gas_layer` |
| 6 | Records, ASan, the ask | — |

## 2. The law

**What lies as the layer.** A vessel's own gases beyond the room's air (more than twice the room's share of them, as
Stage 721 names them; its liquids' vapours not), but a vapour of any liquid (steam off a hydrate heated in a dish leaves
warm and mixed: the first records found it moving hydrate's, quota's, titration's), are its layer's gases. Of them, what came since the last step (a pour
landing in it, a gas made in its liquid, which rises out of it at its surface) lies as the layer, young; what went took
the layer's share of those gases at its mouth with it. The layer mixes into the rest at its rate and its edge widens by
diffusion.

**Its profile.** The cell's gas is its layer (its own gases, as their mix in the cell) and the rest (its other gases, and
its own gases beyond the layer, mixed). The layer lies at the end its weight takes it to: a heavier mix than the rest's
on the floor (its liquid's surface, or its bottom), a lighter one under its top, as deep as its moles' share of the
cell's gas takes of the gas's height. Between, an error function's edge of width sqrt(pi D t), D its first gas's in air,
t its age (at least a tenth of the gas's height: the plume it came by mixed that much). At height z the share of the
layer is `s(z) = erfc((z - h) / w) / 2` (heavy; from the top, light), and the gas there `s y + (1 - s) m`. Its mean over
the height is the cell's (the test: within 3 %).

**Read at the mouth.** A layered cell's exchange (diffusion and buoyancy, sim.cpp) reads its gas at its mouth's height:
what of a heavy gas lies low is not at the mouth, what of a light one lies high is. Its buoyant drive (lab_vessels.cpp)
is its gas's density there.

**Its heights.** Upright: its gas's height from its liquid's surface (or its bottom) to its rim, the mouth at the rim.
Tipped by theta: the gas reaches `H cos theta + 2 r sin theta` over the lowest point of its floor, the lip `H cos theta`;
upside down, the mouth at its floor (a light gas held under the bottom turned up).

**Its mixing.** A vessel warmer than the room's air convects: a fifth of `sqrt(g dT/T H)` over `H` (design); a stirrer
mixes it at once (1/s). At rest at the room's temperature it lies.

**Poured into another.** A vessel tipped over another, its layer's gases heavier than the room's air, opens its mouth
into the other's gas (a light gas rises past it; copper_cycle's beaker poured its hydrogen into the funnel before):
what it pours lands there (Stage 721 drew it falling; it now arrives) and lies as the other's layer.

## 3. Tests

| Test | What |
|---|---|
| exchange: a gas's layer lies at the end its weight takes it to... (Stage 753) | the floor's share over 0.9, the mouth's under 0.05, the mean by height the cell's within 3 %; e^-1 left after a second at 1/s; a layered flask's carbon dioxide out by diffusion under a fifth of the mixed one's; bad settings refused |
| a gas's layer: carbon dioxide poured from a jar lands in the beaker under it... (Stage 753) | over half poured in 10 s; over 0.8 of it in the beaker; over 0.8 of that kept 30 s after |
| a gas's layer: a heavy gas in a beaker leaves its mouth slower than mixed, a light one faster (Stage 753) | carbon dioxide's kept, hydrogen's gone |

## 4. Findings

- The profile first read its edge as one at its end: half the pure gas there however little the layer held. A trace of
  hydrogen made at the top of a fizzing beaker (copper_cycle's magnesium) left as half of what crossed, and the steps
  the guide (Stage 117) took to follow it were a twentieth as long: 7.4 times the work. The edge is scaled to hold the
  layer's depth (its integral over the height, deep's at most): a hundredth's top reads 0.16, not 0.53.

- The layer's state first touched its cell each step (its age moves each step), and a touch is the cell's solve made
  again: alum's work 2 to 55 times its record's. Nothing kept of a cell's matter reads its layer: no touch.

- A lab loaded from a save drifted from the one saved (test_copy, test_lab's windows, a save loaded and saved again
  not the same text): the save read `gas_layer` into the cell, but `build_cells` built the world without it (a
  layer's state lost on every load); and the layer's gases, heights and mixing were declared derived, made again
  before each step, while the lab sets them only where they move past a tolerance (and not at all for a vessel
  stoppered or tipped into another), so what a step read of them was what was set last, a history no load had. Both
  saved now (`gas_layer_at`, written while a layer's gases are named: none, nothing reads the rest), and restored by
  `World::Builder::set_gas_layer`; the digests of the records with a layer move with that field, no reading.

- A poured gas went to the room's air before this stage: Stage 721 drew it falling into the vessel under the lip, the
  kernel sent it to the room (`connect_drain` carries liquids alone; a mouth opened to the room's one air cell).

## 5. Given up, or left

- A bulk outflow (a gas pushed out by what is made under it, Settle) takes the cell's mean, not its mouth's.
- A hand carrying a vessel, and its tipping, do not mix its layer.
- The picture's tint does not yet draw the layer inside the glass (the plume reads the mouth's mean).

## 6. Records

Made again on the Mac (`make sessions`, `make records`), against Stage 721's (this branch's base):

- The sessions: every reading within its instrument's resolution (946 moved, the most by 0.207 of one).
- One verify record beyond: **ammine** (5357 readings moved, the most by 2.8 of its resolution): the ice bath's water,
  160.394 g recorded, 160.422 g now (0.028 g, its resolution 0.01 g), from step 23 on. Traced: the beaker's ammonia,
  beyond the room's air where its solution holds no free ammonia of its own (its copper holds it; Stage 721 counts it
  the solution's vapour only where its dissolved form is there), and the crucible's as the salt is heated, lie as light
  layers under their tops and leave at their mouths' share. Listed for the user (`make approvals`).
- Every other record within its resolution; the pace held (alum's, copper_cycle's: see §4).
