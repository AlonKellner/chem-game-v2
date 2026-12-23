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
warm and mixed: the first records found it moving hydrate's, quota's, titration's), are its layer's gases. Of them, what came over a step (a pour
landing in it, a gas made in its liquid, which rises out of it at its surface) lies as the layer, young; what went took
the layer's share of those gases at its mouth with it. The layer mixes into the rest at its rate and its edge widens by
diffusion. It is settled as each step ends, solved exactly at the step's rates: `L' = L e^(-k dt) + dN (1 - e^(-k dt)) /
(k dt)` (what came, come evenly, less what mixed since; what went, at the layer's share at the mouth, likewise), what
came half the step old. Its mouth reads the layer's mean over the step it drives, solved at the same rates
(`World::gas_at_over`: what lay, `(1 - e^-kt)/kt` of it; what of its gases came since the last step ended, the step's
reactions before its exchange, as come evenly over it), and so does the lab's buoyant drive. Gases named anew are mixed as the cell holds them (`World::set_gas_layer`; a bench as set out,
before its first step, `laid`: its gases lie), and a vessel pouring its gas into another names its layer's gases there
before any of it lands.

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

- The layer's law hung on the step's length (test_step_rates, Stage 260: the demo's cooling flask exchanged +0.0022 g/s,
  its air in, where its carbon dioxide should go out). Measured, the demo from its burner turned off, one 1 s step
  against sixty of 1/60 s: the flask's layer was 0.00476 mol after the second's step (all its carbon dioxide, age 0) and
  0.00070 mol after the sixty (age 0.98 s). Its cause: the lab names a vessel's layer's gases only while its mouth is
  open, so the flask's, made under its balloon while its burner convected it (k = 1.93/s), were named as the balloon
  came off with `layer_seen` nought: its whole history read as come in one step, laid at once, then mixed at its rate,
  read stale by a second's step for the whole second (its mouth read steam, lighter than the air: the air came in).
  Settled at each step's end instead (the lab's read no longer a step late), the history was still smeared over the
  step it was named in: 0.44 of it left by a second's step, 0.145 by sixty, the exchange's jump 1.8 %. Now: (1) gases
  named anew, or a layer begun again, are mixed as the cell holds them (`layer_seen` the cell's own; a bench as set out,
  before its first step, `laid`: its gases lie, as the stage's tests mean); (2) the layer settled as each step ends,
  exactly at that step's rates (`e^-kt` of it kept, `(1 - e^-kt)/kt` of what came or went over the step, what came half
  the step old); (3) a vessel pouring its gas into another names its layer's gases in the other before any lands (named
  once it was the other's own, a second's step's first second of a pour, 2.6 of its 3.9 mmol, was mixed: the beaker's
  layer 1.28 mmol, against 3.84 by 1/60 s steps). Measured after: the flask's layer nought at either length, its
  exchange -0.005358 g/s after the second's step, -0.005349 after a sixtieth's (0.15 %); the pour into the beaker, ten
  1 s steps against 600 of 1/60 s, the beaker's carbon dioxide 3.950893 and 3.950892 mmol, its layer 3.9309 at both,
  and 30 s on 3.950854 and 3.950820. The flask's gas after the second's step still differs from the sixty's (its
  carbon dioxide by 0.4 %, its nitrogen by 2.3 %) with no layer at either: none of the layer's law (it reads nothing
  where none lies, bit for bit as before it). (4) The mouth reads the layer's mean over the step it drives
  (`World::gas_at_over`), what came of its gases since the last step (its reactions before the exchange) as coming
  evenly over it: settled only at the step's end, the exchange read a step's gas made as fast as it leaves as mixed
  (copper_cycle's magnesium's hydrogen: 1.72 of a resolution off its record), read laid at once a second's step read
  all of a second's gas at its mouth. The convergence survey (`tools/converge_survey.py`, scale 1, Linux), this
  branch before the fix against after: alum's worst reading beyond its spread 3.05 and 3.05 resolutions, ammine's 1.82
  and 1.82, demo's 1.16 and 1.18, copper_cycle's 4.31 and 3.17 (its mean 0.975 and 0.960).
  Records against this stage's: demo, carbonate, activity_series, copper_cycle (0.797 of a resolution) and
  iodide_electrolysis within their resolutions; **alum** beyond (the beaker out of its ice bath, 8.91 C recorded,
  8.14 C now at step 18, 7.7 resolutions) and **ammine** beyond (the ice bath's water at step 22, 139.17 g recorded,
  138.62 g now, 55 resolutions), each the same at every way the mouth was read (laid, mixed, the step's mean): from
  what (1) to (3) changed, which of them not traced, and none of the step's length (their survey unmoved); not made
  again.

- Its cost (Torch, 2026-12-23): alum's work 1.093 of its pace record at the 10x step and 1.122 at the 100x, against
  Stage 721's 1.043 and 1.048, its steps alike (19883 and 19887; 4486 and 4453). Sampled, the lab's passes had grown a
  fifth, and of them the liquid's level (`glass::Vessel::level`, solved from the glass's shape) that each vessel's gas
  height read every step: 3 % of the whole run. The heights are read now only while a vessel has a layer's gases or
  is to lose them (with none nothing reads them: they are saved only while it has, and a gas named anew is anew
  whatever they were); the layer's read over a step no longer copies its cell's meta. Alum after: 1.046 and 1.056,
  the same steps; alum, ammine and demo's records byte for byte. What is left at the 100x step is its 33 more steps.

- Stage 548's speck test (inbox q586, answered A): under layers a dry flask's hydrogen lay at its top and left in
  its first seconds (0.00032 g of 0.015 after 10 s, against 0.0060 mixed), a speck of liquid moved it 7 % (a wet
  vessel's own gases were driven by its cell's mean, not its mouth's: fixed), and a wet flask's (0.00040 g) was mixed
  by a warmth of 0.02 K. The test holds the wet rule under its own assumption, its gas mixed (each flask set out
  stoppered, its stopper off after its first step: a layer's gases named in a cell that holds them are mixed), 721's
  prediction and its 3 % unchanged; and a new check, a dry flask laid loses its hydrogen faster than mixed. The
  mixing's flaw is on the known-wrong list, `layer_mixing_ignores_stability` (GAME_SPEC §20): a layer mixes at a warm
  vessel's convective rate whatever its own density contrast. Its stability stage is Torch's next after 753 lands.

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

**Made again on main's records (2026-12-23, today's main merged).** demo, copper_cycle and the demo session taken from
main's and made again once; what moved is 721's and 753's together (753 carries 721, not yet on main). Told apart by a
build with the layers off (it gives 721's own copper_cycle to three decimals):
- copper_cycle: the beaker 66.33 °C at steps 12 to 14 where main reads 75.76 (94 resolutions), 42.26 against 44.38 at
  15 and 16: 721's (its own record reads 66.288 and 42.287): its drained beaker is dry by 247 s, so its steamy gas swaps
  with the room's air by buoyancy where main's trace of water held it to diffusion. 753's own: the beaker's hydrogen
  from the magnesium is read laid at its mouth in its first seconds and leaves sooner (its share at the mouth 0.32
  against a mean of 0.03 at 70 s); the beaker keeps 0.07 °C and 0.009 g more, every reading within its resolution of
  721's, and the funnel's strain stays under the 50 % warning 721 gives at 253.5 s.
- the demo session: the flask's glass strained to 51 % at 1793.6 s, a warning main's run stays under: 721's (the layers
  off give it too). 753's own: the flask's carbon dioxide from the malachite laid from 48 s to 114 s, every reading within
  0.17 of its resolution, one wait ending 4 s later (7180 steps against 7182).
Listed for the user (make approvals).
