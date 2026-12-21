# TDD 591: a vessel's wall as two cells with a profile (Stage 591)

The user, 2026-12-19, on the cold finger's rings (Stage 584's look): "Why are there so many rings? Could we represent it
as a single ring with a profile or two rings with a gradient between them? In general, we should prefer single ring
profiles or dual ring gradient", then: "it should be true for all layered cells and rings, not just rings". This stage
applies the rule to a vessel's wall, Stage 53's rings (GAME_SPEC §6 "The wall in rings"; `lab/walls.hpp`,
`docs/TDD_53_WALLS.md`), and names the other layered sets it leaves for stages of their own (§7).

**Status: built** (the user's choices, §8; what was built and what it found, §10).

| Phase | What | Status |
|---|---|---|
| 591.1 | The design: the wall's cells, its profile, what reads it (this document) | The user's choices, 2026-12-20 (§8) |
| 591.2 | The profile: the fin equation by segments, the cells' means held (lab, `wall_profile.hpp`) | Done (§10.1) |
| 591.3 | The wall's cells: a floor, a wet wall and a dry wall, glass moved at the level (lab, kernel's `Edge::glass`) | Done (§10.2) |
| 591.4 | Deposits, dew, frost and soot by the profile: where each lies, at the temperature where it lies (kernel, lab) | Done (§10.3) |
| 591.5 | Drawn and read: the temperature row, the coats, the prints, the thermal camera (lab, the pass) | Done (§10.4) |
| 591.6 | Tests: the profile against the fin's closed form; the invariants and their self-tests; SM1's rows | Done (§10.5) |
| 591.7 | Records, cost, the user's look | — |

## 1. What there is now

A glassware vessel's glass is its floor and rings of about 1 cm up to its brim, 4 to 24 of them (`walls::rings_of`,
`data/walls.json`: 10 mm, 4, 24), each a cell of its own (lab.cpp:665-702). Each ring has an edge to the room, one to
the ring over it (`k A / dz`), one to every cell of its column (`Item::contacts`, ring × layer) and one to every cell of
a vessel it stands in (`Item::facing`); the floor takes the burner. A ring holds its glass, its temperature and what
lies on it: a deposit (Stage 425), dew and frost (Stage 441), soot (Stage 538). The drawing reads the rings as a profile
already: their middles and temperatures in the set's TEMPS_ROW (`MAX_RINGS = 24`), linear between them (`heat_of`).

What it costs: a 250 mL beaker is 10 cells, a test tube 16, a measuring cylinder or a burette 25; the cold finger's
two vessels are 26 wall cells and some 118 wall edges, growing by a ring's count for each layer a column grows. The
rings were 5 mm in the plan and became 1 cm for the frame's cost alone (TDD_53 §53.3: the free lab 31 µs a step
against 6.5).

**Stage 53's reasons, and why they no longer hold.** Its plan weighed "an analytic wall, a fin equation solved each
step" and rejected it: "the wall's heat would be held outside the cells" (`docs/EXPERIMENTS_ROADMAP.md`, option C).
Here the heat stays in cells: each cell's energy is its state, as now; the profile is only the shape its mean takes
along the height, found from the cells and what they touch. The user's wish then (2026-11-25), "rings ... have
gradients they share, temperature for example", is what the profile gives, with two cells instead of twenty.

## 2. The wall's cells

A glassware vessel's glass becomes **three cells**:

- **The floor**, as now (a disc: the burner's, its boiling, its bed of powder, its base to the free air).
- **The wet wall**: the wall from the floor up to the level of the liquid inside.
- **The dry wall**: the wall from that level up to the brim.

Why two wall cells and not one: the wall's two parts answer on time scales two orders apart. Where it touches liquid
it follows the liquid in seconds (Stage 53's contact, about 8 s); over it, the glass follows the gas and the room in
minutes (a 1.5 mm glass with some 10 W/(m² K) on both faces: `ρ c t / (h_i + h_o)`, about 130 s). One cell has one
mean, so one way to be off the steady shape: hot water poured into a cold flask would warm its dry wall as fast as its
wet one. Two cells split where the physics changes, the contact line, which is where a profile has its kink.

**The split moves with the level.** The wall's cells meet at the liquid's level against the wall (Stage 53's level
table, the wet span's middle when a turned vessel's level is not level along it). As the level rises, the wet wall
takes the strip the liquid has risen over: its glass moves from the dry cell to the wet one by `transfer` along the
edge between them, carrying its enthalpy at the strip's own temperature (the profile's mean over the strip, §3), and
what lies on the strip with it (§4). A dry vessel's wet wall keeps the lowest millimetre (design), so neither cell is
ever empty of glass. A vessel that is not glassware (the foam cup) keeps its one cell and its bench's `loss`.

## 3. The profile

**The steady shape is the fin equation.** Along the wall's height `s` (its length along a sloping side), glass of
thickness `t`, conductivity `k` (borosilicate 1.2 W/(m K), as now), with heat to the inside `h_i` toward `T_i` and to
the outside `h_o` toward `T_o` (the same correlations Stage 53 sets each step: Churchill and Chu into the liquid or the
gas, the room's air and radiation linearised at the wall's temperature, a bath, an outer vessel's liquid):

    d/ds (k t dT/ds) = h_i (T − T_i) + h_o (T − T_o)

On a stretch where nothing it touches changes (a segment: one layer inside, one medium outside), its solution is
`T = T_∞ + A e^{m s} + B e^{−m s}`, `m² = (h_i + h_o) / (k t)`, `T_∞ = (h_i T_i + h_o T_o) / (h_i + h_o)`. A wall's
segments end where a layer, the level, a bath's surface or an outer vessel's brim does; at each end, `T` and the heat
along the glass are continuous. With the floor's temperature at its foot and no heat through the brim's edge, that
is two unknowns a segment and a banded solve: some 2 to 40 segments a wall, each step, kept while nothing it reads
changes (as `walls_were` keeps the contacts now). With glass of 1.5 mm and 10 W/(m² K) a face, `1/m` is about 1 cm:
the profile resolves what the 1 cm rings did, and no less near the contact line, where it is exact.

**The cells' means hold it to their heat.** (As designed; built otherwise, §10.1: each cell's offset is a uniform
source in the fin equation, not a mode added to its steady shape.) The steady shape is what the wall would come to; the cells' energies say
where it is now. Each cell's profile is the steady shape plus its own offset in the shape of the cell's slowest mode:

    T(s) = T_ss(s) + Δ_c w_c(s)

`w_c` is nought where the cell meets another (the floor and the dry wall for the wet one, the wet one for the dry),
its mean over the cell's glass one (the wet wall's half sine between its ends, the dry wall's quarter sine up to its
free brim), and `Δ_c` is what makes the profile's mean, weighted by the glass's heat capacity, the cell's own
temperature. So the profile is continuous through the junctions (the floor, the contact line), holds each cell's
energy exactly, and settles to the fin's closed form as the cells do. The quasi-steady shape is the simplification
(§20): a wall far from steady (a flask just poured into) has the right mean in each cell and the steady shape's
gradients, not the transient's own.

