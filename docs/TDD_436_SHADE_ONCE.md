# TDD 436: the shading and the beam's reads written out once (Stage 436)

The user, 2026-12-12: "perhaps there are ways to improved the shader compile times significantly". After TDD 435 §6
(what was left: BEAMS_GROUPS, then SCREEN and RELAY).

GAME_SPEC §12.3. **In short:** no behaviour of the lab changes, so every digest, record and session stays as it was.
Four more functions of the per-pixel source call what they call from one place, as Stage 435's did. Every pass is
smaller, the screen's pass by a quarter, and every pass compiles cold a sixth sooner.

## 1. What was found (`tools/pass_compile.py --table`, `--callers`, on 435's source)

Metal writes out a function at each place it is called (TDD 435 §1). After 435:

- **SCREEN:** `bubbles_seen` (the bubbles a place shows) was written out 78 times, 30 % of the pass with what it
  calls. `shade_by` (a pixel's layers at a wavelength) called `shade_layer` four times, once a layer; `shade_layer`
  read `white_at` (the bubbles' share of a haze) from two places, one of which runs for a layer; `white_at` and
  `haze_seen` call `bubbles_seen`, and `bubbles_seen` called `bubbles_at` from two places.
- **BEAMS_GROUPS:** `beam_means` read a beam by two calls of `beam_read`: the batch's bands, then the fixed estimate
  (`fan_quad`, its walls between `walls_begin` and `walls_end`). So `beam_read`, and `beam_shade`, the walls and the
  bubbles under it, were written out twice (and `beam_band_by` four times): a quarter of the pass.

## 2. The design

- **`bubbles_seen`:** a forced body's and a frame's with no phase read by one call of `bubbles_at`.
- **`shade_layer`:** its haze as drawn (`haze_seen`, for every layer but the refractor's own) and then what its haze
  turns back (`white_at`), each read once, before the refractor's own and the rest part. In the order they were read
  before: `bubbles_seen` keeps a memo of the last four places asked and, when tapped, a running sum of the places it
  is asked (`tap_note`), so the calls are kept as many and in the same order (a call saved would move a tap's mean).
- **`shade_by`:** the four layers by one call of `shade_layer` in a loop.
- **`beam_means`:** the batch's bands and the fixed estimate by one call of `beam_read` in a loop of two, each turn's
  arguments and what is done before and after it as before (`correction_beam` and the corrections' rows for the
  batch; `fan_quad` and the walls' record for the fixed estimate).

## 3. What was measured

### The passes' size (`tools/pass_budget.json`, written out)

| Pass | Stage 435 | Stage 436 |
|---|---|---|
| BEAMS | 389,142 | 291,985 (−25 %) |
| BEAMS_GROUPS | 444,657 | 347,500 (−22 %) |
| BEAMS_LEAN, BEAMS_GROUPS_LEAN | 208,198 / 208,202 | 133,953 / 133,957 (−36 %) |
| SCREEN | 506,599 | 375,839 (−26 %) |
| RELAY | 328,057 | 291,539 (−11 %) |
| The corners', the corrections', FINISH | | −2 to −4 % |
| All fourteen | 3,082,609 | 2,549,823 (−17 %) |

### The cold compile on the M3 Pro (`make compile-cost BASE=stage-435`, twice)

Each run waited for a load under 8 (other sessions' builds); this tree's source first, then 435's.

| Pass | Stage 435 (two runs) | Stage 436 (two runs) |
|---|---|---|
| BEAMS_GROUPS | 54.0, 47.2 s | 38.7, 35.4 s |
| BEAMS | 36.5, 33.0 s | 24.8, 23.5 s |
| SCREEN | 32.3, 32.1 s | 25.7, 24.6 s |
| RELAY | 28.6, 25.5 s | 26.2, 23.3 s |
| CORRECT_GROUPS, CORRECT | 32.7, 27.4 s | 28.3, 24.8 s |
| The other eight | 32.0, 28.9 s | 24.7, 24.0 s |
| **Summed** | **216, 194 s** | **168, 156 s** |
| **All, on the clock** | **63, 57 s** | **52, 48 s** |

- **Every pass is ready a sixth sooner** (57 to 63 → 48 to 52 s on the clock), and the summed seconds a fifth fewer.
- **The screen's pass, the one that draws the bench first** (flat, until the rays' passes are ready: Stage 349), in
  25 s, not 32.
- Against main before Stage 435 (TDD 435 §3: 103 to 110 s on the clock), every pass is ready in under half the time.

### The CPU's frames (`make pass-ab BASE=stage-435 WHOLE=1`)

- In double precision, the same bits at every mark: 228 marks of 13 plays (both commits of the stage).
- In single precision, bench's infrared mark moves (10 to 29 pixels, the worst 1.26 to 1.59 on the eye metric, none
  visible), as it does from run to run (TDD 430 §3, TDD 431); every other mark is the same bits.
- The CPU's work: 0.97 to 1.00 of 435's (the viewer's and the thermal play's 3 and 2 % less: a pixel with fewer than
  four layers no longer calls `shade_layer` for the rest).

### On the GPU

- **The frame's cost** (`make pass-times BASE=stage-435`, the cost play, three turns about): every mark's passes as
  435's, the turns' ranges overlapping (settled 5.42 → 5.63 ms, pour 16.60 → 16.68, rest 57.91 → 56.15, stir 22.06 →
  22.01, infrared 3.95 → 3.97); `restart`'s 14 frames vary by turn (9.5 to 29 ms).
- **The pictures** (`make screenshots`, O4): the same as main's at every shot, its standing visible pixels within one
  (§6).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 436.1 | `bubbles_seen`, `shade_layer`, `shade_by`: one call site each; the budgets | built |
| 436.2 | `beam_means`: one call of `beam_read`; the budgets | built |
| 436.3 | Measured: the passes' size, the cold compile, the CPU's frames; main merged (434) | built |
| 436.4 | The user's look (2026-12-12: "Approved, land and proceed") | done |

## 5. Tests

- ctest `shader_compiles` and `shader_budget`: the budgets written again (§3).
- The CPU's frames are the same bits as 435's in double precision (`make pass-ab`).

## 6. Open

- **What is left is spread out.** In BEAMS_GROUPS no function with what it calls is over 15 %: `layer_at` (15 copies),
  `inside_medium` (41), `bubbles_seen` (28), each about 14 %. `slot_does` reads the bubbles by three calls (`haze_along`
  or `haze_seen`, and `white_at`, through `haze_colour`); folding them would move the tap's sums (§2), unless the two
  haze functions become one.
- **Main's `make screenshots` fails O4** at nine shots (1 to 6 visible pixels), as it has since Stage 290 (TDD 294:
  "O4 fails as on main, the same shots"; FPS, 12-12: not a regression); TDD 435 §6 said it was not known. What would
  make it a check again: each shot's standing visible pixels recorded, the screenshots failing only on one more (the
  lean-pass plan's "O4 with a record", unbuilt).
