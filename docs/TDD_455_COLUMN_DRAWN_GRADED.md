# TDD 455: a column drawn graded (Stage 455)

T-SEP-9's colour (`docs/roadmap/SEPARATION.md`; R-SEP-5). The user's choice (2026-12-14): the colour now, the rays
bent by an index gradient (a laser through a graded column, a mirage) a stage of their own.

A vessel's column is its layers, each its mean (GAME_SPEC §6). The picture drew each layer as a band of its own
colour (Stage 47), so a gradient the column has resolved into thin layers showed as a stair. This stage draws each
band's colour as a profile by height.

**Bit:** the picture alone moves; no digest reads it.

## Phases

| Phase | What | Status |
|---|---|---|
| 455.1 | The band table: each band's middle and two shares (`BAND_STRIDE` 6, `MAX_BANDS` 64), O1 on them | Done |
| 455.2 | Each band's profile: minmod's limited slope, its shares the fit over wavelengths (`bands_of`) | Done |
| 455.3 | The per-pixel source reads a band and the neighbour it runs on into (`band_in`, `Wet`, `band_read`); the flat view in slices | Done |
| 455.4 | Tests: a graded column, a step, a step beside a gradient, oil over water; the tube's table | Done |
| 455.4b | The per-pixel source held to its budget: one band read a place, one `band_in` for a split's sides (smaller than before) | Done |
| 455.5 | The user's look | Signed off 2026-12-14 |

## 1. Why not linear between middles

The first design ran each band's colour linearly from its middle to its neighbours' (as a layer's temperature runs,
Stage 53; the gradient the kernel's flux between two layers assumes). A probe of the layers bench and of water over
copper sulfate (each 80 g) showed why not:

| Bench | Layers after 10 s | 1 min | 5 min |
|---|---|---|---|
| layers (green over blue) | 4 (the step between two 40 mL layers) | 4 | 4, an hour on |
| water over blue | 5: 39, 39, 1.25, 1.25, 79 mL; the step between the two thin ones (0.03 to 1.36 mol/kg) | 5 | 8: 0.30, 0.55, 0.91, 1.16, 1.27 mol/kg in five layers of 1.25 mL |

The kernel holds a sharp step until it has split the layers beside it (§6, Stage 47), and the layers bench's never
(its halves merge again: its Open, below). Linear between middles would have drawn that step 2 cm wide at once,
where a real one is about 2 mm after an hour.

## 2. A limited profile

Each band's colour is linear about its middle m, its slope at each wavelength minmod(Δ↑, Δ↓): Δ↑ = (r' − r)/(m' − m)
toward the band over it, Δ↓ toward the band under it (none where they differ in sign; van Leer's MUSCL). So:
- **its mean is its layer's**: a linear profile's mean over the band is its value at its middle, its own row;
- **no height is past both neighbours**;
- **a step stays a step**: beside a step the column has not resolved, the smaller difference (a thick uniform
  layer's, or none) wins, and the band is all but flat;
- **the column's ends are flat** (as no flux crosses a closed end), as are bands beside a boundary of liquids that do
  not mix, a tube's slugs and a split vessel's sides across the divider.

The table holds, for each band, a share α toward each neighbour: at a level z its neighbour's share is
α (z − m)/(m' − m). With one row a wavelength, α is the least squares fit of minmod's slopes to that neighbour's
difference over the wavelengths, within 0 to 1, drawn to a thousandth (so a column at rest keeps its pixels'
histories). Exact where one colour's amount varies (a salt's own gradient, the test below: a band's mean depth within
4e-5 of its own); where two colours vary differently it is the nearest such profile.

## 3. Where

- `lab/optics_scene.hpp`: `BAND_STRIDE` 6 (its set, bottom, top, middle, α under, α over), `MAX_BANDS` 64 (1 + 6 × 64
  in a row of 401; a column holds 32 layers, a tube 16 slugs). The per-pixel source's constants held to them
  (`optics_pixel_host.inc`).
- `src/optics_scene.cpp` `bands_of`: the middles as Stage 53's temperatures read them; the αs. A tube's slugs: α none.
- `shader/optics_pixel.glsl`: `band_in` returns a `Band` (its set, the neighbour's, its share); `Wet` carries one for
  each side of a split vessel (`a_on`, `b_on`); `band_read` mixes the two rows (an absorbance is linear in what
  absorbs). The pass and the truth: one source.
- `src/ui_flat.cpp`: a band whose colour runs on drawn in eight slices, each at its own blend.
- `src/optics_reference.cpp` O1: a middle within its band; each α within 0 to 1, toward a neighbour beyond its middle.

## 4. Tests

`native/tests/game/test_column_lab.cpp`:

| Case | What it holds |
|---|---|
| a graded column (eight layers, copper sulfate 0 to 1.4 mol/kg) | the ends' shares none, every other band's both over 0.5; each band's mean depth its own within 2 % (4e-5 measured); at each boundary ΔE 1.2 to 2.6 against 3.4 to 10 drawn stepped (the same scene, its shares none), the top's 31 against 37 (the top band flat); a band's middle its own colour; O2 |
| two layers | no share: a step |
| a step beside a gradient | the middle band runs on toward the step by 0.033 |
| oil over water | at a boundary of liquids that do not mix no share either way |

`native/tests/game/test_bent.cpp`: a tube's slugs at the new stride, each a step.

## 5. Gates

| Gate | Result |
|---|---|
| `make check LTC="column: on the screen*"` | 4 cases pass (`LAB_SHOTS=dir`: the graded beaker beside the stepped one, a picture) |
| `shader_budget` | written out smaller than before the stage: `step_pixel` 233,278 → 224,578, `relay_step` 35,516 → 34,280, `corner_step` 28,264 → 27,520; source lines 8,190 → 8,235, functions 355 → 354 (`tools/shader_budget.json` written) |
| `shader_compiles` | 14 passes compile, 10 smaller, the most by 4.82 % (`tools/pass_budget.json` written) |
| `make gate` | ok (core, ctest's fast tier, the extension, the Godot suite, goldens unchanged) |

The first build read each band's two rows at every place it was read (a split vessel's four): written out it grew
`step_pixel` by 2.5 % (233,278 → 239,000). The reading is now one loop over the four sets a place mixes, each by its
share (`liquid_read`), and one `band_in` for both sides of a split vessel (`liquid_place`): smaller than before.

## 6. Records

None move: the bands are the picture's (no digest, record or session reads them).

## 7. Open

- **Rays bent by an index gradient** (T-SEP-9's second half): a stratum is one medium of its mean index; a laser
  through a graded column goes straight, and a gradient shows no mirage. Their own stage.
- **The layers bench's step is never resolved.** Green over blue keeps four layers an hour on: the step's thicker
  neighbour splits in halves alike enough to merge again, so the step diffuses across 2 cm layers' middles (too slowly)
  and is drawn sharp. Water over blue resolves within minutes. A kernel matter (§6's split and merge).
- **A slanting ray reads one height**: a ray's chord takes the colour at the height its pixel looks (§20), as before.