**Heat crosses between the cells' means.** The kernel's `conduct` stays as it is, and with it T2 (the world's entropy,
read from each cell's mean). What the profile changes is each edge's conductance, set each step by the lab as now:

- **the junctions** (floor and wet wall, wet and dry wall): the heat the profile carries through the junction over the
  two cells' means: `G = q / (T̄_a − T̄_b)`;
- **a contact** (a wall cell and a layer of its column, a medium outside it): the profile's own heat over the overlap,
  `∫ h (T(s) − T_layer) dA`, over `T̄_c − T_layer`;
- either one nought where the profile's heat and the means' difference disagree in sign (a profile that crosses a
  layer's temperature within the overlap): heat never runs up between two means. The profile's own share of such a
  contact is lost to its exchange; the means stay exact.

## 4. What lies on the wall, and where

A deposit, dew, frost and soot lie on a wall cell as now: amounts in the cell, given and taken along its faces by
`deposit_on_walls` (Stages 425, 441) and `burn_soot` (Stage 538), on one side of its glass (`dew_inside`). Two things
change.

**Where a face takes and gives is read from the profile.** A face of the dry wall spans, say, 10 cm of a cold finger
from near 0 °C at the contact line to the room's temperature at the top; one temperature for it is the error the rings
had in 1 cm steps. The face's exchange is summed over the profile at the wall's knots (below): its gas's fraction
against its saturation at each knot's temperature, taking where the gas is over it, giving back where it is under it
and something lies there. A face may take on its cold part and give back on its warm part in one step: two rows of
its trace, one each way (WD1, as Stage 584 left it, sums a face's rows of one gas a way against its ledger).

**Where it lies is kept.** A deposit grows where the wall was cold when it came; the wall's profile now says nothing
about where it lay an hour ago. Each wall keeps, for each species lying on it, its amount at **fixed heights along the
whole wall, the knots**: 32 from foot to brim (design), each cell owning those in its span (the one the contact line
crosses shared by its share). A knot holds no temperature of its own, no edge and no equilibrium: only how much of
what lies on the cell lies there. Its amounts sum to the cell's (a new invariant, §6); the kernel gives back from a
knot no more than lies at it; a strip the level moves carries its knots' amounts with its glass; dew past its hold
runs down knot by knot to the contact line and into the liquid (Stage 441's `run_off`, along the knots).

An alternative is three numbers a species (its amount, mean height and spread) in place of 32 knots: lighter, but a
deposit's sharp edge (iodine where the finger dips under the beaker's brim, test_cold_deposits_lab) comes out a soft
blob. The knots are recommended; the user's choice (§8).

## 5. What reads the wall

- **The drawing**: TEMPS_ROW takes the profile at up to 24 heights in place of the ring middles, in the same format,
  so `heat_of` and the thermal camera read as now, a smoother curve. Coats (`coat::of`) and prints (`print::deposit`,
  needles by site) read the knots in place of the rings: what lies at each height, drawn there. A print's sites are
  hashed by knot as by ring now; a needle moves only where its knot's amount does.
- **The lab**: `heated_k` (the floor's, as now), a thermometer's `fit_glass`, the shimmer's outside air (the profile's
  loss), knob H2 (massless walls: the cells' heat capacities, as now), H3 (a wall's conduction off: one temperature a
  cell, its profile flat), the view's `wall_c` (by knot height, for the panels and the tests), `deposits` and
  `soot_mg` (by knot), the `walls` condition.
- **Saves**: the cells' ids (`Item::rings` becomes the three), the knots' amounts. A save from before this stage loads
  by folding its rings: each ring's glass and energy into the cell its middle lies in, what lay on it into the knots
  its height spans.

## 6. Invariants

- **WP1, a wall's profile holds its cells** (new): each wall cell's profile, weighted by its glass's heat capacity,
  has its cell's temperature for its mean (1e-9 K), is continuous at the cell's junctions, and its knots' amounts sum
  to the cell's amount of each species on it, none negative. Its self-test corrupts each.
- **WD1**: a row's wall temperature is its knot's; its saturation read there.
- **T1, T2, C-series**: unchanged; heat and matter still move only along edges between cells.
- **SM1** (nothing on the bench changes at once): rows for the profile swept by a level rising through the wall (the
  split moving), by a bath's level, and for a deposit's knots as a strip moves between cells.

## 7. Beyond the wall

The rule is the user's for every layered set. The others, each its own stage after the user's word on this one:

- **A thermometer's stem**: 16 cells (`STEM_CELLS`), and its bulb's rings: the same wall, the same profile.
- **A glass tube's spans**: 16 cells a tube (`lab_tubing.cpp`). They carry liquid slugs as well as heat: where a span is
  a real step (a slug's end) it stays a cell; the heat along the glass becomes a profile.
- **A column's layers** (up to 32, `MOST_LAYERS`, split at a contrast over `SPLIT_ABOVE`): a layer that is a gradient
  (a warm liquid over a cool one, a solute's diffusion) becomes a profile in one cell or two (Stage 112's closed form
  across already does so sideways; Stage 474's centrifuge in a layer); one that is a real step (two liquids, a
  divider) stays a cell. The largest and the last.
- **Sediment strata** (up to 8) are records of the lab, not cells, each a real step in what settled: as they are.

## 8. The user's choices (2026-12-20)

Asked, the user chose each recommended option: the wall split at the liquid's level, 32 fixed knots, the wall alone.


1. **Two wall cells split at the liquid's level** (recommended), or two of fixed heights (the lower and upper halves:
   simpler, the kink of the contact line inside a cell), or one wall cell with the whole wall's profile (one mean:
   a wet wall as slow as a dry one, §2).
2. **Where a deposit lies: 32 fixed knots a wall** (recommended), or three numbers a species (its amount, mean height
   and spread: lighter, softer edges), §4.
3. **This stage the wall alone** (recommended; §7's sets each a stage after), or the thermometer's stem and bulb with it.

## 9. What it moves, and what it costs

- **Every digest** (a bench's cells change). Readings: every wall temperature, the deposits and dew of `cold_finger`,
  `cold_flask`, `dew` and `iodine` (no verify records of their own), and those TDDs 53 and 441 named as moved by the
  rings: the demo and pressure sessions, charles, freezing_point, heating_curve, thermometer, mixtures,
  freezing_ideal, magnesium_oxide, gravimetric, sulfate, copper_cycle, vacuum's pace; bench/o4's infrared shots.
  Under Stage 597 the records land first and are listed for the user's review (`make approvals`), the evidence in
  this document.
- **Tests that read rings by index** are rewritten to read the profile, each listed here for the user before it changes
  (no limit loosened without the user's word): test_walls.cpp (1 cm rings, the flame's rings, the poured flask's
  cooling ring by ring, a tube in ice water, `rings_kept`), test_bath.cpp's floor and top, test_knobs_heat.cpp's
  spread, test_lwir.cpp's camera, test_cold_deposits_lab.cpp's "only on rings below the brim", test_condensation_lab's
  upper rings, test_resting_lab, test_soot ("most on the base, fading up"), test_trash, test_supplies.
- **New tests**: a wall at steady state against the fin's closed form (one segment; a wall half in liquid; a tube in a
  bath to half its height), to 1e-6 of the span; a poured flask's wet wall following its liquid while its dry wall
  lags (the two time scales); the cold finger's iodine only where its wall is colder than the vapour's saturation,
  its edge at the knot the profile crosses it.
- **Cost**: the cold finger's 26 wall cells and some 118 edges become 6 cells and some 20 edges; a bench's heat network
  is smaller (the direct solve's 64 nodes further off). Added: a banded solve and 32 exponentials a wall a step, kept
  while nothing changes. Measured on the free lab, the demo and the cold finger (`make demo-bench`, the step's µs)
  before the records.

## 10. What was built, and what it found

### 10.1 The profile (`lab/wall_profile.hpp`)

The design's offsets (§3: the steady shape plus a mode a cell, nought at its junctions) pinned the contact line to the
steady temperature: a flask's wall just filled with water at 90 °C read 70 °C at its level while both cells were at 90.
Built instead: each cell's offset is **a uniform source** `q` (W/m) in the fin equation over its stretch, its glass
warming or cooling at one rate (the cell's own lumped change), the two found by a 2×2 solve so that each cell's mean,
weighted by its glass's heat capacity, is its temperature. The profile is then one solution of the equation,
continuous in its temperature and in its heat along the glass everywhere, junctions free; it settles to the steady
shape as the sources go to nought (the test "a wall at steady state", to 1e-6 of the span). Three sweeps a profile
(the steady one, a unit source in each cell), each the brim-down pass of the junctions' heat against their temperature
and the foot-up pass; a piece with no exchange (a bare stretch with nothing on either face) takes the source as a
parabola. The conductances between the cells (§3, "heat crosses between the cells' means") read the steady part, so
they do not depend on where the cells' means are.

Against the glass's own transient (test "two cells and their profile through two minutes of a wall cooling, against
the glass in half-millimetre nodes": the fin equation in time, explicit over 0.5 mm nodes, run beside the two cells):
the wet wall's mean within 0.15 K of the nodes', the dry wall's 43.75 °C against 44.14, the profile off any node by at
most 1.84 K (its limit 2 K).

### 10.2 The cells, and the glass moving between them

- **`Edge::glass`** (kernel, `chem/world.hpp`): an edge along one wall's glass, between two cells of it. Wall species
  (glass is one) cross no edge but such an edge (`Refusal::Wall` otherwise), of any phase; a deposit or dew on the
  strip crosses it with the glass. An edge of no phase: nothing else crosses it, and C7 (a transfer's phase against
  its edge's) does not read it. `World::set_glass` is refused on an edge that carries anything else.
- **The split moves between steps, in its own pass** (`move_splits`, after the knobs and before the puddles): a
  transfer between steps opens the world's ledger, and until the step no edge's setting may change (Refusal 10,
  MidStep); moved within the walls' pass, it locked the knobs' masks that followed it. It moves when the level is
  more than `SPLIT_MOVE_CM` off it, never under the massless knob (H2: a split moved there drifted 1.6e-5 K).
- **A contact's overlap** starts from the cell's own bottom: a column's top cell overlapped the wet wall by nothing,
  and the profile spiked at the level.
- **Saves**: the profile reads what is outside the wall from the world's edges, not the lab's lists of them (those
  are rebuilt after a load, after the walls' pass: a save and its load parted at test_bath:164); with no profile (a
  massless or conduction-off wall) the cells' links are set plainly, as before (test_knobs_heat:318).

- **What the gate found** (its commit gate, 99 entries; most of them one cause):
  - *a loaded lab parted from its original* (D2) where a wall's split had moved: the outside of a wall cell (Stage 80's
    `outside_read`) and each contact's (`ContactRead`) were kept by their temperatures alone, and a cell's stretch, which
    moves with the split, is in what they are worked out from: both now keyed by it too;
  - a face read last step and not now kept its knots in the world (a loaded lab has none): cleared;
  - a wall cell holding no liquid kept the hold of what lay on it before, so its next dew ran off in one lab and not in
    the other: no liquid, no hold (`set_holds`), what comes in a step held from the next;
  - *the split moved a wall's dew without what was dissolved in it* (a syringe's wet wall left with an ion and no water:
    X3): what is dissolved goes with its liquid's share;
  - *a wall with no profile made* (its heat capacity or its conduction off: a shadow's ideal lab) read its faces' knots
    at the profile it had before: dew condensed at a cold knot of an old profile on glass now warmer than the gas (T2,
    the world's entropy fell): no profile, no knots, each face read as one at its cell's temperature, as before this
    stage. And what a knot gives back carries its cell's temperature, not the knot's (the cell is of one temperature;
    the knot's only says where).
- **Soot burns knot by knot**: a crucible's soot burnt at its dry wall's mean, which its cool rim pulled down, so its
  hot foot no longer burnt clean (test_soot); each knot now burns at the profile's temperature there, the wall cell's
  share the mean of its knots' by what lies at each, and what burns off comes off the knots by their rates.

### 10.3 What lies on the wall, by knots

32 fixed heights a wall (`walls::KNOTS`, `walls::knot_from`); the kernel's faces carry a share, a temperature and
what lies at each knot (`FaceKnots`), a deposit row a knot; the lab keeps each species' lying per knot
(`Item::lying`, saved: the field `lying`, since 591; a load maps its species). A knot belongs to the cell whose glass
holds it (`wall_split`), so ownership moves with the glass, not with the profile. Each step the lab follows the
kernel's rows and reconciles: a gain lies by the flame's soot weights (`laid_at`) where it has them, else by the knots'
inside area; a loss is taken in proportion. WD1 counts a row's ledger only the row's own way, since one face may take
on its cold knots and give back on its warm ones in a step.

### 10.4 Drawn and read

- `ItemView::wall_profile`: the floor and 23 samples of the profile (°C, by height), read into TEMPS_ROW in place of
  the rings' middles (`optics_scene.cpp`, at most `MAX_RINGS + 1`); `wall_c` is the three cells.
- `ItemView::Deposit::knots` and `soot_knots_mg`: what lies at each knot; the coats and the soot are drawn a coat a
  knot (`ui_compose.cpp`, `coats_of`, `drawn_rings`: the knots' stretches where the view has them, else the rings).

### 10.5 Tests and invariants

- **WP1** (`walls::check_WP1`, GAME_SPEC §18): a wall's profile holds its cells' means (1e-9 K), is one at the split
  in its temperature (1e-6 K) and its heat (1e-6 of it), and passes nothing through the brim (1e-9 W). Run on every
  checked step of the lab (the profile's targets kept beside it); its self-test corrupts each.
- **WP2** (`lab::check_WP2`): a deposit's knots, 32, sum to what lies on its cell (1e-9 of it), none negative, none
  on a knot the other cell owns. Live on the cold finger's tube and beaker; its self-test corrupts each.
- Rewritten from ring indices to the profile and the knots, no limit changed: test_walls (the flame's top, the poured
  flask's wall over its level), test_bath (the tube's top), test_condensation_lab (the hold, by the split),
  test_cold_deposits_lab ("only on rings below the brim": the highest iodine knot under the brim's).

### 10.6 What moved, and why

Against main at the same tests (lab_tests' messages):

| Reading | Main | Stage |
|---|---|---|
| A beaker of water at 90 °C: dew inside its walls in 2 min | 477.9 mg | 460.0 mg |
| The cold finger's tube, 2 min | 29.68 mg | 29.63 mg |
| The cold finger, 90 s on the screen: the tube, the beaker's walls | 58.3, 57.6 mg | 62.5, 71.8 mg |
| Dew outside a cold beaker, 10 min | 81.3 mg | 79.5 mg |
| Frost, 5 min | 1.49 mg | 1.12 mg |
| Ice and salt: the frost's layer | 0.636 mm | 0.631 mm |
| A blue flame's crucible: the rim's soot kept after 10 min | (ring by ring) | 0.084 of 0.128 mg |

**The hot beaker's dew (−4 %).** Probed by height: on the upper wall the two agree (main's rings 78 mm³ a
centimetre, the stage's knots 79). The difference is the centimetre and a half over the level: the dry glass there is
warmed by the wet wall below it, up the glass (82.4 °C at the level falling to 79.2 °C over some 1.5 cm: the fin's
length `1/m`), and its knots take from 35 % to 90 % of the upper wall's dew; main's ring over the level read one
temperature for its centimetre (80.3 °C) and took 97 %. The half-millimetre reference (§10.1's test: the fin equation in
time over 0.5 mm nodes) has the same warm band over its level (54.2 °C at 4.0 cm, 43 °C over 6 cm); in its transient
the profile reads the band up to 1.8 K warmer than the nodes (the uniform source's shape, §20), so the stage's dew there
may be a little low, where the rings' was high.

### 10.7 Three tests the wall moved (the user's, 2026-12-20, by the inbox)

Each pinned by an ablation: main, the stage, and the stage with its profile off (its three cells, each face read at its
cell's temperature; a switch for the probe alone, not kept).

| Test | main | profile off | stage | Now |
| --- | --- | --- | --- | --- |
| The demo's balloon, CO2 (`tutorial`, `demo_record`) | 0.805 g | 0.795 g | 0.776 g | over 0.75 g (was 0.8) |
| A frictionless syringe let go, one 30 s wait (`knobs_w1_s5`) | 99.9806 mL | 99.9794 mL | 99.9784 mL | waited 2 s at a time: within 2e-4 |
| The same, fifteen 2 s waits | 99.9960 mL | 99.9940 mL | 99.9930 mL | |
| Mixtures seen close, pixels read with the lay rule over without (`lay`) | 0.46 | 0.70 | 0.547 | under 0.55 (was 0.5) |

Pinned again after the 589 merge and WP3 (§10.9, §10.10), each with WP3's bound off too (its check off with it):

| Test | main (9b7fe2e30, with 589) | profile off | WP3 off | stage | Now |
| --- | --- | --- | --- | --- | --- |
| The demo's balloon, CO2 | 0.826 g | 0.813 g | 0.7855 g | 0.7855 g (both tests) | over 0.75 g, as taken: WP3 does not move it |
| The syringe, one 30 s wait | 99.9806 mL | 99.9794 mL | | 99.9794 mL | waited 2 s at a time, as taken: not the profile |
| At the sign-off (§10.14) | | | | balloon 0.7857 g; syringe 99.9804 mL; mixtures 0.598 | the balloon over 0.75 g and mixtures under 0.6 kept; the syringe back to one 30 s wait, as on main |
| Mixtures seen close | 0.490 | 0.724 | 0.570 | 0.562 | under 0.6 (the user, 2026-12-20, inbox question 71) |

The balloon's flask broke WP3 without its bound (the tutorial's flask at 291.50 K by its neck, the room at 293.145 K),
but the dew that let lie there is not what moves the balloon: the bound leaves it within 1e-5 g. Merged with 589, main
reads 0.021 g more, the stage 0.009 g more. Mixtures: 589 moved main from 0.46 to 0.49 and the stage from 0.547 to 0.570;
WP3 brings it to 0.562.

- **The balloon.** At its hand-in the flask holds as much gas, as hot, in all three (6.20, 6.14, 6.14 mmol at 416, 423,
  423 °C); what differs is its steam (1.84, 1.54, 1.08 mmol) against the dew on its wall (13.5, 14.5, 16.1 mmol). The
  profile reads the glass by the neck colder than a centimetre's ring's mean, as the half-millimetre reference does
  (§10.6), and more of the malachite's steam lies there: the flask keeps CO2 in its place (0.189, 0.199, 0.218 g; 0.994 g in
  all). The profile is two thirds of the move, three cells for fifteen rings the rest.
- **The syringe.** Its glass is within 0.025 K of the room after 30 s in every model; its gas lags its glass by some
  0.045 K, its own return (τ about 5 s) from the 12 K chill of its let-go. One wait of 30 s steps that return with a lag
  of its own, some 0.015 mL in every model (main passed by 0.0006 mL); waited a few seconds at a time all three pass. The
  profile moves it 0.001 mL. The test waits as a person does (Open: the lag).
- **Mixtures.** Not the profile: its knots. Each of its vessels' dew is drawn knot by knot, and the mist of 1 µm drops on a
  knot in its cold band by the floor (0.26 to 0.55 cm) thickens steadily, told apart (a 200th of its light, coat::HELD_LIGHT)
  every 6 to 10 frames: 20 times in the held stretch where main's ring there was 11. A real change. Releasing a coat's
  knots together when one is told (tried) read more: 0.577, the band each release reaches the whole coat. Why each change
  costs as many reads as it does was first given here as its neighbours re-read whole; at the sign-off that was measured
  and is not so (inbox request 83):
  - 353 of the close-up's 358 coat changes are told by their rows (coat::changed), 5 not;
  - its neighbours' signature of the coats left out (lies 34 and 35): 0.712, more, not fewer;
  - left out of their look (Stage 518): 0.598, as with them.
  A vessel's coat is its own body's content, so what reads more is most likely the vessel's own pixels whose rays cross a
  changed knot's band, and the band is wide seen close: a knot's change reaches its neighbours' middles and two drops'
  radii past them, up to 92 of a 94-pixel coat at 6x. An inference, not measured pixel by pixel. (Open: a census of
  what reads.)

### 10.8 What it costs

`make demo-bench` (the demo's session, 8113 steps, this machine):

| | µs a step | instructions a step |
| --- | --- | --- |
| main (bb8bc1baa) | 352 | 4.80 M |
| the stage as first built | 15 686 | 96.9 M |
| its wall's shape kept | 394 | 5.36 M |
| main with 589 (9b7fe2e30) | 388 | 5.10 M |
| the stage merged with 589 (509c56069) | | 5.52 M |
| with its split at a bed's top and WP3 | | 6.06 M |
| main (f740a9f00) | 392 | 5.37 M |
| the stage merged with it (33eee8296: the bath's heights, the two sides, four parts a decay length) | 463 | 6.79 M |
| the same, eight parts a piece (the flask of §10.12 unbounded) | | 6.36 M |
| the same, two parts a decay length | | 6.55 M |

The stage as first built asked for its wall's stretches as they stand (`rings_now`: the floor's, the wet's, the dry's)
and its knots' insides (`walls::inside_between`) several times a step (its cells, its holds, its knots, its faces), each
of them sixteen of the glass's radii and each radius found along its shape's arcs (`glass::s_at`, sines and cosines):
95 % of a step. Now each is worked out once and kept by thread, by its exact arguments: a stretch's integrals, a shape's
rings, the last few splits' walls (`walls.cpp`). Kept only for a vessel `glass::find` keeps (`glass::kept`: its shape
never changes and its address is never another's), so a vessel made in a test is worked out afresh. The same numbers:
every session's digests, step by step, as before it. What is left over main, 12 %, is the profile's solve and its knots. WP3 adds 0.54 M
instructions a step (19 % over main in all): its 162 reads of each profile built, and where a profile is bounded (the
demo's flask, much of its heating) its means by Simpson's rule, 8 parts a piece (32 cost 0.7 M more, for nothing WP1
or the rim's continuity can tell). §10.12's four parts to a decay length, where a piece is longer than two, cost
0.43 M more (the demo's flask over its burner is bounded much of its heating), 26 % over main in all; two parts a
decay length hold §10.12's flask too and save 0.24 M of it, but were measured after the records were made with four:
kept at four. Times on this machine went from 478 to 574 µs a run apart while others ran: the
instructions are the measure.

### 10.9 Merged with Stage 589 (what lies in a vessel)

Main's Stage 589 landed during this stage: a bed against the wall's side takes its heat as on the floor, and each ring
over a vessel's contents radiates to their top. Its terms are each a stretch's, so they took 591's two wall cells as
they stand. One test parted: aluminium shot in a crucible over a burner (`molten`) stood at 648 °C, short of its 660
(main's 660.4, melted at 500 s by a tenth of a degree). Probed contact by contact: the wall's split stood at the level the
shot's solids alone would fill (0.595 cm) while the bed lies in bulk to 0.867 cm, so 2.7 mm of bed lay against the dry
wall and took its conduction at the dry wall's mean (428 °C) where the glass beside it is near 640 °C. The split is now
at the level of what the vessel holds: a dry bed's bulk top (Stage 589's `top`), its liquid's surface where it has one.
The bed then melts, all of it by 350 s, no solid past 660.5 °C. (A second change was tried and dropped: the wall's
light to the contents' top driven by the profile weighted by each height's view of the top. It moved the bed 2 K, and
the magnesium burnt under a crucible's lid from 9.8 % left (main) to 6.5 %, past its test's 8 %: more than it is
worth in this stage. The even reading over the dry wall stands, as on main.)

### 10.10 WP3: the maximum principle (found after the 589 merge)

The speck test of Stage 548 (a crucible of barium sulfate with a speck of water, 30 s over a burner) parted by 0.19 K
where it was held to 0.1 (main: 2.5e-5 K). Switching off the wall's deposit edge brought both runs to 292.401 °C. The
wall had dew and frost on it, 1.6e-6 mol of water and 1.4e-7 of ice, on a crucible whose dry wall's mean was 79 °C: its
profile, read across its height, went from 447 °C at the foot to −58 °C at the rim, with its gas inside at 270 °C and
the room at 20 °C. One uniform source a cell is the shape of a wall warming evenly. A wall warmed fast from its foot is
far from that: its dry wall's one source, which brings the mean down to 79 °C, takes the rim below anything it touches.

The fix (GAME_SPEC §6 "The wall", §18 WP3), with the inbox's agreement (2026-12-20):

| What | How |
|---|---|
| The bound | the lowest and highest of the foot, the two cells and what each stretch exchanges with inside and out, each widened by 0.005 K (half the 0.01 K grid every temperature the profile is given is read on: two cells read at opposite bounds would otherwise want a step between them) |
| Where it is read | 65 heights over each cell, and each of the 32 knots |
| Within bounds | the cells' own profile, bit for bit (no record moves for a wall that never left them) |
| Out of bounds | the cells' own profile clamped to the bounds, and what the clamp took from each cell's mean given back where there is room: each height drawn toward a bound by a share of its room there (`a` toward the highest, `b` toward the lowest), each in [0, 1] |
| Continuity at the split | the shares pass from the wet cell's to the dry cell's over a smoothstep ramp, flat at the split (the heat along the glass one there, WP1); the ramp the whole of the dry wall, else the widest (by halving) that keeps the shares within [0, 1], else in the wet wall |
| Means | Simpson's rule, 8 parts a piece, the same parts wherever a mean is read, so WP1 holds to 1e-9 K |

Tried first and dropped: a front, past which the glass is held at the bound, its place found by bisection. It met the
dry wall's case, but the wet wall overshot its foot (a 0.12 K bump within 16 µm of it), and a uniform mix of the cells'
profile with a bounded one jumped by 100 K at the rim where the mix went from nought to one for a 0.05 K step of the
dry wall. The clamp's shares grow from nought as the excursion does: a dry wall swept from 560 to 300 K in 0.05 K steps
moves its rim by 0.081 K a step at most (`test_wall_profile.cpp`).

The speck test now parts by 2.5e-5 K, as on main. The crucible's rim stays at 20 °C, and no frost forms on it.

### 10.11 A wall that conducts nothing along it

The records found the specific heat's foam cup (polystyrene foam, its conductivity none: its loss is its own) breaking
WP1: its dry wall's mean 291.89 K, its cell 293.15 K. The fin's solve divided by the glass's conductance along the wall
(1e-300 where it is none), and its dry cell's source came out nought. Now a piece of glass that conducts nothing along
it is each height its own: what it exchanges sets it (its far, the source with it), its heat along nought, the foot's
temperature carried over a stretch that exchanges nothing. Its split joins nothing, and WP1 asks no continuity there
(`Profile::joined`). `test_wall_profile.cpp` holds the cup. The heating curve's cup parted at its split by 5 mK the same
way.


### 10.12 A vessel standing in a bath, a syringe's gas, and a hot flask's quadrature

The records found three more.

- **Charles's syringe in ice water stayed at 1.03 C** (its step asks under 1 C; main's sixteen rings took it to 0.07 C).
  The profile spread every outside edge of a ring over the whole ring: the bath's water, the bath's gas and the room
  over its brim as one uniform outside at their mean. Its barrel came out flat at 1.2 C, warm where the bath is and
  cold where the room is. Now each outside edge lies over its own stretch: a facing over the height of the bath's cell
  it faces, its liquid's stretch and its gas's each with its own conductance where the bath's one cell holds both
  (`Item::facing_pieces`), and the outside to the room over what stands over the bath's brim (`Item::room_span`).
  Each facing and the room's edge then pass what the profile over their stretch passes, as the contacts inside do
  (`face(x, scaled)`; `set_walls` sets them plain first, for the profile to read). A vessel standing alone is as it was.
- **Its air then sat at 7 C.** A syringe holding only gas had its split at its floor (nothing condensed), so its air's
  stretch was the bottom of a dry cell reaching the warm top. With the air near that cell's mean, the scale that sets
  what the air's contact passes (the profile's over the mean's) was clamped at ten. Now a syringe that holds nothing
  condensed splits at its plunger's face: what it holds is its gas. Its air now reads 4.13 C at 30 s (main 4.19),
  1.17 C at 60 s (main 1.17), 0.18 C at 180 s (main 0.10).
- **A flask over a burner broke WP3** (`test_walls`, water poured into a hot flask): its floor at 640 K, its wet wall a
  millimetre, its dry wall 14 cm at 296.35 K. The fit dips to 275 K. Its hot first 2 cm decay over 9 mm, and eight
  Simpson parts to the 14 cm piece left them as one node at the split, where a narrow ramp's share is nought, so no
  shares were found. Now each piece takes four parts to each decay length where it is longer than two (8 to 128 parts).
  Only a bounded profile pays for it. `test_wall_profile.cpp` holds that flask.

The clamp at ten stays where a contact's cell is near its ring's mean but the profile over its stretch is not (a
liquid's gas over it, in a dry cell that reaches from a bath into the room). See Open.


### 10.13 Each knot's two sides (the inbox for the user, question 76)

With the bath fixed, Charles's line met nothing at −253 °C (truth −276, tolerance 15; main −272). The ice bath's humid
air laid dew on the barrel's outside just over its water (the room's face read over the whole dry wall, under the
bath's brim too), and in the hot bath the plunger rose 1.2 cm: knots 10 and 11 passed to the wet cell with 1.9e-5 mol of
that dew, and the air inside took it, 2.5 % steam at 70 °C (main 1 %), 35.66 mL where its line asks 35.10. A knot's dew
was one pool, as a ring's was on main (Stage 441's one side, by the gases); main's rings never held outside dew where its
air would reach.

The inbox, for the user (question 76): A, in this stage. Now:

- **Each knot keeps its outside's share** (`Item::lying_out`, saved; the rest inside), and the floor its outside's
  (`Item::floor_out`: the outside's and the whole it was brought to, saved). A face whose gas is its vessel's own column
  is the inside's, any other the outside's (`outside_face`). `follow_knots` lays each of the step's rows on its face's
  side, at its knot; a face read as one, over its cell's knots (taken by their inside area, given back by what lies on
  its side). `set_knots` brings both to the cells' amounts: a loss from each side by its share, a gain its maker laid
  by its weights (a flame's soot) outside, any other inside; it now runs for every three-cell wall, profile or not.
- **Each face reads only its side's** (`FaceKnots::lies`): an inside face takes nothing of what lies outside. The room's
  face of a vessel standing in a bath reads only what stands over the bath's brim (`room_span`).
- **The kernel is as it was**: a face gives back only through its ring's one wet face (Stage 441's, the side whose
  gas holds the more of the vapour), now of what lies at its knot on its side. Lifting that for a face read at its
  knots (each side giving back its own) was tried: it parted Stage 411's tube in ice water, two rooms a billionth of a
  kelvin apart, by 1.4e-5 K at its floor (limit 1e-6), where that floor swings a kelvin a step. Open.
- **The view** gives a deposit for each side, each its own knots (`outside_share`, `knots_held(…, side)`), and `set_holds`
  runs dew to the side most of it lies on. Stage 441's `dew_inside` (the side whose gas held the more of its vapour)
  is retired.
- **WP2 by side** (`walls::check_WP2_sides`, each checked step in `follow_knots`): what lies inside and outside each knot
  moved by its own side's rows alone. Its self-test fires on a row laid on the other side and on dew taken from the
  other side (`test_wall_profile.cpp`).

Charles now: the air's steam at 70 °C 1.3196e-5 mol (main 1.31964e-5), absolute zero by its two readings −271.98 °C
(main −271.94). `test_walls.cpp` holds the syringe from ice water to hot water: its line within 1 % of −272 °C, the hot
bath's dew outside, its air's water its own, WP2 held.

### 10.15 Two found by the commit gate at the sign-off

- **A sealed beaker's shares, there and not found.** `test_knob_areas` and `test_knobs`: a beaker of water at 78 °C with
  the room's loss off, its wet cell at its water's 351.10 K, its floor 0.2 K under, its dry wall 1.5 K under. The
  profile held to those means leaves its bounds; the shares that bring it back are there (the wet's 0.92 up, the dry's
  0.97 down, the ramp narrow), but the quadrature read the ramp by the pieces' own Simpson parts: a ramp of a hundredth of
  a millimetre lay on a node, and a third of a 2 to 4 mm part of glass went to the other cell's share; no shares were
  found and WP3 parted by 7 mK. The quadrature now cuts each piece where the ramp starts and ends, and what the clamp
  took is read by the same parts as the pulls (`Profile::quad`; `test_wall_profile.cpp` holds the beaker).
- **A cell holder stepped past its loop.** `test_spectro_lab`: the holder heats its cuvette by its gain (5 W/K) on the
  cuvette's temperature as a step begins. Main steps it every 6 s, twice the loop's own time (the cuvette's 14.6 J/K over
  its gain, 2.9 s), and its reading swung 0.3 K about 49.78 °C; the three-cell wall let the guide take one step of 30 s,
  and it read 51.04 °C. A kind may now say the longest step while it acts (`KindDef::longest`, `Lab::Impl::hand_longest`):
  the holder's is its loop's time. It holds at 49.80 °C, its loss over its gain, and swings no more. The kinetics read in
  a holder (rates, iodine_clock, crystal_violet) step so while it heats.

### 10.16 Three found by the branch's CI gate

- **A save went on otherwise.** `test_verify` (a strict run in parts): the world takes a face's knots only between
  steps, so a step uses those set before it; a save made mid-step and loaded had none, and its part drifted from point 3.
  The save now holds each open edge's knots (`face_knots`, from Stage 591, not digested: a step's own, as the edges' are);
  a trashed vessel's closed edges keep none (`test_trash`).
- **A body's index moved under a told square (O46).** `test_rest`, the zoom play at "settle fit": a deposit's inside
  print appeared before a body, which went from index 19 to 20 with its rows as they were; a pixel's key names its
  refractor by index, the square's signature by its bodies' rows alone. A square is now signed by each body's index as
  well (`squares_signed`).
- **Two readings at the approved limits.** The demo's balloon in `test_ui` is held over 0.75 g as the demo record is
  (the user's 0.75, reading 0.7876); specific_heat's pace re-surveyed (all steps 1247 -> 1304, the most a step's 64 -> 80).

### 10.14 The records at the sign-off (Stage 597: land first, approve after)

Every experiment's report answer within its resolution (charles's absolute zero −271.98 → −272.01 °C, freezing_point's
cryoscopic constant 1.948 → 1.936, heating_curve's heat to melt a gram of ice 332.14 → 331.87 J, dumas's molar mass
45.542 → 45.516). Thirty-six records and two sessions hold readings beyond their resolution, listed for the user (`make approvals`).
The largest, and why each moves:

| Record | The most | Reading | Why |
|---|---|---|---|
| ammine | 1.48e3 | its ice bath's water 145.8 → 160.7 g | the ice bath melts faster (below) |
| alum | 1.03e3 | its ice bath's ice 40.0 → 29.7 g; the bath 0.26 → 1.44 °C at the end; the crucible over the burner 491.1 → 489.0 °C | the ice bath melts faster; a burner-heated wall's profile |
| dumas | 991 | warnings by index: 702 (main 699), so the 698th and later fall a step later; the flask 97.05 → 96.65 °C, the bath's water 778.6 → 778.7 g | the flask's wall in its boiling bath at its own heights (§10.12); the warnings are the 700 mL condensate's (Open) |
| magnesium_oxide | 181 | the crucible after the flare 1217 → 1199 °C; the shut lid's magnesium left 9.8 → 10.9 % | a burner-heated crucible's three wall cells (§10.9) |
| mixtures | 202 | the boiling water bath's water 142.6 → 140.6 g | a burner-heated bath with tubes standing in it at their own heights |
| demo | 67.4 | the flask of blue crystals over the burner 411 → 418 °C, its water 7.66 → 7.18 g | a burner-heated wall's profile |
| freezing_point | 61.3 | the ice-salt bath's ice 23.16 → 22.55 g | the ice bath melts faster |
| extraction | 45.9 | the organic layer's conductivity 0.0196 → 0.0255 µS/cm | a trace, under any meter's use; its cause not isolated beyond the funnel's wall cells |
| session pressure | 3.78e3 | the burst bottle, 112 s after it burst: its gas 104.6 °C (main: none, −273.15), 0.215 g of steam and the room's air; everything 17 s later (the flask reaches 102 °C later) | its 2.4 g of dew lay inside (question 76): it evaporates into the bottle's own gas and out of its mouth, where main's rings gave it to the room directly |
| session demo | 67.4 | as the record demo | |
| boiling, copper_cycle, carbonate, heating_curve, hydrate, antacid, precipitate | 11–28 | a vessel's water by a few tenths of a gram, a burner-heated dish by 1–2 K, a cooling beaker by 2 K | the wall's cells and profile |

**The ice bath.** A lone 1 L beaker of 400 g of ice and 60 g of water (ammine's and alum's) probed for 30 min: in a dry
room it melts 41.9 g (main 33.3 g), in the room's air 46.7 g (main 37.1 g), its outside dew 0.71 g (main 0.50 g). The
dry room's difference is the same, so it is the wall's cells and not the dew: its floor reads 4.6 °C (main 3.5), its wet
wall 1.9 °C (main's rings 1.2 to 1.6), so the room's heat reaches the ice through a warmer glass. Roughly (free convection
and radiation, some 10 W/m² K over its 0.035 m² below the level, 20 K) a bath of that size takes 7 to 10 W, 40 to 55 g in
30 min: the stage's nearer, an estimate and not a measurement.

## 11. Open

- **A long wait's gas behind its glass** (a kernel stage, after 591, if it is still wanted). One wait of 30 s left a
  syringe's gas some 0.04 K further from its glass than the same 30 s waited 2 s at a time, in every wall model: the
  adaptive step lags a gas's return to its glass. Since the syringe's gas is its own wall cell to its plunger (§10.12)
  the Stage 402 test passes again as main has it, one wait of 30 s (99.9804 mL; main 99.9806), and waits so again.
- **What a coat's change re-reads** (an optics stage, after the cost stage that follows 591; the inbox, request 83). A
  census first: each pixel read in the mixtures close-up's held stretch by the rule that read it (its own band, a
  neighbour's, the margin of a quarter of its rays' rows, a change not told). Then the rule that reads most: a knot's band
  to the rows its change can show, or the rays' margin, held by O48 and O46; `lay: mixtures` back under 0.5 (its limit 0.6
  since this stage: 0.55, then 0.6 after the 589 merge, the user through the inbox, question 71; the cause they were given
  then is corrected in §10.7).
- **A wall's light to its contents' top by the profile** (dropped from this stage, §10.9). Stage 589's light from the
  dry wall to the contents' top reads the dry wall's mean; the hot glass just over the top sees the top most, and the
  profile weighted by each height's view of the top (`walls::disc_view`) is the right drive. Tried here: it moved an
  aluminium bed 2 K, and magnesium burnt under a shut crucible lid from 9.8 % left (main) to 6.5 %, past its test's 8 %
  (11 % without it). A stage of its own, with its readings judged.
- **Each side giving back its own** (§10.13): a face read at its knots gives back only through its ring's wet face, so
  a ring's inside dew under a wetter room stays until the inside's gas is the wetter. Lifting it parted Stage 411's
  cusp test (a tube's floor in ice water swinging a kelvin a step): that floor's swing first, then the rule.
- **A contact between two of a cell's heights** (§10.12). Heat crosses between cells' means; a contact passes what the
  profile over its stretch passes by scaling its conductance by the profile's difference over the means', held to
  [0, 10]. Where the contact's cell is near its ring's mean but the profile over its stretch is not (a syringe's gas over
  its liquid, its dry cell reaching from a bath into the room), the scale meets its ceiling and the gas lags. A third
  wall cell, or a source term in place of a conductance, would carry it.
