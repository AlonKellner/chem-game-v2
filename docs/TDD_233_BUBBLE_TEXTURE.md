# TDD 233: Bubbles as a moving texture, and the pass's animation phase (Stage 233)

T-LIQ-5 (R-LIQ-5, R-LIQ-8). GAME_SPEC §11 (Boiling's bubbles: Bubbles as a texture), §12.2 (item 4: An animated pixel),
§20 (`bubbles_drawn`). The track's plan: the user's decisions of 2026-12-03 (true size; animation a closed form of
simulated time and the state's values; smooth changes of state smooth on screen).

**No behaviour changes in the lab**: the bubbles are derived as before; `Bubbles` hands over two numbers more (a
bubble's rise and the bubbles a cubic metre, which it already worked out); no digest, record or session moves. The
picture changes where bubbles are: they are drawn as bubbles.

## 1. The design

### The phase
- The lab's simulated seconds at the frame's clock (Stage 208's `ahead`: what is in the air is drawn at it), wrapped at
  64 s: `OpticsScene::phase`, set by `Ui::Impl::compose`; `phase_moved` whether it changed since the frame before. A
  frame's setting, not the table's: no revision moves with it, no save, digest or record holds it. Negative (every
  scene not made by a screen): nothing is animated, every picture as before.
- The C API's `cg_optics.phase` and `phase_moved`; the Godot host's push constants (`Params::phase`, `phase_moved`, two
  of its three spare words), which each pass's `main` puts in the per-pixel source's `bubble_phase` and `bubble_moved`.

### The texture (`bubble_weight`, a closed form)
- A lattice fixed in the vessel: lanes 0.5 cm wide across it from its axis; on each, slots of birth time 1/128 s long
  (8192 a period), each with up to six bubbles.
- A slot's share P, its bubbles on average: the births of the floor under its lane, `n u` times its width times the
  line of sight's chord (n the bubbles a cubic cm where they are born, u their rise). Its j-th bubble, its hash h, is
  there where P passes `j + h`, its size `clamp((P - j - h) / (0.1 (j + h)), 0, 1)` times its radius: as a rate rises past
  where a bubble comes it grows from nothing over a tenth of that rate, and as it falls shrinks to nothing.
- Born at `t_b` (its slot plus a hashed part of it), a bubble is `u (t - t_b)` over its source, at a hashed place across
  its lane; its radius the source's: steam's `r0 (1 - z / end)^(p / 2)` (the extinction's profile, `(1 - z / end)^p`,
  at a constant count), a gas's `r0`; gone at its end.
- At its true size as a pixel of width σ sees it: `(3 r^2 / ρ^2)(1 - d^2 / ρ^2)^2` within `ρ^2 = r^2 + σ^2`, whose
  integral is `π r^2` whatever σ is.
- The weight: the bubbles' sum over its expectation, `Σ_j share_j π r(z)^2 / (lane u slot)`, the share's integral over
  the hash closed (a logarithm: `(-P^2/H - 2 P ln H + H) / 0.01` over the ramp); past six a slot, the rest spread evenly
  (in both). Its mean is one, so each source's extinction keeps the state's mean.
- Sources: the floor's steam (vec4 6 x..z, vec4 9), a reaction's gas (vec4 6 w, vec4 10), the plume about an electrode
  (vec4 8, vec4 10's w: its bubbles the gas's size and rise, the same departure in the same liquid). `BODY_VECS` 9 → 11.
  Their numbers to a thousandth (log), radii to a micrometre, rises to 0.01 mm/s: finer than the extinctions' 3 % (they
  enter no key, and a step in them moves no bubble by more than a hair).

### The animated pixel (GAME_SPEC §12.2 item 4)
- `path_of`'s haze (`bubbles_at`, the mean) is the key's: the key and the history are the mean scene's.
- The shading reads `bubbles_seen` (the weight at the phase): `haze_along` (a bent body's rays, its kept beam's
  recolouring), the refractor's own `k`, `white_at`, `shade_layer`'s and an unbent beam's or slot's haze (`haze_seen`).
- `animated(q)`: the phase moving and a layer's body holding bubbles. Such a pixel is never `done`; `step_pixel` reads
  its fixed estimate again (`redraw`) and keeps its history, no drift counted. With the phase standing it rests.
- An instrument reads the mean scene: `optics_point` (the spectrometer's probe), `optics_point_truth` (its sample) and
  `optics_lwir_signal` (the thermal camera) take `Use(scene, mean)`. The truths a test holds the pass to draw at the
  scene's phase, as the frames do.

## 2. What was found on the way

- **An ease by a fixed share of the slot** (a bubble grown over 0.1 of P past its hash) left the last bubbles of a
  falling rate tiny and, the mean held, as dark as whole ones; eased by a share of what the j-th bubble holds
  (`P - j`), a bubble came whole as the rate passed j (a step of 0.2 % in the rate moved a pixel's haze by 0.82). Eased
  by a share of the rate it comes at, no step moves anything more than 1.3 times the median step.
- **The hash**: a sum of the inputs mixed once left the lowest hashes (which say which bubbles a sparse source has)
  2 to 3 % too few: a sparse source's mean 0.972 over four million samples. Wellons' lowbias32, each input folded in
  after the last is mixed: within 1 %.

## 3. What was measured

| Check | Result |
|---|---|
| The weight's mean (`test_bubble_texture.cpp`), shares 0.026 to 10.3 a slot, steam at three heights | 0.991 to 1.002 (4 M samples for the sparsest, 400 k the rest) |
| A sparse source along a row | 238 of 4000 samples on a bubble (weight over 2), 3701 clear; the period closes |
| The sweeps (each step's most change of a point's haze, `1 - exp(-τ)`) | rate up 0.2 % a step: 0.034 (median 0.026); rate down 0.2 % a step to 1e-4 of itself: 0.028; size 0.0042 (0.0038); rise 0.034 (0.021); chord 0.033 (0.019); steam's end 0.0032 (0.00085) |
| A boiling beaker through the CPU's frames, the phase a frame at a time | no history started again after the first 16 frames; shown against the truth at its phase at most 0.16 apart (eye); L* across the liquid 88.3 to 93.7 (the mean scene's 88.9 to 89.8); the phase standing, the last frame spends 0 points |
| An instrument's sample | the same at any phase as in the mean scene |

## Open

- Glints: a bubble is a disc of haze (TDD_159's Open stands).
- Two vessels boiling alike show the same bubbles at the same places (the lattice is the vessel's own, by its axis; a
  body's index would move it when anything is added).
- Several gassing rods: the plume is the strongest rod's, the rest a gas through the liquid (Stage 159), as before.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 233.1 | The texture's closed form (`bubble_weight`), its tests (mean one, at size, the period, the sweeps) | done |
| 233.2 | The shading sites; the scene's bubbles drawn (`BODY_VECS` 11); `Bubbles`' rise and number | done |
| 233.3 | The phase: `OpticsScene`, the Ui, `cg_optics`, the GPU's push constants; the animated pixel; instruments the mean | done |
| 233.4 | Docs; the commit gate; the GPU against the truth (`make screenshots`), the pass's cost; the pre-land; the user's look | |
