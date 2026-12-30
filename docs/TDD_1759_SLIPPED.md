# TDD 1759: what turns slowly is not left behind (tear.7)

Flow's Stage 1739 (the let-go ease) starts a righting already moving: its test `tear.7` ("bottle turned back upright")
broke O50 in the first frames of the turn, up to 35.4 % of the pixels a move changed showing an earlier frame (the soft
start, without this stage). The Judge's order (2026-12-30): a stage of its own, after 1753's ask; tear.7 on Flow's quick
start (0405353478) with every frame under 20 %, and on the soft-start probe; O50 and the carried shares no worse in any
play; GPU: the whole play's mean at most 1 % dearer, the dearest of a turn's first frames at most 5 %; a test that fails
without the mend, CPU and GPU by the same rule.

## Why it lagged

A turned carry (Stage 1737) gives each pixel the state of the pixel nearest where its part was, from the pixel's own
centre each frame. Where the turn moves a place less than half a pixel a frame (near the pivot, or anywhere while the
turn is slow), that is the pixel's own state: its picture stays while the body turns, slipping by up to half a pixel a
frame for each frame it waits (O42: up to seven), until its tile's turn. A start that is already moving makes many such
frames at once.

## What changes

- `carry_at` (the shader, `optics_pixel.glsl`; the CPU host includes it) keeps `carry_slip`, the distance from where the
  pixel's part was to the middle of the pixel it takes (0 for any carry but a turned one).
- `carry_slipped(waited)`: `(waited + 1) · carry_slip ≥ CARRY_SLIP_MOST` (a quarter of a pixel), `waited` the runs since
  the state it takes was stepped (the GPU's stamp, `aux.w`; the CPU's `waited_` of the pixel it came from). Such a pixel
  is marked `CARRIED_BEHIND` (−6) by the carry and, at its step, is urgent with stride 1 (traced at once), as one
  behind its reshaped body is (Stage 1429).
- A slipped pixel takes no place in the urgent or moved counts (`before_it` 0 on the CPU, no `atomicAdd` on the GPU):
  counted, it pushed the urgent stride of the others to 8, and on the soft start one waited 8 frames (O42 fired).
- `OpticsFrames::slip(bool)` (on by default; `OpticsFrames::Frame::slip`): off, the corrupted trace the self-test holds.
  The GPU has no switch: it decides by the same `carry_slipped`.

## Measured

Threshold, on Flow's starts (remote, lab_tests "*bottle turned back upright*"):

| start | mend | frames over 20 % | worst |
|---|---|---|---|
| soft (probe-1759-ramp) | none | 3 (512 27.7 %, 513 35.4 %, 514 23.9 %) | 35.4 % |
| soft | half a pixel | 2 | 20.7 % |
| soft | a quarter | 0, but O42: one waited 8 frames | 16.8 % |
| soft | a quarter, uncounted | 0 (every shard passed) | 16.8 % |
| quick (0405353478) | a quarter, uncounted | 0 of 60 judged | under 20 % |

On main's own `poured.json` (local CPU, a quarter, uncounted; on / off), its first frames played faster to start it
moving:

| play | O50 broken | worst |
|---|---|---|
| upright far, as played | 5 / 8 | 30.5 / 34.5 % |
| upright far, first 5 frames at 4× | 1 / 4 | 26.8 / 31.5 % |
| upright far, first 2 at 8× | 3 / 5 | 23.1 / 27.2 % |
| tilt far, as played | 0 / 0 | 5.3 / 10.2 % |
| tilt far, first 4 at 4× | 0 / 0 | 4.1 / 8.3 % |

What remains on main's righting is not the slip: in its first frames the bottle turns by a sine of 1e-5 to 1e-3 a frame
(its lagging pixels moved under 0.25 px, most under 0.03), and about half the lagging pixels lie outside the bottle's
rectangle (the stream, a fresh carry). That is the liquid changing inside the glass and the stream, which no geometric
mend reaches; main holds those frames to its own shares (Stage 1737's records). Frame 508 of the 4× start (26.8 %) is
named here as that lag, out of this stage (the Judge's word).

A turn alone (a beaker of still water turned from rest, no lab) was tried within the half hour the Judge gave it, and
left: composed afresh each frame it holds no lie of the scene before, so nothing is carried (with and without the mend
alike, 4 to 7 of 39 frames broken), and each run takes 16 min on this machine.

## Tests

- `tear: a bottle turned from rest at once, ... (Stage 1759)` (test_tear.cpp): `poured.json`'s righting ("upright far")
  with its first five frames at four times the frame, rendered with the slip and without (`slip(false)`): fewer frames
  broken with (1 against 4: the self-test, it fails without the mend) and a lower worst; the tilt ("tilt far", first four
  at 4×): O50 holds in every judged frame with the slip, its worst lower than without. O42 holds on every frame.
- Flow's tear.7 is the binding limit: green on Flow's branch once this lands and is merged there.
