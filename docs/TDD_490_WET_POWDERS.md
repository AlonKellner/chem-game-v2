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
| 2 | A sediment as a bed of finite depth: the ray passes through it as through a haze, its depth by its grains' transport scattering; opaque where that is deep (every bed today, to the bit) | |
| 3 | A damp bed (out of its liquid, within its capillary rise): its film traps what its grains turn back (Lekner and Dorf; MARMIT) | |
| 4 | Records, pictures, the look | |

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

## Open

- **Ice floats.** A floating solid is drawn as a sediment on the floor (GAME_SPEC §20; Stage 485's).
