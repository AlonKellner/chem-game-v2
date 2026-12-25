# TDD 721: a heavy gas poured, and spread over the bench (Stage 721; plumes P2)

GAME_SPEC §4 (a vessel's mouth), §12.5 (A mouth's gas), §18 SM1. The plumes track's second stage, on Stage 706 (P1).

The user, 2026-12-21: "I want an animation similar to spilling, where there should be some shape above the top of the
vessel for gas, and then some animation as the gas moves from the mouth of the vessel, up if it's ligther then air,
down if it's heavier."

The inbox's q223, on the user's behalf (2026-12-22):
1. Approved: the tilt law (Epstein's level law blended into Linden's doorway), the lip's falling plume, Britter's spread
   over the bench gated at its source's conditions, nothing precomputed.
2. The user's own answer: "narrow the wet vessel rule as recommended". The liquid's own vapour keeps to diffusion (the
   2026-12-01 rule's reason kept); every other gas crosses the mouth by buoyancy. A kernel change: ASan before it lands;
   fizzing flasks' records move (land first, approve after).
3. Approved: putting out a candle with poured carbon dioxide is a later lab stage.

## 1. Phases

| Phase | What | Where |
|---|---|---|
| 1 | A tipped mouth's exchange: Epstein's level law and the orifice law of a tilted round opening | `walls::exchange_flow_turned`, lab_vessels.cpp |
| 2 | A wet vessel's own gases beyond the room's air by buoyancy, its air and vapours at their old share | `chem::Edge::buoyant`, `World::set_damped`, `convection_of`; lab_vessels.cpp, `gas_density_without` |
| 3 | Where a heavy gas lands, and its layer over the bench (Britter's gravity current, the draughts' mixing) | `shimmer::landing_of`, `Pool`, `spread` |
| 4 | The scene: S_GROUND, a source's own box; the shader's layer and the plume ended where it lands | optics_scene, optics_pixel.glsl `shimmer_layer` |
| 5 | The screen: a tipped vessel's lip source, a standing vessel's layer about its foot | ui_compose.cpp (`settled`, `ground_of`) |
| 6 | Records (fizzing flasks), ASan, pictures, the ask | — |

## 2. The laws

**A tipped mouth.** Upright, a heavy gas sits stably in its vessel and Epstein's exchange through a horizontal opening
is nought; a light one's goes as before. Tipped by θ, the opening's two ends stand `2 a sin θ` apart, and the orifice law
(each strip of the opening at its own head of `g'`, `C_d = 0.61`) gives through a round opening of radius `a`

    Q = 2 B C_d (2 g' sin θ)^(1/2) a^(5/2),   B = ∫ over the unit circle of the head's root = 0.47928

and through a rectangle `W` by `H` the same sum is Linden's doorway, `(C_d / 3) W H (g' H)^(1/2)` (the gate's test sums
both numerically against the closed forms). The exchange is the larger of that and Epstein's level law weighted by
`|cos θ|` (by its densities as it stands: upright the vessel's below, upside down the room's), and is Epstein's to the
bit upright. A light gas upside down is stable, as a heavy one upright.

**A wet vessel's gases.** The user's rule of 2026-12-01 kept a wet vessel's mouth to diffusion: its gas is held at its
liquid's saturation, and buoyancy would carry its vapour away far faster than its liquid evaporates (that rate is not
modelled: §20). That reason is about the vapour alone, so (the user, 2026-12-22) only the vapours keep to it. The
buoyant exchange of a wet vessel is driven by its gas's density without its vapours, at the room's temperature, and
carries only the vessel's own gases beyond the room's air (a species at more than twice its share of the room's air,
the four most beyond it): `Edge::buoyant` names them, and every other species (its air, its vapours) crosses at
`Edge::damped_share`, the share of the flow it had before; `Edge::convection_of(species)` is the edge's convection,
times that share for those. The room's air comes in for what leaves by bulk flow. A vessel with more than four vapours
keeps the old rule.

The first form (every species but the vapours at the full exchange) moved records far beyond their resolution, the
inbox found (approvals 51 to 66): copper_cycle's heated beaker 75.8 to 57.5 C, alum's bath 86.0 to 88.1 g of water.
Epstein's exchange goes as the square root of the density difference, so a trace of carbon dioxide or a little oxygen
used drove a large exchange, and with every species at it, the hot beaker's whole air was swapped for the room's: the
heat the 2026-12-01 rule held in. Only the vessel's own gases at the full exchange, a trace moves a trace.

Traced further, those lists were not that swap (the 12:00 and 12:30 lists alike): copper_cycle's beaker is read after
its contents are poured off, and under the old rule a film of 58 ug of water kept the emptied beaker's hot air in at
those readings (75.8 C); with the magnesium's hydrogen leaving by buoyancy the pour drains a little sooner, the film is
gone, and the empty beaker cools as a dry one (66.3 C): a law this stage means. Ammine's were ammonia over its
solutions leaving by buoyancy; the inbox (2026-12-22, option A): a gas whose dissolved form lies in the liquid is the
liquid's vapour too, held at its solution's equilibrium (`SpeciesTable::dissolved_of`: ammonia, carbon dioxide,
iodine), its leaving set by an evaporation not rated. Its cost, in §20: a fizzing generator flask tipped pours little
of its carbon dioxide (a jar of the gas pours); a row in the roadmap (T-PLUME-3) rates a surface's evaporation.

**Where it lands.** A heavy gas's plume (Stage 706's, its weight's) carries, where it lands `fall` under where it
begins, what it sent over its deficit there, so what lands weighs what left (`landing_of`, the gate's test). From a
vessel standing on the bench it lands at its foot; poured into another, at that vessel's mouth.

**Its layer over the bench.** A gravity current's front moves at `Fr (g' h)^(1/2)`, `h` its depth, `g' h = g' V /
(pi r^2)`; with a steady inflow `Q` this gives `r = (4 Fr / 3)^(1/2) pi^(-1/4) (g' Q)^(1/4) t^(3/4)`, Britter's
(1979) `0.84 (g' Q)^(1/4) t^(3/4)` for `Fr = 0.94`. The layer keeps `g' V` as it spreads; once its front is slower than
the room's draughts (Stage 706's 5 cm/s), they mix it into the room's air at their speed over its radius. It is state
the screen keeps (`CloudField::pool`), stepped at the frame's time in steps of a fiftieth of a second (as many as 64
over a long frame). Seen across, a disc about the vessel's axis: its column its deficit times the chord, eased to
nothing over the edge's tenth and from all of it at the bench to none at its top.

## 3. Tests

| Test | What |
|---|---|
| measured: a mouth on its side exchanges as Linden's doorway (Stage 721) | the orifice sums against Linden's and the closed form |
| a tipped mouth's exchange (Stage 721) | upright bit-identical, inverted swapped, light upside down none, monotone to a quarter turn, no step |
| a vessel's gas by buoyancy (the user, 2026-12-22) (Stage 721) | CO2 kept upright and poured out tipped; hydrogen over water gone as from a dry beaker; the water's vapour as before |
| measured: a heavy gas spreads over the bench as Britter's steady source (Stage 721) | the layer's radius Britter's within 3 % for Q and g' over 20 times, its volume what landed |
| a heavy gas's layer (Stage 721) | what lands weighs what left; spreads on and is mixed away; no step a frame (SM1); a long frame as many short ones |

## 4. Findings

- Carbon dioxide in a beaker upright, 5 s and 30 s: 0.00501 and 0.00476 mol (the first seconds let out what the test's
  gas put in over the room's pressure); tipped at the full rate, 0.00049 mol after 5 s.
- Hydrogen over 5 g of water, 5 s: 0.00099 mol, as from a dry beaker (0.00103); before, it left by diffusion alone.
- The water's vapour with the hydrogen gone: 0.000311 mol after 30 s, as alone (within 0.1 %).

## 5. Given up, or left

- Britter's constant is read from his abstract as a search's snippet gives it (its publisher's and scilit's pages refuse
  automated readers): 0.84 +- 0.06, Q a volume flux. The full text is not read.
- The layer is a disc of one deficit about the vessel's axis: no raised head, no lobes, no mixing at its front but the
  draughts'. Its mixing rate is a design number (the draughts' speed over its radius).
- Poured into a vessel, the gas is drawn to its mouth, not filling it: the lab gives it to the room's air. A vessel's gas
  in layers is P3's (T-SEP-14).
- Poured over the bare bench (no vessel under the lip) it falls to its plume's reach, no layer.

## 6. Records

Made again on this Mac (9e654ad8d). Beyond their instruments' resolution, listed for the user (land first, approve
after; approvals 26, 27), both a reaction's hydrogen leaving its wet beaker by buoyancy, as this stage means:

