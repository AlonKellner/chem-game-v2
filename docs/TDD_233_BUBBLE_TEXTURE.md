# TDD 233: Bubbles as a moving texture, and the pass's animation phase (Stage 233)

T-LIQ-5 (R-LIQ-5, R-LIQ-8). GAME_SPEC §11 (Boiling's bubbles: Bubbles as a texture), §12.2 (item 4: Bubbles cached as
two colours), §20 (`bubbles_drawn`). The track's plan: the user's decisions of 2026-12-03 (true size; animation a closed
form of simulated time and the state's values; smooth changes of state smooth on screen); and of 2026-12-06 (the
bubbles cached as a straight line between two colours, the user's design; bubbles spread through the vessel's volume).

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
  chord through the vessel's round section at the bubble's own place across, `2 sqrt(R^2 - x^2)` (n the bubbles a cubic
  cm where they are born, u their rise; the plume's section its column's). So the bubbles fill the volume: more seen
  through the middle than the sides, and a bubble is the same from every pixel and every ray that asks of its place,
  whatever stretch of the line of sight it asks for (the chord the caller passes is read only with no section: the
  exported weight's tests). Its j-th bubble, its hash h, is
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

### Bubbles cached as two colours (GAME_SPEC §12.2 item 4; the user's design, 2026-12-06)
- **Why it is exact**: the light is affine in a layer's haze at every step of its way to the eye (`seen = a seen + b`
  for whatever lies in front, `a` and `b` fixed while nothing moves: a coloured liquid, a lens, a wall, the long-wave
  emission alike), and colour from spectrum is a sum. With the haze grey (bubbles' extinction is geometric; their
  scatter row fixed), a pixel's light, per band and so in linear sRGB, is a straight line in
  `X = exp(-(drawn - mean) chord)`, the extra light its bubbly layer lets through: 1 in the mean scene, `exp(mean chord)`
  with none.
- **Stepped in the mean**: every pass steps, keys and settles a pixel in the mean scene (`bubble_phase` -1 while
  stepping; the corners too). As its fixed estimate is read, `bubbles_seen` notes the bubbly body its light passes and
  where (`tap_on`: the points, their spread, the chords); a second pass of the same loop reads the estimate once more
  with that body's bubbles forced to none (`force_body`, `force_w` 0; its kept beams recoloured, nothing traced, the
  beams' flags left as the first read set them). Both reads are the one `beam_means` call site: each site is a whole
  copy of the beam's tracing on the GPU (Stage 136).
