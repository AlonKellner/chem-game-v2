# TDD 457: thin hazes as two fluxes, and powders darker under a liquid

T-LIQ-19 (`docs/roadmap/ROADMAP.md`). The user, 2026-12-14, at Stage 316's sixth look: "the cloud has the exact same
color as the cone, so it looks like they aren't different at all"; then, after phase 0's first finding, "Narrow 457 to
thin hazes and the wet powders".

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What a cloud's optical depth is in the precipitate's beaker, and what Kubelka and Munk make of it (below) | done |
| 1 | A sphere's scattering by Mie's series (`lab/mie.hpp`), held to Bohren and Huffman's sample; each solid's refractive index, sourced | in progress |
| 2 | A powder's reflectance under a liquid from its dry one: its grains' absorption from the dry row, their scattering in the liquid by Mie | |
| 3 | A haze's light by two fluxes in the per-pixel source (`shade_layer`, the traced haze): its reflection and what it passes diffusely, over its depth; held to a Monte Carlo of the same slab | |
| 4 | The scene: a haze's depth by its grains' Mie extinction, scaled for what they throw forward; a solid's colour row under a liquid its wet one | |
| 5 | Records, `pass-ab`, O4, the compile's cost, the look | |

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

**A pixel.** What lies behind comes straight through as e^{−τ'} (the image), and the room's light diffused into the
ray is R + T − e^{−τ'} of it: in a uniform room a haze that takes nothing is not seen (R + T = 1), whatever its depth,
as today's `colour · haze` with a colour of one. Deep, R∞, today's. A haze of bubbles (their albedo 1) is as it was.

**A powder wet.** A grain absorbs what its material does whatever it lies in; what it turns aside depends on its index
against what is around it. Its dry row gives s_dry; Mie gives its transport scattering in air, t_air = Q_sca (1 − g) at
x = π d / λ and its index n, and in the liquid, t_liquid at x = π d n_liquid / λ and n / n_liquid. Its absorption a
cross-section, a = t_air s_dry² / (1 − s_dry²), the same in both; s_wet² = a / (a + t_liquid), R∞_wet =
(1 − s_wet) / (1 + s_wet). A solid with no sourced index keeps its dry row (§20).

## Open

- The room's light diffused through a haze is the room's, not a blurred picture of what lies behind it (no more rays).
- A haze is grey in its depth (its extinction at 550 nm); its colour is its row's.
- A heap partly out of its liquid is its wet colour throughout.