- **copper_cycle** (approval 26): the beaker's air after its contents are poured off, 75.8 to 66.3 C (94.8 of its
  resolution): the old rule's film of 58 ug kept the emptied beaker's hot air in; the magnesium's hydrogen leaving, the
  pour drains a little sooner and the empty beaker cools as a dry one. Its waters 0.14 to 0.16 g (14 to 16).
- **alum** (approval 27): the aluminium's hydrogen leaving, the beaker 0.14 C warmer as it is cooled (1.39), and the ice
  bath 0.13 g less melted (12.7).

Within their resolution, made again: activity_series, entropy, nernst, the demo's session (the most by 0.171 of one).
The first form's lists (1 to 20: gravimetric, lechatelier, sulfate, conductivity, ammine, extraction and more) are gone
with the air kept out of the exchange and option A.

**Its shader's budget** (2026-12-23, merging main after 706 landed): the ground layer adds 24 lines of code and one function to `optics_pixel.glsl` (tools/shader_budget.json: 10154 lines, 445 functions).

**Stage 548's speck test under the narrowed rule** (2026-12-23, the train's gate): `test_crucible_lab.cpp` held a flask
with 20 g of water to diffusion (its hydrogen left 1.3 times the dry flask's after 10 s). Under the user's narrowed rule
(item 2 above) hydrogen crosses a wet mouth by buoyancy: after 10 s the dry flask holds 0.005977 g, the wet 0.005582 g
(a little less: its water's vapour, rising to saturation from 0.00298 to 0.00573 g, pushes gas out), the speck's
0.0059777 g (the dry one's to 3e-7). Shown to be 721's alone by turning its wet-vessel block off (the wet flask back to
0.009343 g, the dry one's unchanged to the bit). The test now holds the wet flask's hydrogen to what the dry one's predicts, set before the numbers were read: the mouth
carries the same volume a second from each, so a share goes as exp(-Q t / V), the dry one's share left raised to
V_dry / V_wet (351.4 and 331.4 mL of gas), less the gas the water's vapour pushes out as it rises to saturation; held to
3 % (the drive's reading of the gas without its vapour, some 1 % of the rate). Expected 0.005569 g, found 0.005582 g
(0.2 %); the wet flask holds less than the dry, as the rule says. The speck's is held to the dry one's within a
thousandth: its subject (a speck leaves a mouth as none does) kept. A signed stage (721) changed an older stage's (548)
test: said at its land.

**Alum's record made again from main's** (2026-12-23): the branch carried an alum record older than main's (Stage 670's
moves not taken), so its pace parts' points no longer fell on its play (two parts ran to the experiment's end, 4.3
times their record). Main's record taken and made again: 721's own moves listed for the user (land first, approve
after); its pace parts made again.

**copper_cycle made again on main with Stage 714 (2026-12-23).** Its readings are the user's approved ones (approvals 26
and 27, 9e654ad8d) to the digit; what is new is main's glass-strain warnings (Stage 714) under 721's gas: main's three
(67.20, 67.21 and 218.29 s) become 67.20, 67.21 and 216.37 s, and a fourth at 253.54 s (the funnel's glass strained to
56 % of what cracks it), listed for the user (make approvals).
