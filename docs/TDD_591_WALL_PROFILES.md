# TDD 591: a vessel's wall as two cells with a profile (Stage 591)

The user, 2026-12-19, on the cold finger's rings (Stage 584's look): "Why are there so many rings? Could we represent it
as a single ring with a profile or two rings with a gradient between them? In general, we should prefer single ring
profiles or dual ring gradient", then: "it should be true for all layered cells and rings, not just rings". This stage
applies the rule to a vessel's wall, Stage 53's rings (GAME_SPEC §6 "The wall in rings"; `lab/walls.hpp`,
`docs/TDD_53_WALLS.md`), and names the other layered sets it leaves for stages of their own (§7).

**Status: a design, for the user's approval.** Nothing is built.

| Phase | What | Status |
|---|---|---|
| 591.1 | The design: the wall's cells, its profile, what reads it (this document) | The user's choices, 2026-12-20 (§8) |
| 591.2 | The profile: the fin equation by segments, the cells' means held (lab, `walls.hpp`) | — |
| 591.3 | The wall's cells: a floor, a wet wall and a dry wall, glass moved at the level (lab, kernel's `transfer`) | — |
| 591.4 | Deposits, dew, frost and soot by the profile: where each lies, at the temperature where it lies (kernel, lab) | — |
| 591.5 | Drawn and read: the temperature row, the coats, the prints, the thermal camera (lab, the pass) | — |
| 591.6 | Tests: the profile against the fin's closed form; the invariants and their self-tests; SM1's rows | — |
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

**The cells' means hold it to their heat.** The steady shape is what the wall would come to; the cells' energies say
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
