# TDD 457: thin hazes as two fluxes, and powders darker under a liquid

T-LIQ-19 (`docs/roadmap/ROADMAP.md`). The user, 2026-12-14, at Stage 316's sixth look: "the cloud has the exact same
color as the cone, so it looks like they aren't different at all"; then, after phase 0's first finding, "Narrow 457 to
thin hazes and the wet powders".

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What a cloud's optical depth is in the precipitate's beaker, and what Kubelka and Munk make of it (below) | done |
| 1 | A sphere's scattering by Mie's series (`lab/mie.hpp`), held to Bohren and Huffman's sample; each solid's refractive index, sourced | done |
| 2 | A powder's reflectance under a liquid from its dry one: its grains' absorption from the dry row, their scattering in the liquid by Mie | done |
| 3 | A haze's light by two fluxes in the per-pixel source (`shade_layer`, the traced haze): its reflection and what it passes diffusely, over its depth; held to a Monte Carlo of the same slab | done |
| 4 | The scene: a haze's depth by its grains' Mie extinction, scaled for what they throw forward; a solid's colour row under a liquid its wet one | done |
| 5 | Records and the look (signed off by the user, 2026-12-14); `pass-ab`, O4 and the compile's cost not measured (below) | done |

## Phase 0: what a cloud is (2026-12-14)