- **Its state** (`PixelState`, two vec4s more; the GPU's images at bindings 10 and 12): `anim`, the estimate with none
  less the mean's, and the body plus one; `tap`, where it reads them (x, y), the texture's blur there (the pixel's width
  in cm times `sqrt(1 + the points' spread)`), the chord.
- **Shown** (`shown`, at `display_phase`, the frame's): `bubbles_shown` adds `anim (X - 1) / (exp(mean chord) - 1)`,
  X from one lookup of the texture at the tap (`exp_less_one` near nought). The thermal view's palette and the exposure
  come after. On the GPU a settled pixel with bubbles is shown again by the screen's pass while the phase moves (its
  state read, nothing stepped).
- **One place a body**: a vessel's own bubbles (the pixel's refractor's) are read at the pixel, whatever ray asks
  (`bubble_place`, `bubbles_for`: `beam_shade` and `slot_does` read them at the ray's meeting point before); a body
  seen through another, where the ray meets it.
- Two bubbly bodies on one pixel's light: no line holds both; it is drawn in the mean (`tap_many`).
- An instrument reads the mean scene: `optics_point` (the spectrometer's probe), `optics_point_truth` (its sample) and
  `optics_lwir_signal` (the thermal camera) take `Use(scene, mean)`; the meter reads the history (the mean). The truths a
  test holds the pass to draw at the scene's phase.

## 2. What was found on the way

- **An ease by a fixed share of the slot** (a bubble grown over 0.1 of P past its hash) left the last bubbles of a
  falling rate tiny and, the mean held, as dark as whole ones; eased by a share of what the j-th bubble holds
  (`P - j`), a bubble came whole as the rate passed j (a step of 0.2 % in the rate moved a pixel's haze by 0.82). Eased
  by a share of the rate it comes at, no step moves anything more than 1.3 times the median step.
- **The hash**: a sum of the inputs mixed once left the lowest hashes (which say which bubbles a sparse source has)
  2 to 3 % too few: a sparse source's mean 0.972 over four million samples. Wellons' lowbias32, each input folded in
  after the last is mixed: within 1 %. Three numbers of four mixes a bubble, then a slot's number mixed once and a
  bubble's two from it (its hash; its birth and place, the two halves of one more): the same means.
- **The first design drew a pixel again each frame** (an animated pixel: never `done`, its fixed estimate read again at
  the phase). On the GPU the boiling frame cost 22 ms against 6.7 still; its cost was the weight asked at every band,
  ray part and kept beam's landing point (one lookup kept missed nearly always), and a restart's never settling.
- **A tap mixing places**: a pixel read by its own rays read its vessel's bubbles at its own place (`shaded`) and at
  each bent ray's meeting point (`beam_shade`, inside the liquid, drawn toward the axis): one tap at their mean, blurred
  by their spread (3.8 px), smeared its bubbles: 6.8 from the truth. Read at the pixel, 0.095.
- **A count by the asker's chord**: the bubbles a slot holds followed the chord passed, and a refracting body asks by
  its layer's depth, its rays' longest chord and each part's: three textures at one place. By the section's chord at
  each bubble's own place, one.
- **Kept beams held to the bit (O12, the long tier's `kept.*`; CI's pre-land found it)**. Three things made a pixel's
  beams kept not those traced afresh, or its picture not the one with none kept:
  - the checks' own trace (`kept_fresh`, `walls_fresh`) ran at the frame's phase, the step in the mean: they now trace as
    the step does (`bubble_phase` -1, `bubbles_for`);
  - a beam keeps light as well as geometry (a mirror's, a branch's from beyond), and the second read, traced afresh
    where nothing was kept, kept it with none of the body's bubbles, where a kept beam had the mean's: a trace is now
    unforced (`force_body` -1 about `beam_trace`), the forcing a reading's alone;
  - a trace noted where its light met bubbles, a kept beam's reading did not: the tap is off about a trace.
  And `haze_seen` returns the layer's haze itself where the bubbles add nothing (`1 - (1 - h)` is not `h` to the bit).
- **The shader's budget (Stage 242's `shader_budget`, met at main's merge)**: the drawn bubbles took `step_pixel` written
  out from 1,071,844 lines to 1,369,869 (+28 %): `bubbles_seen` is written out at its 640 shading sites, each with three
  calls of `bubble_weight` (its three sources). One call in a loop over the sources (the same arithmetic, the tests' numbers
  to the last digit): 1,245,709 (+16 %). Raised in `tools/shader_budget.json` (`--write`): code lines 6540 → 6910,
  functions 264 → 279, per-thread globals 31 → 50, `bubbles_at`'s calls 4 → 5, `corner_step` 34,426 → 39,316,
  `relay_step` 39,964 → 50,232. What is left is the drawn branch at each shading site: the CPU's truth draws there; the
  GPU's step never does (its phase is the mean's; `bubbles_shown` alone draws), but the count takes every branch. The
  frame's cost did not move (6.9 ms boiling). Main's Stage 248 merged after the sign-off: its own +32 lines, one
  per-thread global and +32 of `step_pixel` written out, written at the merge (7015, 55, 354,223).
- **"pipeline is null" while the beams compile (the user's run)**: with no rectangle on the screen, the lean phase bound
  the full beams' pipeline before it was made (Stage 201's, main's too): Godot's error each frame for the minutes the
  beams take to compile. Bound now only once built. The compile itself, cold, main (Stage 221 landed) against 233 merged
  with it, back to back (`LAB_COMPILE_COLD`, `LAB_COMPILE_TIMES`): the beams 180 s and 201 s, with groups 244 s and
  251 s, all thirteen passes 282 s and 303 s (+8 %). The minutes are main's; 233's share is a twelfth.
- **The bubbles followed the clock's speed (the user's look, 2026-12-06)**: slowed, they thinned; sped up, more came;
  paused, the speed's slider still changed them. A rate read from the last step's flows (a floor's heat, a reaction's
  gas) was divided by `step_seconds()`, the length the simulation is set to, which the lab sets back after each step
  it guides (`guided_step`); the screen runs a frame's steps no longer than the speed's share of 1/60 s, so at 0.1x a
  step of 1/600 s was read over 1/60 s (a tenth of the boil), at 10x a step of 1/6 s over 1/60 s (ten times it), and
  a `wait` of 5 s, its steps stretched by the guide, read 572 bubbles a cubic cm against the 65 its boil makes. Since
  Stage 45 (the haze) and 53 (the floor's heat); the haze's steps hid it. The flows now carry the seconds of the step
  that made them (`StepFlows::seconds`; saved as `flows_seconds`, not digested: within the `flows` object every part is
  digested and required, which moved every digest and refused older saves) and the readings from them divide by
  those (`Simulation::flows_seconds()`): the bubbles (`bubbles_into`: the picture, the cell's report's facts) and the
  cell's report's flows. Every digest and session as it was. Held by `test_bubbles.cpp` ("a clock's speed changes
  none"): paused at 1/100, 1/8 and 1 of the step, the same bubbles to the bit; loaded from a save, the same; a boil
  stepped at 1/480 s makes 65.380 a cubic cm against 65.379 at the guide's steps (before: 571.9). Two that act on the
  simulation read the same way and are left as they were (Open): they are behaviour.

## 3. What was measured

| Check | Result |
|---|---|
| The weight's mean (`test_bubble_texture.cpp`), shares 0.026 to 10.3 a slot, steam at three heights | 0.991 to 1.002 (4 M samples for the sparsest, 400 k the rest) |
| A sparse source along a row | 238 of 4000 samples on a bubble (weight over 2), 3701 clear; the period closes |
| The sweeps (each step's most change of a point's haze, `1 - exp(-τ)`) | rate up 0.2 % a step: 0.034 (median 0.026); rate down 0.2 % a step to 1e-4 of itself: 0.028; size 0.0042 (0.0038); rise 0.034 (0.021); chord 0.033 (0.019); steam's end 0.0032 (0.00085) |
| A boiling beaker through the CPU's frames, the phase a frame at a time (two colours) | no history started again after the first 16 frames; the phase moving, the last frame spends 0 points; shown against the truth at its phase at most 0.17 apart (eye); L* across the liquid 88.3 to 93.9 (the mean scene's 88.9 to 89.8) |
| A round section 3 cm across (eight lattices, 800 k samples each place) | means 1.010, 0.995, 0.998 at 0, 1.5 and 2.4 cm out; samples on a bubble at 2.4 cm 0.72 of the middle's (the chord 0.6 of it) |
| The beaker bending its own light (refraction on) | 0.095 from the truth at its phase (its mean scene's frames 0.089); L* spread 7.4 (the mean's 1.3) |
| A blue vessel (copper sulfate 0.5 M) held in front, no bending | 1.58 from the truth (the mean scene's frames 1.54: the frames' own settling); spread 7.3 (5.1) |
| The blue vessel in front, bending (a strong lens: a pixel's rays meet the beaker 47 px away) | 4.2 at worst (half `EYE_VISIBLE`); the pass at a frozen phase without its two colours 1.4 (Open) |
| The thermal view of the boiling beaker (the long-wave signal) | within 0.47 % of the truth's at the phase; the palette after |
| An instrument's sample | the same at any phase as in the mean scene |
| The pass's cost on the GPU (`make pass-cost PLAY=data/plays/boiling.json`, windowed, ms a frame: near the boil / boiling / the 10 frames after a restart) | bubbles still (`LAB_BUBBLES_STILL=1`): 6.6 / 6.7 / 13.9. Drawn, the first texture: 17.2 / 22.4 / 43.0. Four lookups kept and two mixes a bubble (where twelve): 16.4 / 18.0 / 43.8. Drawn again each frame but the weight one everywhere: 6.9 / 6.9 / 43.4. So the settled frame's cost was the weight's evaluations (a pixel's every band, ray part and kept beam's landing point asks it), and the restart's the redraw (a fresh pixel's beams are traced again while its phase moves, so it never settles). **The two colours** (one call site, as landed): 6.70 / 6.86 / 30.3 (a first run with a second call site: 6.23 / 6.48 / 38.4). The settled boiling frame is the still one's; a frame whose pixels change content reads each pixel through bubbles twice (the second recolours its kept beams), so the 10 frames after a restart cost 30 against 13.9 (Open). After Stage 221's merge, main and 233 back to back: main 8.40 / 8.33 / 8.33 / 25.0 (cold, near, boiling, restart), 233 8.34 / 8.34 / 8.35 / 32.4 |
| The GPU's settled picture against the truth at its phase (`make screenshots`, O4) | as main's (5563de4b1) but two pixels: 4_boiling 2 visible (main 1, the same largest, 12 at (764, 527)), 6_monitor_editor 1 (main 0, largest 11 against 8); pour_panel 8, held 5, infrared 1, chosen 1 as on main. A phase drawn apart on the GPU and the CPU would put the bubbles' pixels apart by the hundred. **The two colours** (one call site, main 238 merged), two runs: 4_boiling 3 and 3 visible (its largest the same pixel, 11.4 apart, where the CPU's own frames in double are as far from the reference: settling), 6_monitor_editor 2 and 2, 5_crystals / 10_notices / 13_debug 1 (9 apart) then 0, the rest as on main; other stages' runs of main's pass range 1–5 for 4_boiling and 0–4 for 6_monitor_editor |

## Open

- **Bubbles seen through another vessel's lens**: a pixel's two colours are its fixed estimate's, read where its beams
  meet the beaker; its corrections (taken in the mean) and the truth read where its rays meet it over the lens's
  footprint. Up to 4.2 apart where a strong lens is held in front (the test's 46 px vessel of 30 mL). Exact would be the
  corrections' own line: each batch noting its taps and its estimate with none, the history keeping a second
  difference. Not built: under what an eye sees, and only through a lens in front.
- **A changed pixel through bubbles reads twice**: its estimate, then the same with none of its bubbles. The frames
  after a restart cost 30 ms against 13.9 in the boiling play (settled frames unchanged). Cheaper would be the second
  read a frame later (the pixel shown in the mean for that frame), or both colours from one walk of the kept beams
  (each landing point's haze factor kept beside its colour). Not built: a change frame, not the settled one.
- **Two rates in the simulation read over the wrong step (found with the bubbles' speed, above)**: a spirit burner's
  light (`released_w`, the last step's burning over the step being taken) and the air a vessel's mouth exchanges
  (`lab_vessels.cpp`, `walls::exchange_left`: the last step's outflow over the length set, 1/60 s, whatever the guide
  took). `flows_seconds()` is the fix for each; the mouth's moves the demo's digests from its command 8 (a behaviour
  change: the records judge it, the user approves). The user, 2026-12-06: both fixed in a later stage.
- **"timeout waiting for fence" during play (the user's run, 2026-12-06)**: Metal's driver waited seconds for a frame's
  GPU work, four times, during play (not at compiling or closing). Seen before only on passes far heavier than a frame
  (TDD 33) or a window not drawn on a loaded machine (TDD 96); 233's measured costs are frames of 7–32 ms. Not
  reproduced here; what was on the screen and the speed at the time would tell which frame it was.
- Two bubbly bodies on one pixel's light (a boiling beaker seen through another): drawn in the mean.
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
| 233.4 | The animated pixel's cost (22 ms boiling): the two colours in its place; bubbles through the volume; one place a body; the tests (a round section, bending, a coloured vessel in front, a lens, the long-wave) | done |
| 233.5 | Docs; the commit gate; the GPU against the truth (`make screenshots`), the pass's cost; the two reads one call site; main merged; the pre-land; the user's look (the bubbles' speed fixed on the way) | done: signed off by the user, 2026-12-06 |
