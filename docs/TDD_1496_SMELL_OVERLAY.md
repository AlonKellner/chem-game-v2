# TDD 1496: the smell overlay (Stage 1496; T-SMELL-8) — DRAFT, the plan

GAME_SPEC §12.5 (A mouth's gas at a point), §18 (SM-N1, SM-M1 to SM-M3, SM1); `docs/roadmap/SMELL.md` T-SMELL-8 and §9
(decisions 3, 4, 7, 9, 11, 12, 15, 16, 18, 19, 24, 32); R-SMELL-6. After T-SMELL-7 (Stage 1495, cursor mode, planned
in parallel: no TDD of it was in `.claude/worktrees/smell7` when this was written, so where the two meet is written as
an assumption and an open question, §8).

**State: a plan.** The failing tests are in `native/tests/game/test_smell_overlay.cpp`, which is **kept out of the build**
(`native/CMakeLists.txt` filters it out of `LAB_TEST_SOURCES` until the stage builds `lab/smell_overlay.hpp`; the stage
takes the filter out as its first commit).

## 1. Goal

Over the fully rendered picture, every smell on the screen, by the same mechanic as the cursor's: the bands as a field
over the bench, sharp at any zoom, their opacity from nothing to a half by the strength shown, and a neutral room left
exactly as the optical pass drew it. The Inbox's four lines for T-SMELL-8:

- the bands as a field over the picture;
- sharp at any zoom;
- opacity 0 to 0.5 with intensity;
- a neutral room untouched.

## 2. The user's decisions it follows (quoted; none re-asked)

- (4) "The user should easily tell the intensity and the pleasantness, and then have the rest of the visualization to
  help them to identify the smell characteristics and descriptors visually": **the intensity is the look's opacity.**
- (7) "a solution which will run efficiently and quickly on a consumer computer (potentially web with wasm) without
  taking too much compute": the table is looked up; nothing is learned in play.
- (9) **Mixtures are one blended look**, by the mixture's rule.
- (11) "the intensity is 0 and the opacity should be 0 as well, making the smell layer fully transparent, changing
  nothing about the lab visuals."
- (12) The strength shown is "like the frame brightness, normalized to the max value if it's above a standard room
  smell threshold"; (24) the standard room smell level **0.33**.
- (15) "in screen mode it's a scale of the colors correlated to the emojis": the pleasantness' slow tint over the field,
  the scale with its faces as the legend.
- (16) "shifting the bands in their two directions".
- (18) "it should support any zoom scale, and have anti-aliasing or something to make sure it's not pixelated. Perhaps
  signed distance fields is the correct solution here?"; of the two shown, "I like the second option, of bands growing
  with the zoom, sharp at every level". An edge one pixel wide by the field's own slope; under two pixels a band fades
  to its mean colour; the pattern held to the bench under a pan.
- (19) "smell animations should always fit the host time, and not be affected by the speedup or slowdown of the lab";
  the smell's layer is in no record's digest.
- (32) The concentration at a point is read, not derived (`lab/gas_share.hpp`); its reader "cheap on the overlay's
  coarse grid". **This plan reads that reader per pixel, in closed form, with no grid** (the user's rule of
  2026-12-23: profiles are few-parameter shapes, never sampled grids; §3).
- The standing rules: everything computable ahead is computed ahead; SM1 (nothing on the bench changes at once); a
  person-paced test for every screen feature; automated runs silent and unfocused.

## 3. What exists (read for this plan)