The precipitate's beaker (10 mL of base poured, Stage 316's bench), its cloud's optical depth across the beaker's
middle as the scene draws it (its extinction a cm, `MORE.x`, at the cloud's share): 260 at 20 s, 120 at 55 s, 80 at
90 s (its grains 1.04 µm, its flocs 17 µm, then 0.6 mm, then the cap). Its grains throw some 85 to 90 % of what they
scatter forward: a transport depth of 12 to 40. Kubelka and Munk's slab at that depth reflects its deep limit to the
eye (R∞: a blue band's 0.70 against 0.70, its light from behind 2 % in the blue and none in the red); it is paler only
where its chord is a sixth of the middle's, within a pixel of the walls. So a thick cloud the sludge's colour is right,
and the stage is narrowed (the user) to what the two fluxes change:

- **A thin haze** (an optical depth of 1 to 5: a few drops of a precipitate, a turbid cuvette, a cloud's last moments).
  Today a haze turns back the room's light coloured by its solid's reflectance as a deep powder, `scatter · haze`
  (`shade_layer`): a thin haze of blue grains as blue as a heap of them. A thin haze shows its grains' single
  scattering, nearly white for a weak absorber, and light scattered many times, through as well as back.
- **A powder under a liquid** is darker than dry (wet sand; Twomey, Bohren and Mergenthaler 1986; Lekner and Dorf 1988):
  its grains' index against the liquid's is nearer one, so they scatter less while they absorb as much. Every solid's
  row is a dry powder's.

## The model

**Two fluxes.** A layer of grains, lit diffusely from both sides (the room), as Kubelka and Munk: S its scattering
and K its absorption a length. Their deep limit, R∞ = 1 + K/S − √((K/S)² + 2K/S), is van de Hulst's similarity form
(1 − s)/(1 + s) with s² = (1 − ω)/(1 − ωg) when K/S = 2s²/(1 − s²): S the grains' transport scattering
(σ_sca (1 − g)), K twice their absorption. So a row R∞ gives s, and with the layer's depth for what is turned aside or
taken, τ' = τ_abs + τ_tr (Joseph, Wiscombe and Weinman's δ scaling: what goes forward within the peak counts as
unscattered), S X = τ' (1 − s²) and K X = 2 τ' s². The slab, with a = 1 + K/S and b = √(a² − 1):
R = sinh(b S X) / (a sinh(b S X) + b cosh(b S X)), T = b / (a sinh(b S X) + b cosh(b S X)).

**A pixel** (`diffused`, the per-pixel source). What lies behind comes straight through as e^{−τ'} (the image); the
ray's line meets the rest, `haze` = 1 − e^{−τ'}, and sends on the room's light of it but what the layer takes in. The
slab lit diffusely takes in A = 1 − R − T of the light it meets, and a diffuse beam meets 1 − e^{−2τ'} of it (its
path is twice the normal's), so the pixel's share is haze · (1 − A / (1 − e^{−2τ'})). In a uniform room a haze that
takes nothing is not seen (A = 0), whatever its depth, as today's `colour · haze` with a colour of one; deep, R∞,
today's; thin, haze · (1 − s²), paler than R∞ (`4r / (1 + r)²` of the haze against r). A haze of bubbles (their
albedo 1) is as it was. A half-deep haze of dark grains sends more than a deep one: light from behind, scattered on.

The first form tried, R + T − e^{−τ'} (all the diffuse light less what comes straight through along the normal), is
nought for a thin haze of dark grains: KM's T is of diffuse light, which meets a layer at twice its depth, so it lies
under e^{−τ'} (at r 0.1, nought up to τ' 1, where the Monte Carlo has 0.10).

**Held to a Monte Carlo** (`test_thin_haze.cpp`): a slab of isotropic grains lit by the room from both sides, seen
along its normal, traced back from the eye, its albedo the one whose deep slab sends r (bisected: 0.45, 0.89 and 0.993
at r 0.1, 0.4 and 0.8, where KM's 1 − s² is 0.33, 0.82 and 0.99: the two fluxes are diffuse ones, the eye's ray one
way). Over τ' 0.1 to 5: within 0.04 of the room's light at τ' ≤ 0.5, within 0.11 at every depth (the largest at r 0.4,
τ' 2: 0.46 against 0.57), and as near as Stage 45's r · haze or nearer at each.

| r | τ' | two fluxes | Monte Carlo | r · haze (Stage 45) |
|---|---|---|---|---|
| 0.1 | 0.1 | 0.029 | 0.038 | 0.010 |
| 0.1 | 1 | 0.112 | 0.152 | 0.063 |
| 0.1 | 5 | 0.100 | 0.103 | 0.099 |
| 0.4 | 0.5 | 0.290 | 0.321 | 0.157 |
| 0.4 | 2 | 0.461 | 0.568 | 0.346 |
| 0.8 | 0.5 | 0.386 | 0.389 | 0.315 |
| 0.8 | 2 | 0.823 | 0.839 | 0.692 |

A pale haze at the deepest a haze holds (`haze` 1 − 10⁻⁷, τ' 16) still passes some light from behind, as a sheet of
paper does: r 0.95 sends 0.98.

**A powder wet.** A grain absorbs what its material does whatever it lies in; what it turns aside depends on its index
against what is around it. Its dry row gives s_dry; Mie gives its transport scattering in air, t_air = Q_sca (1 − g) at
x = π d / λ and its index n, and in the liquid, t_liquid at x = π d n_liquid / λ and n / n_liquid. Its absorption a
cross-section, a = t_air s_dry² / (1 − s_dry²), the same in both; s_wet² = a / (a + t_liquid), R∞_wet =
(1 − s_wet) / (1 + s_wet). A solid with no sourced index keeps its dry row (§20).

**What a row was placed in** (found at the first CI gate, 2026-12-14). Stage 316's test of the precipitate's cloud
(the user's look of 2026-12-10: the cloud lighter and greyer than the solution it clouds) failed: the cloud came to
1.6 from the solution on the eye metric, L 66.4 against 66.2. Copper hydroxide's row is no dry powder's: it was
placed by eye "so the precipitate is its pale blue" (sources.json, Stage 44), as it is seen in water, and darkening it
again counted the water twice; so were iron(II) hydroxide's and brochantite's. The white precipitates' 0.85 is a white
crystalline powder's, magnesium oxide's a reflectance standard's, ice's snow's: dry. `grains.json`'s `placed_in` names
the index of what a row was placed in where it is not air (water's 1.333), and a row goes from that medium to what
lies around it by the same law: the similarity's odds (1 − s²)/s² scale by the grain's transport scattering in the one
over in the other (`scatter_ratio` around's over placed's; a ratio over one dries it, paler). So copper hydroxide under
water is as placed and paler dry. The cloud then: L 71.6 against the solution's 66.2, 8.9 apart (the test asks 7).

## Phase 5: records and the look (2026-12-14)

- **Records.** CI's gate on 9ba92076 ran all 55 golden records (`verify_golden.*`): each passed, no digest or reading
  moved. The change is the picture's alone.
- **Merged with Stage 460** (a solution's index with its solutes'): the grains' liquid index is the solution's, so a
  row placed in water meets a liquid a little off water's and asks `scatter_ratio` twice; the second call moved the
  kept vector the first had returned a reference into (a crash in `flocs: a thick cloud's floor`). It returns a copy.
  The cloud then: L 71.3 against the solution's 66.2, 8.5 apart.
- **Not measured**: `make pass-ab` against main, the screenshots' O4 and the cold compile (`step_pixel` written out
  +0.8 %, `tools/shader_budget.json`). The user looked and signed off, 2026-12-14.

## Open

- The room's light diffused through a haze is the room's, not a blurred picture of what lies behind it (no more rays).
- A haze is grey in its depth (its extinction at 550 nm); its colour is its row's.
- A heap partly out of its liquid is its wet colour throughout. (Stage 1753 replaced this: one colour, its dry and wet rows
  mixed by the share of the bed its liquid wets.)
