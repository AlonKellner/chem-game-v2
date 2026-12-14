# TDD 460: a gradient bends light; a solution's index (Stage 460)

T-SEP-9's rays (`docs/roadmap/SEPARATION.md`; R-SEP-5), after Stage 455 drew a graded column's colour. The user's
choices (2026-12-14):
- **Index:** the solutions' index is added. Measured molar refractions for the table's ions, sourced, documented and
  gated, so a salt's gradient bends light too (T-SEP-4's refractometer will read the same).
- **Laser:** a laser pointer through a spun tube is a stage of its own. 460 bends the view's own rays.

**Bit:** the picture alone moves; no digest reads it. The views gain a field (`solutes_mixing_ml`) that no digest reads.

## Phases

| Phase | What | Status |
|---|---|---|
| 460.1 | Molar refractions (`media.json` `refractions`, `chem::optics::molar_refraction`), the two gate tests | Done |
| 460.2 | A solution's index by Lorentz and Lorenz: the body's, each band's, each stratum's (`optics_scene.cpp`); the solutes' volume of mixing in the views | Done |
| 460.3 | The graded flag and the band table's index rows; Stage 455's α fit over the colour and the index | Done |
| 460.4 | The truth's bent rays (`optics_trace`: `graded_at`, `bend_of`, `bend_way`, `bend_on`) and O39 | Done |
| 460.5 | The per-pixel source's (`trace_one`, `trace_group`), held to the truth | Done |
| 460.6 | Budgets (`shader_budget`, `pass_compile`), the pass's cost on the GPU | In progress |
| 460.7 | The user's look | |

## 1. Why the index varies within a band

