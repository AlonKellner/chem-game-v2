# Stage 1346: a flat flame reads flat

Stage 1296 left `test_flame.cpp`'s "no grain" checks known wrong: potassium 1.60 (limit 1.5) and sodium 4.54 (limit
4.5). The limits sat inside the screen pass's own per-pixel scatter: potassium read 1.35 to 2.06 as the load varied
(docs/TDD_1296_FLAMES_WALK.md §5). The inbox's q1347 A owed a follow-up: find where the scatter comes from in the
pass's per-pixel sampling, measure it, and fix it with one rule for every light. This stage does that. The limits are
the ones set at Stages 498 and 1222, and none is widened.

## 1. Where the scatter comes from (measured first)

The measurement uses `test_flame.cpp`'s scene at its last load: potassium 2e-6 mol and sodium 3.3e-8, each faded nine
steps. It runs on GitHub's runners, in double precision (the reference) and in single precision (the GPU's arithmetic,
`OpticsFrames(single)`). The source is in the evidence folder (`src/test_grain_measure.cpp`); it is not a gate.

**Which parts of a band scatter.** One pixel in the glow's middle has its batch's bands (16, cut where the glow spikes),
each read at 64 points across it. Each part's spread is weighted by its share of the light's energy:

| Flame | Cuts (nm) | Spread of one point a part: within one whole nm / the rest | Middle less mean: within a nm / the rest |
|---|---|---|---|
| K | 403-406, 577-582, 690-695, 765-771 (12 pairs) | 3.30 / 0.016 | 0.001 / -0.001 (of 20.4) |
| Na | 587-591 (3 pairs) | 112.6 / 0.026 | -0.03 / -0.01 (of 423) |

- Nearly all the scatter is in the parts within one whole nanometre, a flame line's own pieces (Stage 498 cuts each
  line at each of its whole nanometres). Each point there scatters 200 times (K) and 4,000 times (Na) as much as the
  rest of the band.
- The middle of such a part is its mean. Every row is straight between whole nanometres, so the fixed estimate, which
  reads middles, is already exact there.
- A batch reads every part at one offset. The rising and falling slopes of a line then cancel, except for the room
  light's fall across the two nanometres. What is left is 0.28 % (K) and 0.05 % (Na) of the pixel's light per batch.
  On the eye metric, at the flame's colour, that is a point's noise of 32 (K) and 130 (Na) in squared units.
- Each pixel's offset is its own (`seed` from its place, a golden-ratio step each frame). So when a pixel settles at
  128 points, its average keeps its own share of that noise: about 0.5 (K) and 1 (Na) on the eye metric. The most a
  pixel stands from its neighbours over the test's samples is three times that: 1.6 and 4.5.

**Not the cause:**
- Single and double precision agree to 0.03.
- The load held, rather than fading, gives the same noise: 1.09 (K) and 1.75 (Na) held, against 1.60 and 4.54 fading.
  Fading only adds the drift rule's restarts.
- The cut at 1/1000 of the eye (`MAX_CUTS`) cuts every line, as Stage 1296 found.

## 2. The rule (GAME_SPEC §12.2, item 2)

A part of a band that lies within one whole nanometre is read at its middle by every point, the moving ones as well as
the fixed estimate. "Within" is to a cut's own precision: `share_at`'s 22 halvings place a cut to a sixteenth of a
nanometre in the light's last entry. Every row is straight there, so the middle is the mean, and a point anywhere else
adds only scatter.

- `optics_pixel.glsl`: `straight_point(lo_nm, hi_nm, offset)` gives 0.5 for such a part and the moving offset
  otherwise. Both `batch` (the flat path) and `beam_read` (pixels read by their own rays) take their points through it.
- It applies to every light: a flame's lines, a liquid's narrow absorption line (cut at 1.5 widths each side, read at
  its middle where it lies within a nanometre), and any other part that narrow.