| What | Where |
|---|---|
| The smell at a point: `smell::point`, `of_air`, `intensity_of` (detection × Hill growth), 3-norm, weights by intensity^1.5 | `native/game/include/lab/smell.hpp:24-45`, `native/game/src/smell.cpp:12-19` |
| The plumes' reader: `gas_share::Emitter` (a mouth's few numbers), `share` (dispersal ∨ plume), `pool_share`, `fractions_at` | `native/game/include/lab/gas_share.hpp:24-55`, `native/game/src/gas_share.cpp:31-97` |
| The plume in closed form (Heskestad: two powers and a root at a height; `zeta_for_radius` a bisection, once a mouth) | `native/game/src/plume.cpp:69-117` |
| The screen's emitters, as the last frame placed them, and its pixels a metre | `native/game/src/ui_impl.hpp:1431-1434` (filled at `ui_compose.cpp:2166`) |
| A point of the screen read: `Ui::gases_at`, `Ui::smell_at` (screen px → m by `gas_px_m`) | `native/game/include/lab/ui.hpp:646-651`, `native/game/src/ui.cpp:2382-2412` |
| The table: 16 numbers a look, threshold, pleasantness | `native/game/include/lab/smells.hpp` (`SMELL_NUMBERS`), `data/smell/table.json` (`numbers`) |
| The bands as a shader, mode 2 "a field of two plumes": a field cut at a level, its edge `1.5 × slope` px wide by `dFdx/dFdy`, too thin → the mean (`k[8]`), the zoom as `u_unit`, the mixture blended per pixel, opacity `min(u_gain × strong, u_alpha)` | `tools/smell/viz/bands.glsl:84-108` (`field_raw`), `:129-139` (`plumes`), `:141-181` (`main`) |
| The view: a layout point `l` at `l × scale + offset`; zoom 1x to 16x | `native/game/include/lab/view.hpp:20-34`, `ui.hpp:122-133` |
| The host's picture: the optical pass's image (`shown_` → `seen_`, a TextureRect under the draw list's `above` part) | `native/hosts/godot/chem_lab.cpp:793-800`, `:831`, `:2164-2174` |
| A post-pass over the finished picture, its numbers from the C API: the eye's glare (`GLARE`, `cg_optics_glare_head`; with it off, `shown_` is copied to `seen_` bit for bit) | `native/hosts/godot/optics_compute.cpp:2670-2693`, `optics_compute.hpp:139`, `chem_api.h:449-473` |
| One GLSL text, compiled for the GPU by the host and as C++ (float64) by the lab for its reference and its tests | `native/game/shader/optics_pixel.glsl:1-13`, `native/game/src/optics_reference.cpp` |
| Sharp at any zoom elsewhere: the bodies are traced per pixel at the view (`ui.hpp:122-128`: "a closer view shows what is finer"); frost by its octave's cells, a doubling at a time (`optics_pixel.glsl:1389-1405`); the draw list's vector primitives (`chem_api.h:308-327`) | as named |
| Overlays today: an LCD's thermal overlay drawn into its display (`lab/thermal.hpp:84-93`); the draw list (flat, no alpha images, `chem_api.h:331-348`). **No canvas shader in the host** (`grep ShaderMaterial` finds none) | as named |

## 4. The design

### 4.1 The field: each mouth's few numbers, read per pixel

The field is what `Ui::gases_at` reads, at every pixel, in closed form:

    c_s(p) = clamp(room_s + Σ_e share_e(p) · excess_e,s + pool_e(p) · pool_excess_e,s, 0, 1)

for each smelled species `s`, `share_e` the larger of the dispersal (`Q / (Q + 4πKr) · e^{-r/L} · (1 - (r/4L)²)²`) and
the mean plume (Heskestad's slice at `ζ0 + along`: two powers and a root; a Gaussian across), `pool_e` one exponential.
**No grid, no texture of the field.** What is fixed for a frame is made once a frame on the CPU from
`Impl::gas_emitters` (the bisection for `ζ0`, the plume's constants at one metre, the draught's fade), so a mouth is a
**Mouth** of 20 floats (place, mouth and foot radii, Q, ζ0, the speed and A at one metre, growth, ratio, the floor, the
pool's centre, radius, depth and share, the room's K, L, the reach, the draught) and the pixel does only what moves with
the place. At most **8 mouths** and **4 smelled species** a frame (the 4 strongest at their own mouths; a fifth is said
in the overlay's legend as "and others", counted by `chem_tool smell`), so the head is under 1 KB.

Then the mixture per pixel, term for term `smell::point`: `i_s = intensity_of(c_s / threshold_s)`, weights `i_s^1.5`,
the look the weighted mean of the slots' 16 numbers, the pleasantness the intensity-weighted mean, `I = min(1, (Σ
i_s³)^{1/3})`. The same text as `gas_share.cpp` and `smell.cpp`; a parity test holds the pixel to `Ui::smell_at` at the
cursor (§6, test 7), so **the overlay at the cursor is the cursor's smell**.

### 4.2 Drawn per pixel, sharp at any zoom

The bands are `bands.glsl`'s `field_raw` (a field cut at a level, `k[8]` the cover), its knobs the pixel's blended look:

- **Held to the bench.** `p` (the look's units) = the bench point in metres / `UNIT_M`; on the screen a unit is
  `view.scale × UNIT_PX_AT_1X` pixels, so the bands grow with the zoom (decision 18's choice) and do not swim under a
  pan. `UNIT_PX_AT_1X` from the review page's look over the bench (Stage 658), written in `data/smell/overlay.json` with
  the drift's speeds, the pulse's period and the fade's time (design values, `data/sources.json` "design").
- **An edge a pixel wide.** `m = smoothstep(clamp(0.5 + f / (1.5 · |∇f| + soft + after)))`: the edge's width is the
  field's own slope on the screen, at any zoom; where `|∇f| > 0.8` a pixel (a band under two pixels) the pattern fades
  to its mean (`k[8]`), so nothing shimmers far out. This is what a signed distance field gives, without a texture of
  one (decision 18).
- **The slope without derivatives.** A compute shader has no `dFdx`. Each invocation writes its `f` to its workgroup's
  shared memory; after a barrier it reads its right and lower neighbours (its left and upper at the group's edge), which
  is what `dFdx`/`dFdy` do over a 2×2 quad, at no second evaluation. The C++ reference makes the image's `f` first and
  differences it the same way, so the two agree at every pixel.

### 4.3 The opacity: nothing to a half by the strength shown

    shown(p) = I(p) / max(STANDARD = 0.33, G)          G = the eased strongest on the screen
    alpha(p) = 0.5 · clamp(shown(p), 0, 1) · layer     layer = the toggle's eased share, 0 to 1
    alpha'   = alpha · smoothstep(a0, 2 a0, alpha),    a0 = 1/510 (half an 8-bit step)

- **Under the standard level** a faint room shows faintly (`0.5 · I / 0.33`); **over it** the strongest on the screen is
  a half and the rest in proportion ("normalized to the max value"), as the frame's brightness is.
- **G without a grid.** The strongest point of each mouth's field is at its mouth (the dispersal and the plume fall away
  from it; a pool at its centre): `G` is the largest of `I` at each mouth and pool centre, clipped to the screen, and at
  the screen's corner nearest each, a dozen evaluations a frame on the CPU. Eased by the host's seconds: up in
  `G_RISE_S` = 0.5 s, down in `G_FALL_S` = 3 s (design values, §11 of SMELL.md: "the gain's time constants are design
  values, set with the overlay"), so nothing jumps as a stronger smell comes into view (SM1).
- **The cut.** `alpha'` is nought below half an 8-bit step and reaches `alpha` by one step, smoothly (no jump); a pixel
  far from every mouth is written as it was.
- **The tint and the motion** (decisions 15, 16, 19): `bands.glsl`'s tint at the pulse, the drift as `u_shift`, both by
  the screen's clock (the host's seconds handed in by `Ui::frame`), never the lab's; the scale and its two faces as the
  legend in the draw list, drawn only while the overlay shows.

