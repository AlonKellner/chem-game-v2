# TDD 490: wet powders as measured

T-LIQ-19 part 2 (Stage 457's follow-on). The user, 2026-12-14, at Stage 441's look: "Ice looks grey now. Why?", then
"What would be the most realistic and accurate mechanism for wet powder? Try to find the real physics/optics behind it
with data and create the correct general (and specific if required) solution"; the scope chosen: the full general model
(each grain's surface and inner scatterers, a bed of finite depth, a damp bed's film).

## Phases

| Phase | What | State |
|---|---|---|
| 0 | The physics and its data (below; `docs/DATA_SOURCES.md` "Wet powders, Stage 490") | done |
| 1 | A grain's scattering as its surface's (Mie against what is around it) and its inner scatterers' (bubbles, inclusions: the same in any medium); ice's bubbles | done: `mie::inner_per_um`, `data/grains.json` `inner`; a freezer cube's 0.85 lies at 0.66 under water (0.31 without its bubbles) |
| 1b | (found in phase 2, the user's choices 2026-12-14) a grain's absorption from its k where sourced (ice's, Warren and Brandt); the kernel's mush keeps a growing solid's pieces; melting's heat at rest by each grain's share of the liquid | done: `mie::grain_reflectance`, `absorption_share`; `sim.cpp`'s Stage 71 rule by area; Nu = 2 / (1 − a/b) |
| 2 | A sediment as a bed of finite depth: the ray passes through it as through a haze, its depth by its grains' transport scattering; opaque where that is deep (every bed today, to the bit) | done: `bed_code` (MORE y), `bed_depth`; crushed ice in water L 92 against the water's 88, out of it 96-98 |
| 3 | A damp bed (out of its liquid, within its capillary rise) | done as the level its liquid fills its pores to; no rise over it, no film's trap from the side (below) |
| 4 | Records, pictures, the look | done: the 8 records re-made (below); the user's look passed 2026-12-15 |

## Phase 0: why ice is grey, and what wet powders do (2026-12-14)

**What Stage 457 does.** A solid's colour row R∞ is a dry powder's. Under a liquid its grains absorb as dry and turn
aside Q_sca(1 − g) by Mie against the liquid's index (`mie::wet_reflectance`): s_wet² = s²/(s² + (1 − s²) t_liquid /
t_air). A sediment is drawn as an opaque bed (a ray ends in it, `Traced::solid`; a layer's `solid` share hides what is
behind). Ice (1.310 at 589 nm; Warren and Brandt 2008) under water (1.333): its grains turn aside almost nothing
(normal reflectance 8.4e-5 against 0.018 in air), so the absorption the dry row implies (snow's 0.85: a deficit that is
no absorption of ice's, whose k is some 1e-9 in the visible) takes over and the bed is grey. Two errors:

1. **No grain is only its surface.** Freezer ice is milky because of its air bubbles, which keep their index against
   the ice (1/1.31) whatever the ice lies in: bubbly ice scatters k_sca = 1.5 V_f / r (Mullen and Warren 1988, as
   Smedley et al. 2019 give it), g about 0.86 (Light et al. 2004). Opaque or porous grains (ooids, Spectralon) keep
   their brightness under water for the same reason (Zhang and Voss 2006: submerged ooids 16 % brighter than wetted).
2. **No bed is bottomless.** A bed whose grains turn aside little is clear, not grey: clear ice in water all but
   vanishes; what lies behind it is seen. Kubelka and Munk's R∞ is the deep limit; a bed of depth X reflects R and
   passes T (the slab Stage 457's `diffused` already draws for a haze).

**What wetting does, measured.**

- *Light trapped under a film* (Lekner and Dorf, Appl. Opt. 27 (1988) 1278): what a wet surface's grains turn back
  meets the liquid's surface from within; beyond its critical angle it is turned back to them, so they absorb it
  again. A damp surface's absorptance A = (1 − R12) a / (1 − r21 (1 − a)), r21 = 1 − (1 − R̄12)/n² (0.475 for water);
  checked against Ångström's sand, 0.182 dry, 0.091 wet, and black mould, 0.141 to 0.084. MARMIT (Bach and Mauser
  1994; Dupiau 2022, eq. I.5) with a film of transmittance T_w: R_w = t12 t21 R_d T_w² / (1 − r21 R_d T_w²).
- *Grains scatter more forward against a nearer index* (Twomey, Bohren and Mergenthaler, Appl. Opt. 25 (1986) 431):
  Stage 457's Mie ratio.
- *Submerged is not wetted* (Zhang and Voss, Appl. Opt. 45 (2006)): a bed under a deep liquid is seen through the
  liquid's own surface, which the tracer already draws; the film's trapping is a damp bed's (in air), not a submerged one's.

## Design

**A grain** (phase 1). Its transport scattering over its shadow t = t_surface(n / n_around) + t_inner, t_surface by
Mie (Stage 457's), t_inner = k_sca (1 − g_in) (2D/3) its inner scatterers' over its mean chord, the same in any medium
(`data/grains.json` `inner`: a volume fraction, a radius, an asymmetry). Absorption from its dry row as before, over the
dry t (surface and inner).

**A bed** (phase 2). Its grains packed φ by volume, each scattering t over its shadow: its transport scattering a cm
S = 1.5 φ t / D. Seen along a chord X through it: τ' = S X / (1 − s²) (Stage 457's δ-scaled depth), drawn by
`diffused` as a haze of its colour (what lies behind passing e^{−τ'}); where τ' over the bed's thinnest chord is past
16 (every bed of fine grains), as today, to the bit.

**A damp bed** (phase 3). Its part out of its liquid but within its capillary rise h = 2 γ cos θ / (ρ g r_pore): its
colour by the film's trapping (MARMIT with a clear film); over it, dry.

## What was built (phases 1b to 3)

**Two causes of grey ice, found in phase 2.** Probing an ice bath's bed (`test_wet_powders.cpp`) showed its 2,000 pieces
of crushed ice (4.9 mm) were 229 million grains of 100 µm one frame in: Stage 71's mush (a solid with a grain grows as
crystals no larger than it, for ice's dendrites in a supercooled liquid) counted all of a growing solid again as crystals
of its grain whenever it grew at all, and a few micrograms of the room's vapour settle on ice at 0 °C every step. Every
ice bath melted on 38 times its pieces' area. The user chose to fix it here: what grows fills the grains up to the grain's
size first, only what is over is new crystals, and the count is the equal spheres' with the old and the new area together
(the same count as before where a supercooled liquid freezes from its first nucleus). Second, ice's row (0.9, calibrated
under fine snow's 0.96-0.98) read as absorption: under water, where its grains turn aside a seventh of what they do in
air, that absorption took over (0.48 at 100 µm). The user chose absorption from the data: `grains.json`'s `absorption`,
Warren and Brandt's k, a large weakly absorbing sphere's Q_abs = α (2D/3) m²(1 − (1 − 1/m²)^(3/2)) (held to Mie within
6 %), the grain's deep reflectance its own by van de Hulst's similarity.

**The bed seen through.** The scene works out each vessel's bed's transport scattering a centimetre in its liquid and in
air, 1.5 φ t / D by its grains' counts and sizes (`mie::grain_transport`: Mie at 589 nm plus the inner term), and packs
both in MORE's y (`bed_code`: two 12-bit codes, 0.35 % in their logs, exact in a float; 0 an opaque bed, as before, which
every bed past e^(−16) within a millimetre in both is: every precipitate's, so nothing else moves). A bed seen through is
no sediment to the tracer (its lie's sediment flag off), so no tracer changes: every haze function (`layer_at`,
`haze_along`, `spot_haze`, `white_at`) adds `bed_depth`, its scattering along the line of sight's chord through the heap
(a cone on the floor clipped by the vessel; a sludge level), wet under FORM's z, dry over it. FORM's z, the level of the
liquid and the solid together, was wrong for a bed its liquid does not fill (hidden while the bed was opaque): it is the
level the liquid fills the pores to. Jurin's rise (2 l² cos θ / r, some 0.9 cm in crushed ice) was tried over it and
taken out: in a vessel that does not drain, the water stands in the pores to the level its volume fills and the
capillary fringe lies within that; the rise is over a water table, which lies under the saturated zone's top. It
showed as a pile with a trace of meltwater wet 0.9 cm up. A drained bed's fringe (a filter cake's) is its liquid's,
the lab's. Traced pixels read the bed no lower than its floor: rays bent up through a thick base meet its foot, as they
ended in an opaque bed there.

**The film's trap is not drawn.** Lekner and Dorf's darkening is light a damp surface's grains turn back that its free
liquid surface holds in by total reflection. The bench is seen from the side, through glass against the bed: no free
surface lies between the eye and the bed's grains (the glass's outer face is every vessel's, drawn already). It would
matter for a bed seen from above; none is.

**Ice melts on its real area, its heat across the film.** With the mush fixed, every ice bath melted on its pieces'
area, some 40 times less than before, and the heat law Stage 71 gave melting (Nu 2: a sphere in unbounded liquid)
held a bed of crushed ice in a little meltwater 6 °C above 0 while a burner heated it (heating_curve, before its
stir). In a mush the liquid is a film between the pieces, and its heat crosses the film, not a piece's size. Each grain
now conducts to its own share of the liquid, steady conduction between concentric spheres (the outer one Happel's
cell): Nu = 2 / (1 − a/b), (b/a)³ = 1 + V_liquid / V_solid. 2 in plenty of water (a 22 mm lump in 100 g: 3.2), 135 for
crushed ice in 5 g of its water (`ice: crushed ice in a little of its meltwater ...`). heating_curve's ice plateau
holds at 0.1-0.3 °C for 150 s, then turns up over some 25 s (0.5, 0.8, 1.5, 3.0, 6.5, 9.7 °C at 5 s apart), as its
last pieces, few and small, melt in water that the flame warms. Ice's own attachment (1e5, calibrated as "large
enough that heat sets the pace") is unchanged: it still is.

**The same rule in a crucible.** magnesium_oxide moved too (its crucible 2,894.3 to 2,891.3 °C in the flare), with no
ice in it: the mush rule is every grained solid's. Traced, the rule ran 119 times, all of one reaction making solid
magnesium over 2,020 °C: the nitride giving its nitrogen back (its ΔG passes nought at 2,270 K under the crucible's 0.77
bar of nitrogen by the table's own values; the oxide would hold its oxygen to 1e-16 bar there). Each step put some
2e-7 to 3e-6 mol of magnesium back on the 9e-3 mol lying there, and the old rule then counted the ribbon's 3,900 bits (0.4 mm)
as 31 million grains of 20 µm, 13 to 20 times their area. They are 3,900 to 15,400 now, the new crystals' own. The base
commit and main as it stood (285b9b843) both matched the record digest for digest: the move is this rule's.

**Measured.** `wet powders: crushed ice in its meltwater is seen through ...`: water L 88.2; crushed ice in it 92.3 under
the water, 96.2 over it; dry 97.6; a fine baryte bed opaque (its code 0). Frost on crushed ice for 2 s: 0.35 mg, its pieces
2,000 → 2,120. 10 g of water in 110 g of crushed ice: wet to 0.68 cm; a trace of meltwater: none of it.

## Records (the user's approval, 2026-12-15)

The golden check of every experiment on the merge with main (Stage 493): 70 as recorded, 8 beyond their resolutions, all
by the kernel's two changes (pieces kept, melting's heat by each piece's share). Each run was compared reading by
reading: no product's mass, freezing point or instrument the experiments are about moved past its resolution, but these.

| Experiment | The most moved | Recorded | Now | Resolutions |
|---|---|---|---|---|
| heating_curve | the ice's beaker as the last milligram goes (step 12) | 0.66 °C | 6.14 °C | 54.8 |
| alum | the bath's ice (step 26) | 35.17 g | 35.98 g | 80.5 |
| charles | the cold bath's ice (step 3) | 57.87 g | 58.03 g | 15.8 |
| thermometer | the cold bath's ice (step 5) | 59.16 g | 59.24 g | 7.9 |
| ammine | the bath's ice (step 31) | 322.09 g | 322.12 g | 3.7 |
| freezing_point, freezing_ideal | the bath's salt undissolved | 32.21 g | 32.33 g | 11.5 |
| freezing_point | the water's tube after its jump back (step 12) | −0.18 °C | −0.004 °C | 1.8 |
| magnesium_oxide | the crucible in the flare (step 10) | 2,894.3 °C | 2,891.3 °C | 30.4 |

heating_curve's tutorial said the line stands still "until the last of the ice is gone"; it says now until the ice is
nearly gone, then that it bends upward, and why (the user's choice).

charles's pace record was made again (`data/pace.json`, 499 steps in 7 samples to 561 in 8): its cold bath, melting on
its pieces' own area, takes a ten-second sample more to cool the flask; a sample costs the steps it did (71 to 70).

### On the merge with Stages 496, 497, 498, 502 and 507 (the user's approval, 2026-12-15)

Every experiment against main's records (Stage 507's): 87 as recorded, alum (0.35 of a resolution) and ammine (6e-5)
within resolution, magnesium_oxide beyond by two of its crucible's temperatures. The oxide's mass is within 0.011 of its
resolution.

| The crucible | Main's (507) | With this stage | Resolutions |
|---|---|---|---|
| in the flare (steps 10, 11) | 2,911.3 °C | 2,910.9 °C | 4.5 |
| the nitride burned off (12, 13) | 1,660.5 °C | 1,674.1 °C | 136 |
| dried (17, 18) | 423.8 °C | 423.8 °C | 0.003 |

Stage 502 takes the scattering of a grain past 1 mm at 1 mm. Joined to this stage's by its session: the grain's surface
alone is held to 1 mm; what its bubbles turn aside and what it takes in are its own size's.

## Open

- **The same cell for what dissolves.** A crystal dissolving in a little liquid (Sh 2 at rest, Stage 57) has the same
  geometry; its transport is left as it was, as no record of this stage asks for it.
- **Ice floats.** A floating solid is drawn as a sediment on the floor (GAME_SPEC §20; Stage 485's).
- **magnesium_oxide's crucible as the nitride burns off reads some 12 °C high by its steps.** With the guide's limits
  times 1, 0.7, 0.5, 0.3 and 0.1 (`LAB_GUIDE_SCALE`) it reads 1,674.1, 1,665.0, 1,663.4, 1,662.3 and 1,661.9 °C. The step
  of the tutorial ends as the magnesium and the nitride are both under 0.1 mg, and the crucible is read then, as it
  cools: in each of these runs the magnesium passes last, in main's record the nitride.
- **alum's ice bath reads further from short steps at 100x.** Reported by the session of Stage 515 (2026-12-15; not
  measured again here), `chem_tool pace alum --part 0 --to 8 --no-samples --converge 1`, ten-second samples against the
  guide's limits at a tenth: at step 7 the bath's water 79.926 g against 79.785 (14.1 resolutions; 1.88 before this
  stage), at step 8 3.0 resolutions after 120 s (0.25) and 1.15 to 1.18 from 720 s (0.12). Long steps alone: the strict
  records play 1/60 s. A guess, not checked: a grain's share of liquid (`at_rest`) is read as the step begins, and
  nothing in the guide holds it while a bath starts as a thin film between its grains.