- Wider parts keep their moving points. A line in a part that spans a whole-nanometre knot (a merged run past the
  twelve pairs) is still settled by them, since its middle is not its mean.

## 3. Results (limits as set at Stages 498 and 1222)

| Check | Limit | Before | After |
|---|---|---|---|
| `test_flame.cpp` no grain, K | under 1.5 | 1.60 (warned) | 0.27 (CHECK) |
| `test_flame.cpp` no grain, Na | under 4.5 | 4.54 (warned) | 0.08 (CHECK) |
| same, beside the truth | under 4.0 | 0.84, 1.30 | passes |
| a point's noise (eye metric squared), K / Na | — | 32 / 130 | 2.0 / 0.009 |
| a pixel's history correction, most, of its estimate, K / Na | — | 1.2 % / 2.1 % | 0.32 % / 0.03 % |

Stage 1296's known-wrong marks are taken off: the WARN is a CHECK again.

**On the GPU** (this Mac's M3 Pro). The shots are `make pass-cost` of a free-lab play: the burner at 2x, a drop of
each salt in turn, the room lit. Before is main's pass and after is this branch's. They are in
`~/Library/Caches/chem-game-v2/evidence/stage-1346/`: `shots/`, `grain-crops.png`, `grain_look.py` and
`pixels_apart.py`. Flames by position:

| Flame | Pixels apart (of 63,600 about it) | Most apart | Its body's mean colour apart | Core grain, rms / most: before | after |
|---|---|---|---|---|---|
| 1 | 1 | 0.52 | 0.00 | 0.43 / 3.94 | 0.43 / 3.94 |
| 2 | 9,657 | 2.57 | 0.00 | 0.82 / 2.99 | 0.37 / 1.45 |
| 3 | 3,987 | 1.77 | 0.03 | 0.58 / 2.56 | 0.54 / 2.77 |
| 4 | 157 | 1.07 | 0.00 | 0.42 / 2.68 | 0.42 / 2.68 |
| 5 | 873 | 2.23 | 0.00 | 1.58 / 3.48 | 1.55 / 3.33 |
| 6 | 1,111 | 2.46 | 0.00 | 1.69 / 6.77 | 1.66 / 6.41 |
| 7 | 297 | 2.21 | 0.00 | 1.48 / 3.60 | 1.47 / 3.60 |
| 8 | 3 | 0.36 | 0.00 | 1.64 / 4.43 | 1.64 / 4.43 |

- **Means hold.** No flame's mean colour moves by more than 0.03 on the eye metric. The noise goes and the mean stays.
- **Grain.** The 2nd flame's core grain halves. In the others, what is left is the flame's own structure and the
  display's 8 bits (the plain flame, which has no lines, reads the same).
- **No banding.** Down each flame's middle column, from its body to its blue base, the most a pixel stands off the
  line through its neighbours is the same before and after (2.95 / 3.14 for the 2nd, the rest equal to 0.2). The crops
  show no step at the 1 nm pieces. The rule is spectral and the same in every pixel, so it cannot draw a band in
  space.

## 4. Cost and records

- **GPU frame** (the windowed run, vsync off, `--audio-driver Dummy`): the lit marks' median is 2.70 ms before and
  2.70 ms after; the mean is 4.15 before and 4.03 after. The rule adds one comparison a part, which does not show in
  the frame time.
- **Shader budgets**: `tools/pass_budget.json`, 35 instructions more in each pass that reads bands; `tools/shader_budget.json`, 4 lines of code, 1 function (`straight_point`), and 5 written out in `step_pixel`.
- **Records:** the CPU picture records (digests) of scenes with a flame's lines may move, since their settled pixels
  lose their noise. The branch's gate lists them, and any that moves within its resolution is made again and listed
  here.
- **SM1:** the change makes a pixel's points steadier, never less steady. The paced tests run in the gate.

## Tests

- `test_flame.cpp` "a metal's lines show no grain" (Stage 498): the grain limits are a CHECK again.