The view's rays through a vessel run level, along the layer planes. Were the index a step at each band's plane (each
band its layer's mean), a level ray would meet no plane and never bend: a graded column would bend nothing the eye
sees. So a graded column's index varies smoothly within each band, as Stage 455's colour does: n² is linear in the
level in each half of a band, with the same shares toward each neighbour,

  n²(z) = (1 − w) n_a² + w n_b², w = α (z − m)/(m' − m),

m the band's middle, m' its neighbour's. Linear n² is the profile whose ray has a closed form.

## 2. The ray in a linear n²

With p = n u (the ray's momentum, |p| = n) and the optical parameter τ (dr/dτ = p), the ray equation is
dp/dτ = ∇(n²)/2 = (B/2) up, B the slope of n² with height. So

  r(τ) = o + p₀ τ + (B/4) up τ², p(τ) = p₀ + (B/2) up τ:

a parabola. The along-level momentum is kept, as Snell's law in layers keeps it (n sin θ, Bouguer). Both tracers walk it
as chords:
- each chord ends at a **knot** (a half's end, where the slope changes) or where the way has sagged **BEND_SAG** (2e-3 cm)
  from its chord: τ = 4 √(SAG/|B|);
- a glass wall or an inside surface is met along the chord; at a meeting the ray's way is the parabola's tangent at that
  share of the chord;
- at a knot the along-level momentum is kept and the vertical one is the new half's: v² = n² − |p_h|². Where v² < 0 the
  ray cannot enter and is **turned back whole** (route mark 219: total internal reflection in a gradient, the mirage's).
  No Fresnel at a knot: n is continuous there.
- **BENDS_MOST** (24) chords a shape (`TRACE_BENDS` in the per-pixel source); past them the ray goes on straight. A
  level ray across a 5 cm graded column takes 18 (O39's own).

A boundary of liquids that do not mix stays a step: a half's end at a stratum boundary is no knot, and the strata's
crossing, with Fresnel (Stage 127), meets it. A metal (k > 0) bends nothing.

## 3. Graded

A body is **graded** where, within one stratum, two neighbouring bands (each with liquid, not `apart`, neither a metal)
have different index rows. Its block's spare number (`SURFACE_LIE + 3`, `shape_vec(block + 12).w`) is its band set + 1;
nought: not graded, the tracers' old way, bit for bit. A split vessel reads its left side's bands (§20).

- **The band table's index row** (`LIQUID_INDEX_ROW` of each band's set) is its layer's index: its clear liquids' mean by
  their shares, plus its solutes. Its long-wave index row is water's.
- **Stage 455's α** is fitted over 2 · ROW values, the colour's then the index's, so a colourless gradient (salt water)
  takes its shares from its index.
- **The geometry hash** reads the band table and each band's index row where graded: a gradient that moves begins its
  pixels again.

A column of two liquids that do mix but stand as distinct layers (oil over water not yet parted, Stage 127's `mixed`) is
graded by its bands' own index; Stage 127's self-test reads it ungraded (its strata read with their mean index is the
corruption it holds).

## 4. A solution's index

By Lorentz and Lorenz, (n² − 1)/(n² + 2) of a solution is

  L = L_liquids φ + Σ Nᵢ Rᵢ / V × L_w(λ)/L_w(589.3),

- φ the liquids' share of the volume (to 1e-4);
- Rᵢ each solute's molar refraction (`docs/DATA_SOURCES.md`, "Ionic molar refractions (Stage 460)");
- V the solution's volume: its liquids', its solutes' at infinite dilution, and **their volume of mixing** (Stage 427's,
  its solutes' part: `ItemView::solutes_mixing_ml`, `LayerView::solutes_mixing_ml`).

The solutes' strength is rounded to 2.5e-5 cm³/cm³, so a gradient spreading slowly keeps its pixels' histories. A solute's
refraction across the visible runs as water's L does. A solute without one is left out, its volume too.

**The volume matters.** The index is sensitive to it (δn ≈ 0.37 δV/V). The first build took the solution's volume as the
views' contents' (each solute's apparent volume at infinite dilution): CuSO₄'s rise came out 16 to 33 % over the measured
rise, KNO₃'s 13 %, NaCl's 2 to 5 %. With the volume of mixing (Pitzer's terms, Stage 427) the lab's rise is the measured
within 5e-4: NaCl and CuSO₄ within about 1 %, KNO₃ 3 to 7 % over.

| Salt (100 g of water) | mol/kg | Lab's rise | Measured |
|---|---|---|---|
| NaCl | 0.349 | 0.00347 | 0.00351 |
| NaCl | 0.901 | 0.00870 | 0.00881 |
| KNO₃ | 0.380 | 0.00340 | 0.00316 |
| KNO₃ | 1.14 | 0.00960 | 0.00928 |
| CuSO₄ | 0.301 | 0.00872 | 0.00877 |
| CuSO₄ | 0.590 | 0.01661 | 0.01667 |
| CuSO₄ | 1.016 | 0.02760 | 0.02754 |
| CuSO₄ | 1.457 | 0.03857 | 0.03812 |

## 5. Where

- `data/optics/media.json` `refractions`; `chem_datagen` emits `chem::optics::molar_refraction` (range −10 to 200).
- `src/optics_scene.cpp`: `Solutes`, `count_solutes`, `add_solutes`; the body's, the bands' and the strata's index; the
  graded flag; the α fit; the hash. `src/lab_views.cpp`: `solutes_mixing_ml`.
- `lab/optics_trace.hpp`, `src/optics_trace.cpp`: `Inside`'s band table (`BANDS_MOST` 64), `Graded`, `graded_at`,
  `Bend`, `bend_of`, `bend_way`, `bend_on`; `trace_group` bends (a tube's `trace` does not). `src/optics_reference.cpp`
  fills `Inside` from the scene.
- `shader/optics_pixel.glsl`: `graded_at`, `liquid_media`'s graded index, `Bend`, `bend_from`, `bend_way`, `bend_on`;
  `trace_one` and `trace_group` bend. Their loops run to `TRACE_MOST + TRACE_BENDS` (a group's `most + TRACE_BENDS ×
  members`) and break at `TRACE_MOST` meetings, so a bend counts no meeting. `optics_pixel_host.inc` holds
  `TRACE_BENDS == BENDS_MOST` and `MAX_BANDS == BANDS_MOST`.

## 6. Tests

- `invariant O39` (truth, `test_reflection.cpp`): in a liquid whose n² is linear in the level the truth's ray is its
  parabola (18 chords, its place within 2.3e-14 cm, its along-level momentum within 2.2e-16) and turns at its height
  within BEND_SAG; through a step it passes at 20° and turns back at 8°. It fires on a way taken as its chord's.
- `invariant O39` (scene, `test_column_lab.cpp`): copper sulfate under water spread through eight layers is graded, its
  bands' index rising to its foot; a level ray across it lands lower than in the scene with no flag (pixel 591.5 against
  551.5), the pass's rays the truth's to 1e-6; O9 and O2 hold. It fires on the column read as not graded.
- `measured: each salt's molar refraction at infinite dilution is the sum of its ions'`: 23 of Fajans and Luehdemann's
  salts within 0.05 cm³ an equivalent, 24 of Heydweiller's within 0.25.
- `measured: a salt solution's index is …`: the model at the sources' densities (NaCl within 6.0e-4, KNO₃ 3.5e-4, CuSO₄
  2.6e-4); the lab's beakers as §4's table.
- Stage 255's O18 at half (`test_view.cpp`) fires on a room not at half through the acid's jar, the lens that shows the
  wall's depth: with the acid's index its solution's, the wider square's rays moved fell to a hundredth (its limit).
- Stage 455's graded-colour test reads its colour with the flag off (its straight rays: a bent ray reads a band's colour
  from another height).

## 7. Budgets and cost

- `tools/shader_budget.json`: 8461 lines (+226), 358 functions (+4); step_pixel written out +4 %.
- `tools/pass_compile.json`: each pass +3 to 4 % in instructions.
- The pass's cost on the GPU (`make pass-times BASE=main`, data/plays/cost.json, no graded body in it: what the bends
  cost where nothing bends), each mark's passes summed, its median over three turns each:

| Mark | main, ms | 460, ms | Change | The turns' ranges |
|---|---|---|---|---|
| settled | 5.25 | 5.63 | +7 % | overlap |
| carry | 7.73 | 7.99 | +3 % | overlap |
| pour | 16.40 | 16.69 | +2 % | apart |
| rest | 52.09 | 55.92 | +7 % | overlap (frame mean 71.1 → 75.0) |
| stir | 22.17 | 22.49 | +1 % | apart |
| fast, infrared, restart | | | 0 | overlap |

  The bend's own work is behind a test of the body's flag; what it costs where nothing bends is the loop's larger body
  (a `Bend` live through each meeting: its registers) in the corners' and the full passes.
- The cold compile (`make compile-cost BASE=main`): 28 s on the clock, 98 s summed over the 14 passes (main 29 s, 104 s):
  as it was.

## Open

- **A laser through a graded tube** (the user's choice, its own stage): a beam bent by the same `bend_of`.
- **A split vessel's right side** is read with its left side's bands.
- **The colour is read at the pixel's own spot** along a bent ray; a ray bent far enough reads another height's colour
  (§20).
- **A coloured ion's dispersion**: its D-line refraction runs as water's across the visible, and near its band it would
  not.
- **Ions with no refraction found**: HSO₄⁻, HCO₃⁻, phosphates, MnO₄⁻, S₂O₃²⁻, the complexes.
