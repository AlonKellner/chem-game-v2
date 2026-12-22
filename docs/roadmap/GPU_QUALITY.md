# The GPU quality knob: OFF to MAX

**Requirements:** R-GPU-1 to R-GPU-6 (see `REQUIREMENTS.md`).
**Status** (2026-12-21; the rows are `ROADMAP.md`'s):

| Stage | State |
|---|---|
| T-GPU-1, OFF | **Done: Stage 244** (§3.1); left of its design: the thermal camera's CPU picture |
| T-GPU-2, tiers at 1080p | **Partly: Stage 187 (the governor of the rays' budget, on the C API and the host), Stages 465 and 484 (five limits on a ray, lifted by level while the frame holds); left: the tiers LOW to ULTRA and their setting, one quality block, the LEAN variant, the first-launch calibration, O4 per tier** |
| T-GPU-3, render scale | **Open** (studied and not built in Stage 201; T-REN-ZOOM-7 is the same) |
| T-GPU-4, the re-key throttle | **Partly: Stages 171, 187, 201, 216, 221, 248, 253, 293, 303, 304, 434, 440, 445 (the steaming bath by the governor and a lean pass, not a throttle by tier); left: views seen close still over 8.33 ms (`docs/TDD_651_ZOOM_TRACK_CLOSED.md`)** |
| T-GPU-5, the CPU frame | **Partly: Stages 311, 312, 347, 377, 412, 422, 431, 502, 512, 559, 570, 577, 580, 586 (84 experiments at 119.5 frames a second on the mean, Stage 559); left: the experiments still short of it** |
| T-GPU-6, MAX calibrated | **Open** |

**Stage that wrote it:** 141 (2026-12-02).

The user, 2026-12-02:
> "I want a GPU "knob", which allows to reduce or increase the GPU rendering cost. It should go from "OFF" which
> means that the GPU does basically nothing and the rendered visuals are the inaccurate bare minimum or even visual
> placeholders. Elements like the spectral probe should still work, but be calculated on CPU and be efficient about
> it. From that it should have multiple steps, each with increasing costs, and the last one should basically render
> as much as possible with the framerate limitations on the strongest GPU a player will reasonably find. The default
> should be the quality which keeps up with the framerate on this machine (mac pro M3)."

This document has five parts:
1. What the optical pass spends today, including measurements taken for this document on the user's M3 Pro.
2. Which dials exist and which can become dials.
3. The tier ladder.
4. How the default is chosen and held.
5. How each tier is measured and accepted.

The hardware survey and the sources behind it are in §6.

## 1. Where the frame goes today

### 1.1 How a frame is made

These steps run in `ChemLab::_process`, `native/hosts/godot/chem_lab.cpp:263`:

1. **The CPU frame.** `cg_ui_frame` runs. Inside it, the lab steps for up to the step budget: 3 ms by default
   (`set_step_budget`, `LAB_STEP_BUDGET_MS`, `chem_lab.cpp:40,205`).
2. **The pass, queued.** If `compute_.ready()` (`chem_lab.cpp:317`), `optics_frame` is queued on the render thread.
   - That calls `cg_ui_optics`, then `Ui::optics()`, then `compose()` (`ui.cpp:469`, `ui_compose.cpp:738-748`).
   - `compose()` builds the scene on the CPU. It also calls `read_probes`, which runs the probes' and the thermal
     camera's CPU searches.
3. **The GPU dispatches** (`optics_compute.cpp:639-712`):
   - SCREEN over the whole screen;
   - then, per rectangle, CORNERS and then BEAMS (or the `_GROUPS` builds), with one barrier between them;
   - then METER;
   - then EXPOSE.

   Nothing is read back except the exposure.
4. **Settling.** A pixel stops asking when its content key is unchanged and it has at least 4 frames, 128 points and
   noise/TARGET² ≤ points (`optics_pixel.glsl:6565,6650-6657`).

### 1.2 Two couplings the knob must break (**Done: Stage 244**)

- **The probes depend on the GPU pass.** The probes and the thermal camera's readings are computed on the CPU, but
  only inside `compose()`, which runs only when the GPU pass does. With no RenderingDevice (`optics_compute.cpp:357`,
  "the optical pass is off") they stop. So does every vessel's drawing.
- **The instrument screens are GPU bodies.** The viewer's plot, the balance's display and the spectrophotometer's two
  displays are CPU `Picture`s handed to the pass as `Screen` bodies (`ui_compose.cpp:121-169`). They show only through
  the GPU.

### 1.3 Measured for this document (M3 Pro 18-core GPU, 2026-12-02)

**Method.**
- **The script.** `engines/godot/tools/play.gd`, copied with one change: the optics budget is set before the play
  starts (`ChemLab.set_optics_budget`, bound at `chem_lab.cpp:691`). A second dial is the beams' ray budget, set by
  `LAB_RAY_POINTS` (read at `optics_compute.cpp:366`).
- **The runs.** Windowed: `godot --disable-vsync --path engines/godot -s <script> -- <play> <budget>`, each run under
  `perl -e 'alarm 120'`.
- **Headless runs** checked the plays. They run no pass, so their frames are the CPU alone.
- **The display** is the built-in Liquid Retina XDR at 120 Hz (8.33 ms), so the 6.9 ms floor below is not the
  display's pacing.
- **The build:** main at `e4a9352` (GAME_SPEC 0.137.1), built by `make native`.

**The screen pass's budget (points a pixel a frame) has no measurable effect.**

Mean ms a frame on `data/plays/cost.json` (the demo bench):

| Budget | settled | carry | pour | rest | stir | fast (600x) | infrared | restart |
|---|---|---|---|---|---|---|---|---|
| 2 | 6.99 | 6.99 | 10.35 | 9.94 | 20.60 | 10.78 | 8.78 | 9.66 |
| 4 | 6.91 | 6.91 | 10.23 | 9.93 | 20.42 | 10.94 | 8.64 | 9.60 |
| 8 | 6.70 | 6.91 | 10.18 | 9.78 | 19.92 | 10.62 | 8.67 | 9.79 |
| 16 (today) | 6.96 | 6.91 | 10.45 | 10.16 | 20.81 | 10.99 | 8.86 | 9.64 |
| 32 | 6.96 | 7.09 | 10.46 | 10.52 | 20.45 | 11.04 | 8.99 | 10.29 |
| 64 | 6.93 | 7.04 | 10.72 | 10.66 | 20.34 | 10.97 | 8.80 | 10.25 |

Le Chatelier's bench (`data/plays/tubes.json`: seven tubes, three stood in the 80 °C bath) is the same story:

| Budget | settled | close (zoomed) | whole | carried | set down | restart |
|---|---|---|---|---|---|---|
| 4 | 36.31 | 103.80 | 24.98 | 11.00 | 36.58 | 32.47 |
| 16 | 35.00 | 102.19 | 25.26 | 11.07 | 36.93 | 32.55 |
| 64 | 33.56 | 102.67 | 25.07 | 11.11 | 36.58 | 32.44 |

**The beams' ray budget (points a frame) is the dial that decides motion cost.**

On `cost.json` (screen budget 16):

| Rays | settled | carry | pour | rest | stir | fast | infrared | restart |
|---|---|---|---|---|---|---|---|---|
| 37,500 | 7.35 | 7.14 | 10.17 | 10.35 | **7.85** | 8.98 | 9.00 | 8.48 |
| 75,000 | 7.19 | 7.36 | 10.27 | 10.14 | **11.67** | 11.34 | 8.81 | 8.80 |
| 150,000 | 7.03 | 7.06 | 10.37 | 10.47 | 20.55 | 11.00 | 8.87 | 9.74 |
| 300,000 (today) | 6.96 | 6.91 | 10.45 | 10.16 | 20.81 | 10.99 | 8.86 | 9.64 |
| 600,000 | 7.21 | 7.43 | 10.71 | 10.67 | 20.87 | 11.03 | 8.93 | 9.79 |
| 1,200,000 | 7.30 | 7.46 | 11.08 | 10.70 | 20.46 | 11.05 | 8.89 | 10.05 |

On `tubes.json`:

| Rays | settled | close | whole | carried | set down | restart |
|---|---|---|---|---|---|---|
| 75,000 | **18.96** | **9.84** | 16.58 | 11.05 | **13.99** | 17.51 |
| 300,000 (today) | 35.00 | 102.19 | 25.26 | 11.07 | 36.93 | 32.55 |
| 1,200,000 | 44.56 | 218.47 | 22.14 | 11.14 | 48.14 | 36.73 |

**What the runs show:**
- **There is a floor of about 6.9–7.3 ms** even settled. It matches TDD_96's finding that "6.9 ms is what the play's
  frames take where no pass runs on the GPU" (`docs/TDD_96_BENT.md:385-388`). It is CPU, so no GPU tier can go below
  it on this machine. Even OFF will not reach 120 fps until the CPU frame is cheaper (see §7, Open).
- **Pouring and resting stay at about 10 ms at every setting of both dials.** That cost is CPU (the lab's steps while
  a pour runs), not the pass.
- **Stirring is where the GPU binds.** It fell from 20.8 ms to 7.9 ms at an eighth of today's rays. Stirring cost
  15.65 ms at Stage 109 (`docs/TDD_109_CLEAR_REFLECTION.md`) and 20.8 ms now; Stage 133's inner reflections added
  3–6 ms in motion (`docs/TDD_133_INNER_REFLECTIONS.md:87-90`).
- **Le Chatelier's bench drops from 102 ms to 9.8 ms zoomed close** and from 35 to 19 ms settled at a quarter of
  today's rays.
  - Its "settled" frame is not idle: the steaming bath re-keys every step.
  - More rays make it worse, because the beams' pass then spends them all every frame.
- **Not measured: what the lower ray budgets cost in picture.** These are frame times only. The accuracy at each
  budget is §5's job, by O4 against the truth and by the user's eye.

## 2. The dials

There are three kinds:

- **R: runtime.** A uniform or a buffer; changing it needs no recompile.
- **S: specialization.** A recompile per value, which removes dead code.
- **C: compile-time.** Stays a constant.

Each row comes from the code (R4's survey; file:line as given):

| Dial | Today | Effect | Kind |
|---|---|---|---|
| Beams' ray budget `rays` | 300,000 a frame, env only (`optics_compute.hpp:118`, `:366`) | **Motion cost** (§1.3) | R, exists; needs a setter on the C API and the host (**Done: Stage 187**, `cg_ui_set_governor`) |
| Screen budget `budget` | 16 points a pixel (`chem_lab.hpp:150`, `glsl:6559`) | A ceiling that does not bind on today's benches (§1.3) | R, exists |
| Settled accuracy `TARGET` | 2.0 on the eye metric (`glsl:61-68`) | Points scale as 1/TARGET²; the settled picture's noise | C → R |
| `SETTLED_POINTS`, `SETTLED_FRAMES`, `FRESH_POINTS`, `MOST_POINTS`, `DRIFT_MOST` | 128, 4, 64, 64, 4 | How fast and how far a pixel settles | C → R |
| `LEAST_BATCH`, `PROXY_POINTS` | 16, 8 | **Floors in every tier.** Below them the colour is wrong, not just noisier (GAME_SPEC §12.2 item 5) | Stay |
| Meetings `TRACE_MOST` / `TRACE_TURNS` | 16 / 4 (`glsl:1477`; mirrors `optics_trace.hpp:205-212`) | Rims and fillets; 8 meetings is 1.2–1.9 % visible against 128 (`docs/TDD_33_FAST.md:268-270`) | C → R (loop bounds) (**Done: Stage 484**, on the GPU) |
| Legs of `ray_met` | 3 (`glsl:4142`): the ray, the first clear reflection (Stage 109) and inner reflections (Stage 133) | The largest feature lever: 3–6 ms in motion for leg 2 | R as a bound; S or a code variant to remove the code |
| `MAX_LAYERS` | 4 | Bodies a pixel looks through | R as a cap; C for registers |
| Beam refinement `BEAM_DEEPEST`, `BEAM_BETWEEN`, `BEAM_RAYS_MOST`, `CORRECTION_STRIDE` | 2, 0.5 on the GPU, 100,000, 4 | Bent parts' rays; O8 and O10 | C → R |
| Thermal relay `RELAY_MOST`, `RELAY_PRECISION` | 1024, 1e-3 | The thermal camera's screen | C → R |
| Kept-beam pool | 384 MiB, whole from the start (Stage 534) | Memory; a tile without room retraces | R (host) |
| Resolution | 1920×1080, hard-coded (`optics_compute.hpp:23`; the shader's `WALL_ROWS/COLUMNS`; the kept-slot key) | Everything; motion cost goes with traced pixels | C today; see §3.3 |
| Re-key rate | every step | A body whose content changes every step re-keys its pixels every step | New, R |

**How the dials reach the shader.**
- **One quality block, read by both the GPU and the truth.** The per-pixel source is also compiled as C++ for the
  truth (`optics_pixel.glsl:9-13`; `OpticsFrames` already takes a budget, `optics_scene.hpp:657`). So every dial
  should come from one includer function. The GPU wrapper reads it from a small buffer; the truth reads it from its
  settings. Then every tier can be held to **its own** truth by O4.
- **There is no room in the push constants.** `Params` is 112 of Vulkan's guaranteed 128 bytes
  (`optics_compute.cpp:47`).
- **At most two code variants.** Every variant multiplies the first compile, which is about 3 minutes today
  (`docs/TDD_114_PASS_COST.md:64,91`).
  - FULL: as today.
  - LEAN: legs = 1, which removes Stages 109 and 133's code. It should also compile faster.
  - Everything else is runtime.
  - Godot's `compute_pipeline_create` takes specialization constants; on Metal these are function constants. The
    host uses none today (`optics_compute.cpp:369-397`).

## 3. The tiers

### 3.1 OFF: the GPU does basically nothing (R-GPU-2, R-GPU-3)

**Built in Stage 244** (`docs/TDD_244_OFF.md`, GAME_SPEC §12.7): what follows is the design it built, but for the
thermal camera's CPU picture (still a dark rectangle) and the three-way split of `compose()` (the flat screen composes
in its own draw instead).

What OFF does:
- **No pass.** `OpticsCompute` is never opened and its 0.4–0.8 GB is never allocated.
- **Godot's 2D canvas draws a flat list.** It is filled by one general painter that walks the same `OpticsBody` list
  `compose()` already builds (`optics_scene.hpp:294-331`; `ui_compose.cpp:6-30`):
  - **A slab:** a rectangle in `surface_colour` (`ui_impl.hpp:253`).
  - **A bar:** a line.
  - **A screen:** its CPU `Picture` as an image.
  - **A vessel:** its glassware outline as a polygon, and its liquid, strata, sediment and haze as polygons, each in
    one flat colour. The colour is the XYZ of the room's light through one chord of the contents. It costs
    microseconds a body and is recomputed only when the body's content key changes.
  - The draw list already has the shapes it needs: rect, outline, line, polygon, text and image
    (`native/hosts/godot/draw_list.cpp:40-85`).
- **Supply pictures already work flat** (`ui_paint.cpp:375-381`) and need no change.
- **The probes and instruments are decoupled from the pass.**
  - `compose()` splits into three parts:
    - the bodies;
    - `optics_compose(scene)`, which is display only;
    - `read_probes`.
  - `cg_ui_frame` (or a new `cg_ui_instruments`) runs `read_probes` every frame, whatever the tier.
  - The probes keep their own reading scene and budget (at most every 100 ms, 2 ms and 16,384 rays a frame:
    `ui_impl.hpp:364-366`). In OFF they cost what they cost now on the CPU.
- **The thermal camera** shows its CPU readings (hottest, coldest, centre: `ui_geometry.cpp:328-347`) over a flat
  swatch.
  - Optionally it shows a coarse CPU long-wave picture: 80×60 rays at 0.16–0.46 µs each, about 2 ms, filled over a
    few frames.
- **OFF also covers the cases that have no compute at all:**
  - the web export;
  - Godot's Compatibility renderer;
  - a Windows machine without Vulkan or D3D12;
  - the minutes while a shader variant first compiles.

  Godot 4.7's Compatibility renderer has no compute and no RenderingDevice
  ([renderers](https://docs.godotengine.org/en/4.7/tutorials/rendering/renderers.html)). So OFF is the only way the
  game runs in a browser or on a Chromebook (`TEACHING.md` §8).

### 3.2 The steps above OFF (R-GPU-1, R-GPU-4)

**Open: no tier is built** (Stage 187's governor and Stage 484's levels move one default). The ladder below is a starting
design. Its numbers must be calibrated by §5's method. A tier sets **ceilings**, and a
governor (§4) moves the continuous dials inside them.

| | LOW | MEDIUM | HIGH (default on the M3 Pro) | ULTRA | MAX |
|---|---|---|---|---|---|
| Aimed at | Iris Xe, Radeon 780M, M1 | M2 or M3 base, RTX 3050 or 4060 laptop | **M3 Pro**, RTX 3060 | M3 or M4 Max, RTX 4070 or 5070 | RTX 4090 or 5090 |
| Code variant | LEAN | LEAN | FULL | FULL | FULL |
| Render scale (per axis) | 0.5, upscaled | 0.75 | 1.0 | 1.0 | up to the window's native size (about 2× on a 4K or Retina panel) |
| Rays while moving | ≤ 20k | ≤ 40k | **≤ 40–75k, governed** (§1.3: stirring at 7.9–11.7 ms) | 300k (today) | 1M+ |
| Rays at rest | 40k | 150k | 300k | 600k | 1M–3M |
| `TARGET` / `SETTLED_POINTS` | 4 / 64 | 3 / 96 | 2 / 128 (today) | 2 / 128 | 1 / 256 |
| Meetings | 8 | 12 | 16 (today) | 16 | 32 (0.45 % visible against 128) |
| Reflections (legs) | none | first clear surface | all; **inner ones wait while a pixel moves** | all | all |
| Layers a pixel sees | 2 | 3 | 4 | 4 | 4 |
| Thermal relay | 128 / 1e-2 | 256 / 3e-3 | 1024 / 1e-3 | 1024 / 1e-3 | 2048 / 5e-4 |
| Kept-beam pool | 64 MiB | 128 MiB | 384 MiB | 384 MiB | 1 GiB |
| Re-key a body changing every step | ≤ 10 per s | ≤ 20 per s | when its estimate has moved visibly | every step | every step |

**How the ladder was built:**
- **The floors.** `LEAST_BATCH` 16 and `PROXY_POINTS` 8 hold in every tier.
- **HIGH's inner reflections wait while a pixel moves.** The rule is TDD_33's "settling yields to motion" applied to
  Stage 133's leg. It recovers the 3–6 ms that leg added in motion and leaves the settled picture unchanged.
- **The re-key throttle** generalises the pass's "plain" rule (`glsl:6620`). It is what reaches Le Chatelier's
  steaming bath below HIGH.
- **MAX spends its headroom on pixels first:** native resolution, or supersampled rims. Then on a lower TARGET and
  more meetings. O3 already reaches "settled, none visible" at TARGET 2, so points past what the eye sees are
  wasted.

### 3.3 Render scale (needed by LOW, MEDIUM and MAX)

- **1080p is built into the code.** It is in `optics_compute.hpp:23`, in the shader's wall table and clamps, and in
  the kept-slot key.
- **The general route is the view transform of Stage 42.** The lab already composes at a view (`at_view`,
  `ui_readout.cpp:6-37`), and the host already carries pixels between views (RESAMPLE, `optics_compute.cpp:136-171`).
- **The upscaler has to be our own.** Godot's scaling is 3D only ("Resolution scaling is currently not available for
  2D rendering", [docs](https://docs.godotengine.org/en/4.7/tutorials/3d/resolution_scaling.html)).
- **Spatial, not temporal.** Our pass makes no motion vectors, so the upscaler is a spatial pass (FSR 1-style
  EASU+RCAS, or bilinear).
- **Overlays stay sharp.** Lines, labels and instrument screens are drawn flat above the pass.
- This is a stage of its own, before the tiers that use it (ROADMAP T-GPU-3).

## 4. The default and holding it (R-GPU-5)

**What exists today.** The user's machine does not meet the requirement with today's settings. Stirring takes
20.8 ms and pouring 10.4 ms against 8.3 ms (§1.3). The default must therefore be **defined by tuning on the M3 Pro**:

1. **HIGH is tuned until `cost.json`'s marks keep 8.3 ms on the M3 Pro.**
   - The GPU part is the ray budget while moving (§1.3), plus the inner reflections' deferral.
   - The CPU part needs its own work (§7, Open): the 6.9 ms floor, and pouring at about 10 ms.
   - Le Chatelier's bench is tracked separately, with its own target, until the re-key throttle lands.
2. **A first-launch calibration picks the tier on any machine.** (Open.)
   - It runs a bounded slice of `cost.json` (carry, pour, stir, a 10-frame restart) from HIGH down, in a window.
   - It picks the highest tier whose 95th-percentile frame fits the display's refresh, capped at 120 fps
     (GAME_SPEC §19).
   - The result is kept in `user://` and redone when the GPU or driver changes.
   - On the M3 Pro it lands on HIGH by construction.
3. **A governor holds the frame inside the tier.** (Partly: Stage 187 for the rays, Stage 484 for the ray's limits; left:
   the render scale.)
   - It moves `rays`, the screen budget and the render scale between the tier's bounds.
   - It is modelled on Unreal's dynamic resolution: a budget, a history, a change threshold, a least period between
     changes, and a drop after consecutive misses
     ([docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-resolution-in-unreal-engine)).
   - Metal gives no GPU timestamps in this host (`chem_lab.hpp:102`), so the governor counts missed refreshes.
   - It checks the CPU frame first: no pass dial helps a CPU-bound frame.
4. (Open; Stage 238 has the governor alone as a setting.) **The player sees** the tier as a setting, OFF to MAX, with "Automatic" (calibrated) as the default. They also see
   whether the governor is lowering it right now.

## 5. Measuring and accepting a tier (R-GPU-6)

**Plays (all exist):**
- `cost.json`, `tubes.json`, `viewer.json` (the probe), `thermal.json` (the relay);
- `mercury.json`, `complexes.json`, `nested.json` (reflections and groups);
- `layers.json` and `prism.json`;
- `lamps.json` (line spectra and the `LEAST_BATCH` floor).

**Recorded per tier, per mark, three runs:**
- the median, 95th-percentile and worst frame;
- the CPU split (`LAB_PLAY_SERIES=1`, `chem_lab.cpp:565-576`);
- the 10-frame restart as the validity check: a run whose restart costs what a settled frame costs "measured
  nothing", `TDD_96:385-390`;
- the settle time: frames until the screen's total ask reaches 0, read back from `asked_` for measurement only;
- the GPU memory allocated;
- the cold compile per code variant.

**Accepted when:**

| Check | Holds |
|---|---|
| O4 against the tier's own truth (§2: the same quality block on the CPU in float64) | 0 visible pixels, as today |
| The tier against the full truth | Reported, not gated: covered, % visible, worst, mean (`LAB_O4_PRINT=1`) |
| In motion (`chem_tool study frames` with the tier's block) | Visible pixel-frames and persistent runs within the tier's stated bound |
| The eye | The user's blind palette and scene test on HIGH, and a side-by-side for LOW and OFF (memory: judge colour by eye) |
| OFF | Every instrument reading the lab computes (balance, thermometer, pH, conductivity, the spectrophotometer) equals its reading under HIGH to the bit: none depends on the pass. The spectral probe and the thermal camera's readings, which read rays under a wall-clock share (`ui_readout.cpp:99`), settle to the same values within their stated noise (the probe's standard error per band) |

**Hardware.** The tiers are only as good as the machines they are calibrated on:
- the user's M3 Pro defines HIGH;
- LOW needs a low machine (an M1, or Iris Xe or a 780M);
- MAX needs a 4090 or 5090 with a display context, which may mean a cloud GPU. A headless run has no pass.

## 6. The hardware landscape

**Peak FP32 against the M3 Pro's 18-core GPU** (about 6.4 TFLOPS). Sources are in the research file; the main ones:
[NVIDIA compare](https://www.nvidia.com/en-us/geforce/graphics-cards/compare/) and
[flopper (Apple)](https://flopper.io/docs/architectures/apple-m1).

| GPU | FP32 TFLOPS | Against the M3 Pro |
|---|---|---|
| Intel Iris Xe (96 EU) | about 2.1 | 0.33× |
| Apple M1 / M2 / M3 / M4 (base) | 2.6 / 3.6 / 3.5 / 4.3 | 0.4–0.67× |
| AMD Radeon 780M / 890M | about 4.5 / 5.9 | 0.7–0.9× |
| **Apple M3 Pro (18c)** | **about 6.4** | **1×** |
| RTX 3060 | 12.8 | 2× |
| Apple M3 Max / M4 Max (40c) | 14.2 / 16–18 | 2.2–2.9× |
| RTX 4070 / 5070 | 29.2 / 30.8 | 4.6–4.8× |
| RTX 4090 | 82.6 | 13× |
| RTX 5090 | 104.9 | 16× |

**This pass is not bound by FLOPs.** It is limited by registers ("a field more on each layer cost the pass 0.1 ms",
`glsl:72-74`), by divergence, and by dispatch overhead (about 1.2 ms a barrier on Metal, `optics_compute.cpp:681-684`).
A closer proxy is compute path tracing without RT cores: Blender's Open Data puts an RTX 4090 at about 2× an M4 Max,
where the TFLOPS say 4.5× ([9to5mac](https://9to5mac.com/2024/11/17/m4-max-blender-benchmark)). So a 5090 is
**about 5–15×** the M3 Pro for this pass, to be calibrated.

**"The strongest GPU a player will reasonably find."** The Steam Hardware Survey for November 2026
([Steam](https://store.steampowered.com/hwsurvey/videocard/)):
- the RTX 5090 is 0.43 % and the 4090 is 0.71 %;
- the most common cards are the RTX 5070, 3060, 4060 Laptop, 4060 and 3050, each 3–4 %;
- Iris Xe is 1.8 %.

So MAX targets the 4090/5090 class, the median player sits at HIGH, and a real share at LOW.

**Godot 4.7 by platform:**
- Forward+ and Mobile (Vulkan, D3D12 and Metal) have compute. The project uses Forward+ (`engines/godot/project.godot`).
- Compatibility (OpenGL, WebGL 2) has none, so it gets OFF only.
- Official 4.7 has no WebGPU. An unofficial fork exists ([godotwebgpu](https://github.com/dwalter/godotwebgpu)).

## 7. Open

- **The CPU floor.**
  - About 6.9 ms a frame with no pass, and about 10 ms while pouring. No GPU tier reaches 120 fps on the M3 Pro until
    these fall.
  - The GPU-knob track needs a CPU profile of a settled frame and of a pour (`LAB_PLAY_SERIES=1`: ui, scene, pass,
    paint), and either a cheaper frame or a decision to target the display's 120 Hz with the CPU's part included.
  - The simulation-speed work of Stage 132 (another session's) may already reach part of it.
- **The quality cost of fewer rays while moving.** Not measured. §5's motion study per tier answers it, and the user's
  eye decides.
- **Stirring's cost rose with Stage 133.** It cost 15.65 ms at Stage 109 and 20.8 ms now; TDD_133's own run measured
  16.33 to 22.63 ms (`docs/TDD_133_INNER_REFLECTIONS.md:88-89`). The inner reflections explain it, and HIGH's
  deferral while moving (§3.2) is the fix.
- **Questions for the user:**
  1. Should HIGH's deferral of inner reflections while a pixel moves count as a change of picture? The settled picture
     is the same; the first frames after motion lack the inner reflections.
  2. Should OFF draw vessels from flat shapes only, or from empty-glassware pictures captured ahead with a flat
     liquid inside?
  3. Should a tier change that crosses LEAN and FULL show OFF while the other variant compiles, or happen only at
     restart?
  4. Is a cloud GPU acceptable for calibrating MAX, since headless runs have no pass?
