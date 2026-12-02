# TDD 136: The optical pass's cost on the GPU, and its first compile (Stage 136)

## The request

The user's choice after Stage 133 (2026-12-02, "Pass cost and compile"): Stages 109 and 133 made the pass's frame
3 to 6 ms dearer while things move (`make pass-cost`, windowed, against Stage 109's: carried 12.79 ms from 8.32, poured
13.72 from 10.65, at rest 13.17 from 10.21, stirred 22.63 from 16.33), and its first compile on Metal took minutes
(`make pass-cost` and `make screenshots` windowed to 600 s at Stage 133). Win them back, keeping every picture the
same: the pass is held to the truth as before (O4, O9, O27 and the optics tests unchanged).

Peers: stage-89-98's Stage 132 is the simulation's speed only (nothing in the pass); its Stage 134 (benches 56 x 30
at half scale) lands first and moves every pass cost: the baselines below are taken again after it.

## What the first compile costs (measured, LAB_COMPILE_TIMES and LAB_COMPILE_COLD)

The host (`native/hosts/godot/optics_compute.cpp`) compiles the one per-pixel source eight times, a pass each. With
`LAB_COMPILE_TIMES` it prints each pass's time to SPIR-V, the device's shader, and the pipeline, and its SPIR-V's
size; `LAB_COMPILE_COLD=n` puts a test no invocation passes into each `main`, so the device's cache has not the
source (nothing shared is cleared). Main at 26e5fe126 (after Stage 133), an M3 Pro, Metal:

| Pass | SPIR-V | The pipeline, cold | Warm |
|---|---|---|---|
| the screen | 529 KB | 7.0 s | 0.1 s |
| the beams | 674 KB | 125.3 s | 0.4 s |
| the corners | 421 KB | 1.7 s | 0.1 s |
| a view's change, the meter, the exposure | 105, 29, 11 KB | 0.4 s | 0 |
| the beams, with groups | 771 KB | 230.3 s | 0.5 s |
| the corners, with groups | 518 KB | 4.5 s | 0.1 s |

Metal's compile is the pipeline's, and it grows far faster than the source: the corners' pass, one call of the ray's
walk (`ray_met`), 1.7 s; the beams' pass, the walk called in five places (the beam's nodes, the ray half way between
them, a correction's, where a beam's way changes, a sensor's point) and the beam's own reading, 125 s. The GPU's
compiler writes every call out where it is made: each call of `ray_met` is a whole walk, its tracers and its legs.

## The design

- **One call of the walk where there were several**: calls in one loop share one call (the place and the wavelength
  chosen first, the result read after).
- **Then the frame's cost**, measured pass by pass.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 136.1 | The compile measured pass by pass (`LAB_COMPILE_TIMES`, `LAB_COMPILE_COLD`) | done |
| 136.2 | The beam's half-way ray traced by its nodes' call | done |
| 136.3 | The beams' pass's other calls of the walk (`lit`; one reading of a beam) | done |
| 136.4 | The frame's cost, pass by pass, after Stage 134 | measured: only stirring above the pass with no reflections (Open) |

## Found so far

- **The half-way ray by its nodes' call** (6ab6458): one copy of the walk fewer in the beams' passes; on a quiet
  machine, back to back, the beams 102.7 s and with groups 190.4 s (from 125.3 and 230.3 under the first measure's
  load; the pictures and every optics test unchanged).
- **One call of the pixel's reading for the estimate and the batch, withdrawn** (9d5c73c, reverted): `step_pixel`'s
  two calls of `beam_means` (the estimate where what it looks through changed; the frame's batch) as two phases round
  one call: the beams 155.7 s and with groups 266.6 s, against 102.7 and 190.4 back to back. Two calls whose
  arguments are constants (`fixed_too`, `rays`) are cut down by the compiler each to what they do; one call with them
  as variables keeps every path. What a call costs Metal is the paths it keeps, not the times it is written out.
  Measures taken under another session's gates (a load of 40 on 12 cores) were half again as long: a compile is
  measured on a quiet machine (`build/compare_compile.sh`, waiting for a load under 5), two versions back to back.

- **Whether a ray's light is asked** (`ray_met`'s `lit`; a1a…): a beam's corner and half-way rays, the corners' pass
  and the search for where a way changes walk no reflections (the last two as constants): the beams 114.8 s and with
  groups 171.8 s, against 116.6 and 206.4 back to back (both under a load near 40; the frames' cost the same).
- **One reading of a beam, kept or traced** (`beam_means`: its kept beams read by the tracing's loop, so the
  corrections' walk, which `beam_read` holds, is written out once where twice): on a quiet machine, back to back, the
  beams 50.4 s and with groups 93.2 s, against 108.8 and 216.9; the whole first compile about 2.5 minutes, from about
  6. The frames' cost the same (after Stage 134's benches at half scale: settled 7.20 ms, carried 7.11, stirred 20.73).

- **Where a frame's cost now is** (after Stage 134's benches at half scale; windowed, back to back): with every
  reflection walked, settled 7.08 ms, carried 7.20, poured 10.13, at rest 10.39, stirred 21.37, fast 10.83, infrared
  9.25; with no reflection walked at all, settled 7.08, carried 7.13, poured 10.18, at rest 10.19, stirred 12.36, fast
  10.90, infrared 9.22. Only stirring costs more: the first surface's mirror about 1 ms of it (13.36 with that alone),
  the later branch about 8, and of those about 7.5 the corrections' (13.40 with no correction walking its branch).
  While a vortex turns, a stirred liquid's pixels take their corrections at every frame, each walking its drawn branch:
  traced again from inside the swirling liquid, then walked.
- **Tried and withdrawn** (not committed): the beam's middle ray walking its branch at its first and last nodes only,
  the two between read between them (stirred 20.87 ms: the beam's own branches were not the cost); and a correction
  walking its branch a quarter of the time, its mirror's light standing for the branch's otherwise (unbiased, exact in a
  room of one radiance): 16 of the optics tests that hold a pixel to the truth in a set number of frames failed (the
  demo's flask b* 1.93 from its truth, against 1; a held vessel's 214 pixels a mean of 1.60 on the eye metric, against
  1.5): four times the branch's noise is more than those frames average away.

- **O4 on the GPU** (`make screenshots`, after Stage 134: its play now runs to its end): visible pixels per picture
  1_set_up 0, 2_decomposing 0, 3_pour_panel 8, 6_monitor_editor 3, 4_boiling 4, 4_infrared 1, 5_crystals 4,
  10_notices 4, 13_debug 4, 14_held 6, 7_chosen 1, the rest 0 (the worst 14, the infrared flame's foot Stage 134 found):
  within O4's open range, as Stage 134's half scale left it.

## Open

- **Stirring**: 21.4 ms a frame where the pass with no reflections takes 12.4: a stirred liquid's corrections walk
  their drawn branches at every frame. Walking a correction's branch less often costs the pictures their settling (above);
  what is left is to make the branch's walk itself cheaper (traced again from inside a vortex), or to accept it. The user
  accepted the cost for now at the sign-off (2026-12-02).