### 4.4 A neutral room exactly untouched

With no smelled species in the room's air and none sent by any mouth (or no table: decision 29), the head says
`drawn = false` and **the host dispatches nothing**: `seen_` is the glare pass's output, bit for bit. Where something
smells, every pixel with `alpha' = 0` is not written (the shader returns before its `imageStore`). A new check, **SM-N2**
(the overlay's twin of SM-N1), counts the pixels changed against the picture under it; in a neutral room it must count
**zero**, with a self-test that one byte changed fires it.

### 4.5 Where it runs

A post-pass of the host, `SMELL`, after `GLARE`, over `seen_` in place (each pixel reads and writes only its own),
compiled from `native/game/shader/smell_overlay.glsl`: **the game's text, not the host's** (the host has no game logic):
the lab compiles the same text as C++ for `smell_overlay::draw` (the reference and the tests), as `optics_pixel.glsl` is.
Its numbers: `cg_ui_smell_overlay(ui, float *head, int32_t count)` (C API), filled by `Ui::smell_overlay(smells, head)`.
Under the draw list's `above` part, so panels and the cursor's card stay over it.

**The flat fallback** (no optical pass: OFF tier, a browser without compute): the same reference drawn on the CPU at a
quarter of the pixels into a draw-list image is neither sharp nor cheap; proposed instead: **nothing but the legend and
a note** ("the smell overlay needs the optical pass"), and the cursor's card as ever. Open (§8).

### 4.6 The toggle, and cursor mode

- A button on the view bar, `view:smell` (located by `Ui::locate`), and the key **S** (Shift+S taken? checked at build);
  in the semantic tree with its state ("smell overlay, on"). Off at every opening; the setting not saved (open, §8).
- Turned on or off, `layer` eases over `FADE_S` = 0.25 s of the host's seconds (SM1: no jump); turned back mid-fade it
  turns back from where it is.
- **Cursor mode is unchanged by it:** the card (T-SMELL-7) reads `Ui::smell_at` as ever and stands over the overlay;
  the two share the mixture (4.1), so what the card says is what the field shows under the cursor. Assumed: cursor
  mode is on while smelling at all; the overlay is a second, separate switch (not a three-way "off / cursor / overlay").

## 5. Cost (targets, written before any number)

Per pixel where something smells: 8 mouths × (a root, three exponentials, two powers) + 4 species × (two powers) +
the bands (`field_raw`: three 10-term waves, about 40 transcendentals) ≈ 110 transcendentals and 500 other operations;
2.07 Mpx at 1x ≈ 1 GFLOP-equivalent: **≈ 0.25 to 0.4 ms** on this Mac's GPU at full screen. To keep under the bound:
each mouth carries its reach's rectangle on the screen (where its share falls under `a0`'s worth, in closed form) and a
16×16 workgroup skips the mouths whose rectangle misses it; a workgroup where every pixel's `alpha'` is nought skips
the bands.

| Measure | Limit |
|---|---|
| `SMELL` pass, nothing smells | **0 ms** (no dispatch) |
| One open beaker, full screen at 1x and at 16x (`LAB_PASS_TIMES`, mean of 600 frames, no window of the user's open) | **≤ 0.30 ms** |
| 8 mouths, 4 species, full screen | **≤ 0.50 ms** (at 120 Hz, 6% of a frame) |
| The CPU's head a frame (`Ui::smell_overlay`) | **≤ 0.05 ms** |
| The head | ≤ 1 KB |

## 6. Tests (limits written now; `native/tests/game/test_smell_overlay.cpp`, kept out of the build until the stage)

1. **Untouched, counted exactly:** a bench with nothing odorous (water), and a bench with acetone and no table: the
   head not drawn, the reference over a random picture changes **0** pixels; SM-N2's self-test fires on one byte.
2. **Opacity bounds:** every pixel's alpha (from the picture drawn over black and over white) in [0, 0.5 + 1/255]; with
   the strongest over 0.33, the strongest pixel 0.5 ± 1/255; under it, `0.5 · I / 0.33` ± 1/255; never rising along a
   walk away from a single mouth (± 1/255).
3. **Sharp at 1x and 16x:** across a high-contrast look's bands, no edge spans more than **2** pixels between 10% and
   90% of its step, at 1x and at 16x; the bands' period at 16x is 16 times 1x's (± 5%); a look whose bands are under two
   pixels at 1x shows its mean (neighbouring pixels within 3/255) and a half-pixel pan moves no pixel by more than 4/255.
4. **Held to the bench:** a pan of 37 pixels shifts the overlay by 37 pixels (± 1/255), the host's time held.
5. **SM1 as a smell spreads:** an opened beaker of acetone over 10 s of the host's seconds at 60 frames a second, the
   composite over the beaker's 192×108 pixels: no pixel moves more than **8/255** in a frame; `G` steps by at most 0.02
   a frame.
6. **By the host's time:** the lab at 1x, at 60x and paused, the same host seconds: the drift and the pulse bit for bit
   the same, and moving while paused.
7. **The overlay at the cursor is the cursor's smell:** the pixel's intensity and look equal `Ui::smell_at(x, y, 0)`'s
   to 1e-4; each mouth's share equals `gas_share::share` to 1e-5 (float32's).
8. **Turned on and off at a person's pace:** the pointer brought to `view:smell` over 0.6 s with an overshoot, 1.5 s
   before the press; `layer` rises monotonically to one in `FADE_S` ± one frame, by at most 0.1 a frame; pressed again
   mid-fade it turns back with no larger step; the lab's digest unmoved by the toggle (decision 19).

## 7. Records

The smell's layer is in no record's digest; the optical pass's own picture is unchanged where nothing smells (test 1).
A bench whose air smells (any open solvent) changes its screenshots with the overlay **on** only; it is off at opening,
so no screenshot moves. Expected: no record moves.

## 8. Open questions (for the stage's start; none of the user's decisions is reopened)

1. **The flat fallback** (SMELL.md §8 names one): nothing but the legend and a note (proposed), or a CPU draw at a
   quarter of the pixels (not sharp: decision 18).
2. **Where the overlay and cursor mode meet** (T-SMELL-7's TDD, not yet written): two switches (proposed) or one
   three-way; whether the cursor's card hides while the overlay shows.
3. **The legend's place** (the scale and its faces) on the new screen: the screen session's to agree, as decision 31's
   card was.
4. **More than 4 smelled species or 8 mouths on the screen:** the strongest kept (proposed), the rest named in the
   legend; or a fifth slot at a cost.
5. **The window's own pixels:** the pass is 1920×1080 logical (`pass_scale_` 1); on a 4K window "a pixel wide" is the
   pass's pixel, two of the window's. Whether the overlay alone should run at the window's pixels.
6. **The room's own air smells everywhere** once a solvent has evaporated into it: the whole screen faintly tinted,
   true to the nose (decision 3). Proposed as is; the cut (4.3) leaves it untouched only below half an 8-bit step.
7. **The setting kept between openings** (off at every opening, proposed) and its key.
