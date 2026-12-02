> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R4: a GPU quality knob (OFF to MAX): code map, tier ladder, hardware, prior art, method

Research only. Worktree read: `.claude/worktrees/stage-139` (HEAD e4a9352, main after Stage 134). Paths below are
relative to it. Nothing was built, run or measured. The ms figures come from the brief and from the TDDs cited.

---

## 0. Findings that change the design

1. **There are already two runtime dials, not one.**
   - `ChemLab::optics_budget_ = 16.0` (`native/hosts/godot/chem_lab.hpp:150`) is the screen pass's points per pixel
     per frame. It reaches the shader as `params.budget` and is used by `budget_scale` (`optics_pixel.glsl:6559`,
     called at `optics_compute.cpp` WRAPPER_TAIL, "float scale = budget_scale(... params.budget, params.pixels)").
   - `OpticsCompute::ray_points_ = CG_OPTICS_RAY_POINTS` (300,000 points per frame; `optics_compute.hpp:118`,
     `chem_api.h` `#define CG_OPTICS_RAY_POINTS 300000`, `optics_scene.hpp:147`) is the beams' pass budget. Today only
     the `LAB_RAY_POINTS` env var changes it (`optics_compute.cpp:366`). It is sent every dispatch as `params.rays`.
   - TDD_33 measured the second dial, which drives cost while things move: "With a budget of 1,000 points every
     frame is 8.3 ms; with 30,000, 60,000 or 120,000 a settling frame is 9.5 to 11 ms" (`docs/TDD_33_FAST.md:309-312`).
2. **The default the user asked for does not exist yet.** On the M3 Pro, today's settings miss 8.3 ms whenever
   anything moves: poured 10.1 ms, stirred 15.65, the tubes scene 46-51, a restart about 19 (brief). TDD_133 measured
   carried 12.79 and stirred 22.63 (`docs/TDD_133_INNER_REFLECTIONS.md:87-90`). So the default tier has to be *below*
   today's full settings while in motion, or be held by a frame-time governor. Today's full settings belong at ULTRA,
   not at the default.
3. **The CPU frame floor on the M3 Pro is about 6.9 ms** ("6.9 ms is what the play's frames take where no pass runs
   on the GPU", `docs/TDD_96_BENT.md:385-388`; the lab's steps get up to 3 ms, `chem_lab.cpp:40,205`). The GPU
   pipelines behind the CPU, so a GPU tier can buy back at most the GPU's part. Even OFF will not run much faster
   than about 7 ms a frame on that machine.
4. **The tubes scene is structural, not budgeted.** It costs 46-47 ms "settled" (`docs/TDD_114_PASS_COST.md` table),
   and the cause is the group tracer's work over the pixels of the bath and its tubes, which keep re-keying (a
   steaming bath). The points budgets do not reach that work. Only fewer pixels (render scale), a cheaper per-pixel
   walk (fewer legs or meetings), or re-keying less often can cut it.
5. **The pipeline has no specialization constants.** Eight passes are compiled from source with different `#define`
   prefixes (`optics_compute.cpp:369-397`), and `compute_pipeline_create(shader_[pass])` is called with no constants
   (`:397`). Every tracing feature is a `#define` or a `const`. The only code variant today is `OPTICS_GROUPS`, and it
   already doubled the first compile from about 1.5 to about 3 minutes (`docs/TDD_114_PASS_COST.md:64,91`).
6. **Push-constant room is nearly gone.** `Params` is 112 bytes (`optics_compute.cpp:47`, `optics_compute.hpp:69-81`).
   Vulkan only guarantees 128, which leaves one vec4. More knobs belong in a buffer, best one the reference reads the
   same way (§1.4).
7. **Without a GPU, the probes stop and so do the instruments' screens.** `ChemLab::_process` calls
   `optics_frame` only `if (compute_.ready())` (`chem_lab.cpp:317-319`). `optics_frame` is the only caller of
   `cg_ui_optics` (`chem_lab.cpp:591`), which is the only caller of `Ui::optics()` and so of `compose()`
   (`ui.cpp:469-475`), which is where `read_probes` runs (`ui_compose.cpp:748`). With no RenderingDevice, the probes
   and the thermal camera's search (`ui_readout.cpp:57-108`) never run, and the vessels and the instrument screens are
   not drawn at all.

---

## 1. Every cost and quality constant mapped

Columns:
- **Visual**: what the constant does to the picture.
- **Cost**: its effect on the frame.
- **Form**: how it can be set:
  - **R**: a runtime value (a uniform, the push constant or a buffer; no recompile).
  - **S**: a specialization constant (a recompile per value, but the dead code is removed).
  - **C**: must stay compile-time.

### 1.1 Settling and the budget (`optics_pixel.glsl:60-68`, `step_pixel` at `:6570-6720`)

| Constant | Value | Visual | Cost | Form |
|---|---|---|---|---|
| `PROXY_POINTS` | 8 | The fixed estimate after a key change: 8 bands, each read at its middle. This is what a moving or just-changed pixel shows. | A batch of 8 for every re-keyed pixel. It is the floor of motion cost (`:6609-6612`). | R. It is also used as a flag (`n == PROXY_POINTS && offset == 0.5`, `:6327,6333`), which would need its own boolean. Below 8, the first frame after a change is visibly wrong (GAME_SPEC §12.2, round tables). |
| `LEAST_BATCH` | 16 | The smallest batch. "A smaller batch of energy bands converges to a visibly wrong colour" (GAME_SPEC §12.2 item 5; 8 points: 3.5% visible for ever). | Sets granularity, and the tile chance below budget (`:6683`). | R, but treat it as a **floor, not a dial**. It is a correctness bound that holds in every tier. |
| `FRESH_POINTS` / `MOST_POINTS` | 64 / 64 | A fresh pixel's first asks, and the cap per frame. They set how fast the picture settles. | Linear in the asks of pixels that move. | R |
| `SETTLED_POINTS` / `SETTLED_FRAMES` | 128 / 4 | The least before a pixel may stop ("a lucky early estimate cannot stop it"). | More points before rest. | R |
| `TARGET` | 2.0 | The settled error each pixel is driven to, on the eye metric (visible = 8). | Points scale as 1/TARGET² (`want = noise/(TARGET²)`, `:6655`). | R. The **main quality dial for the settled picture.** |
| `DRIFT_MOST` | 4.0 | How far the fixed estimate may drift before the history restarts (ghosting against restarts). | Higher keeps more history and costs less. | R |
| `RAY_POINTS_A_BEAM` | 8 | Settling yields to motion: a beam traced counts as 8 points of the rays' budget (`:6544`). | Trades how much a moving vessel costs against what settles beside it. | R |
| `BATCH_TILE_X/Y` | 2 x 32 | None. | Scheduling granularity under the budget (`:6546-6547`; Stage 33). | C (matches the work-group shape) |
| `budget` | 16 pts/px | The screen pass's ceiling. Asks above it are scaled down by last frame's total ask (`:6559-6561`). | It caps the cost of settling non-bent pixels. | **R (exists)** |
| `rays` | 300,000 per frame | The beams' pass ceiling. While a vessel moves, nothing else settles. | **The dial that most decides motion cost** (TDD_33:309-316). | **R (exists, env only)** |

### 1.2 Tracing (`optics_pixel.glsl:1474-1478`, `:2583-2998`, `ray_met` at `:4084`)

| Constant | Value | Visual | Cost | Form |
|---|---|---|---|---|
| `TRACE_MOST` / `TRACE_TURNS` | 16 / 4 | Meetings a ray may have in one shape, and turns back, before it "goes straight on". Fewer meetings mean rims and fillets go wrong. Against a 128-meeting truth, visibly different: "0.45% with 32 allowed, 1.2 to 1.9% with eight, 1.2 to 2.2% with six, 13 to 16% with four" (`docs/TDD_33_FAST.md:268-270`). | 32 to 8 meetings took carry from 24.6 to 19.8 ms and a restart from 40.8 to 30.3 (`TDD_33:120`). | R or S. They are loop bounds (`for m < TRACE_MOST`, `:2583`; `most = TRACE_MOST * members`, `:2985`), so a runtime bound adds no code. A constant bound lets the compiler unroll, so measure both ways. They mirror the truth's `MEETINGS_MOST`/`TURNS_MOST` (`optics_trace.hpp:205-210`); a tier's truth must read the same value. |
| **Legs** of `ray_met` | 3 (`for leg < 3`, `:4142`) | Leg 0: the ray. Leg 1: the first clear surface's reflection (Stage 109). Leg 2: a later branch, the inner reflections (Stage 133). | Stage 133's third leg cost "3 to 6 ms more while things move" (`TDD_133:87-90`). | R as a loop bound (`leg < legs`) costs nothing to add. S (or a `#define` variant) removes the code and the registers. **The biggest feature lever.** |
| `MAX_LAYERS` | 4 | Bodies one pixel looks through. A fifth is dropped. | Each layer is a named struct field, and registers are scarce ("a field more on each layer cost the pass 0.1 ms", `:72-74`). | A runtime cap `min(MAX_LAYERS, q)` is possible (fewer layers read). Fewer registers needs a C or S change. |
| `MAX_CUTS` | 24 | Cuts at narrow absorption lines inside a band. | Array size (`float u[MAX_CUTS]`, `:151`). | **C** (sizing an array by a spec constant is fragile through SPIRV-Cross to MSL) |
| `GRATING_WAYS` | 5 | The orders a grating sends. | Loop bound (`:6207`). | R |
| `TRACE_ROUGH`, `TRACE_NEAR/NUDGE/SLACK/FINE` | (`:1976`; GPU `TRACE_HEAD`, `optics_compute.cpp:73-83`) | Single-precision tolerances. | Negligible. | C. Correctness, not quality. |

### 1.3 Beams (`optics_pixel.glsl:4619-4642`, `:5477-5760`, `:5893-5895`)

| Constant | Value | Visual | Cost | Form |
|---|---|---|---|---|
| `BEAM_STRAIGHT` | 0.05 | When a part's middle ray may stand for its corners. | Tighter means more cuts. | R |
| `BEAM_DEEPEST` | 2 | How far a part whose rays part is quartered. "O8 fails if a bent part is quartered only once" (`:4622-4628`). | Ray count per rim pixel (51 average, 420 most, against 195/5,700 for quarters of quarters). | R (compared against `level`, `:5602,5744-5760`) |
| `BEAM_CUT_AT` | 0 | Where cutting along rays begins. | As above. | R |
| `BEAM_RAYS_MOST` | 100,000 | A per-pixel ray cap before "what is left is read as it lies". | Bounds the worst pixel. | R |
| `BEAM_BETWEEN` | 0.02 (reference), **0.5 on the GPU** (`optics_compute.cpp:81`) | How far a middle ray may land off the cubic through its nodes before its stretch of the spectrum is halved (O10). | At 0.02 in single precision: "30 ms frames" (`optics_compute.cpp:76-80`). | R. MAX could try 0.1 to 0.2. |
| `CORRECTION_STRIDE` | 4 | One band in 4 takes a traced correction where all of a beam's rays go one way. | Corrections are "next to nothing", the rays are the cost (`:4639-4641`). | R |
| `KEPT_MOST` | 1 | Beams kept per pixel record. | Memory (`CG_OPTICS_KEPT_VECS` 30 vec4 a record). | C (record layout) |
| Kept pool | 384 MiB (`optics_compute.cpp:534`) | A rectangle with no room retraces its beams every read. | VRAM. | R, on the host. **Lower it on integrated GPUs.** |
| `GROUP_X/Y` | 2 x 32 (`optics_compute.hpp:92`) | None. | Divergence. 8x8 measured 1.72 ms against 1.56 (`optics_compute.cpp:653-655`). | C, or S through `local_size_x_id` (Vulkan GLSL). Keep fixed. |

### 1.4 Sensors, LWIR and the rest

| Constant | Value | Visual | Cost | Form |
|---|---|---|---|---|
| `RELAY_SETTLED` / `RELAY_PRECISION` / `RELAY_MOST` | 128 / 1e-3 (about 0.06 K) / 1024 (`:6772-6774`) | The thermal camera's screen: noise and settling. | LWIR rays per sensor pixel. The `infrared` mark costs 9.0 ms (`TDD_133:90`). | R |
| `OPTICS_RAYS_MOST` | 96 (`optics_scene.hpp:729`) | None. It is invariant O13's bound, not a dial. | | Keep. Scale it if the tiers change ray counts. |
| Resolution | 1920 x 1080 | Everything. | Motion cost goes with traced pixels. Memory: 4 state images of 33 MB, 3 anchors of 33 MB plus 8 MB, 3 RGBA8 of 8 MB, corners 133 MB (`optics_compute.cpp:526`), kept up to 403 MB. **About 0.4 GB fixed plus up to 0.4 GB kept.** | **C today.** It is hard-coded in `optics_compute.hpp:23`, the shader (`WALL_ROWS/COLUMNS`, `:53-54`; clamps to 1919/1079 in the wrapper; the kept slot key `floor(q.x) + 1920.0 * floor(q.y)`, `:6672`), and the lab's layout. See §2.3. |
| Pass rate | every frame | | | R, on the host. A pass could run every Nth frame while moving and show the last. |

### 1.5 How knobs should reach the shader, and the compile-time cost

- **Prefer runtime values the reference reads too.** The per-pixel source is also compiled as C++ for the reference
  (`optics_pixel.glsl:9-13`; `OpticsFrames(x, y, w, h, budget = 16.0, step, single)`, `optics_scene.hpp:657`, which
  already takes the budget). So the knobs should come from one includer function, such as `float quality(int k)`.
  The GPU wrapper would read it from a small storage buffer or the scene's header; the reference would read it from
  its `OpticsFrames` settings.
- That gives two kinds of O4 per tier at no extra cost: the GPU against **the tier's own truth** (the same knobs in
  float64), and the tier against **the full truth** (§5).
- **Specialization constants work in Godot.** `RenderingDevice.compute_pipeline_create(shader, specialization_constants: Array[RDPipelineSpecializationConstant] = [])`
  is in the API ([class ref](https://docs.godotengine.org/en/latest/classes/class_renderingdevice.html)).
  `shader_compile_spirv_from_source(..., allow_cache = true)` caches SPIR-V, and the host already relies on that
  default (`optics_compute.cpp:385`). Godot's docs: specialization constants let "the driver optimize a pipeline's
  code", and "changing a specialization constant requires recompiling the pipeline"; drivers keep a pipeline cache
  that "is usually deleted when the driver is updated"; this applies to Vulkan, D3D12 and Metal, not Compatibility
  ([pipeline compilations, 4.7](https://docs.godotengine.org/en/4.7/tutorials/performance/pipeline_compilations.html)).
  On Metal they become function constants, specialized when the pipeline is made
  ([Apple](https://developer.apple.com/documentation/metal/using-function-specialization-to-build-pipeline-variants.md)).
- **Each variant multiplies the slow backend compile.** The minutes go to the backend's inlining: "the GPU's
  compiler writes every call out where it is made" (`optics_pixel.glsl:4082-4083`). TDD_83 measured 8.5 minutes
  before the call sites were consolidated. Each specialized value is a backend compile of the four or five heavy
  pipelines (SCREEN, BEAMS, BEAMS_GROUPS, CORNERS, CORNERS_GROUPS), which today is about 1.5 to 3 minutes the first
  time ([TDD_127:92-93]: Metal "compiled the pass in about 140 s"; TDD_133:90, 257 s for the first run).
- **Recommendation for compile time.**
  - Use at most **two code variants**:
    - FULL: legs 3, `OPTICS_GROUPS` as today.
    - LEAN: legs 1, which removes the Stage 109 and Stage 133 code and should also *shorten* the compile.
  - Make everything else runtime.
  - Compile only the chosen tier's variant: lazily, in the background, and cached.
  - Show the OFF painter (§2.1) while it compiles. This also fixes today's first-launch wait, because `open()`
    compiles synchronously in `_ready` (`chem_lab.cpp:251`).
  - To precompute ahead (the user's "precompute before runtime" rule), use
    `shader_compile_binary_from_spirv` → bytes in `user://` → `shader_create_from_bytecode`, keyed by driver and
    device. This needs a check on Metal: what Godot's Metal driver keeps in the binary, and whether the pipeline
    compile still happens at creation.

---

## 2. A tier ladder

### 2.1 OFF: the GPU does basically nothing

What OFF has to provide:
- No RenderingDevice work. Don't `open()` OpticsCompute, and don't allocate the 0.4 to 0.8 GB.
- Godot's 2D canvas draws the flat list.
- OFF is also the **only** option under the Compatibility renderer and on the web. "Compatibility … does not support
  compute shaders, and RenderingDevice access is not supported"; it is the only renderer for the web
  ([renderers, 4.7](https://docs.godotengine.org/en/4.7/tutorials/rendering/renderers.html)).

**Reuse, with no new mechanism:**

1. **Compose's body list, painted flat.** `compose()` already builds every thing as an `OpticsBody`: Item (vessels),
   Slab, Bar, Cone, Grating, Screen, Sensor (`optics_scene.hpp:294-331`, `ui_compose.cpp:6-30`). The flat list
   leaves a hole for the pass at `list.above` (`ui_paint.cpp:384`). An OFF painter would fill that hole by walking
   the same `bodies`, which is one general mechanism (the "prefer general mechanisms" memory):
   - Slab: a filled rect in `surface_colour(surface)`. This helper already exists "for the drawer's swatches"
     (`ui_impl.hpp:253`).
   - Bar: a line of its `size`.
   - Screen: its `image` (already a CPU `Picture`).
   - Item (a vessel): its glassware outline as a polygon, plus its liquid or strata, sediment and haze as polygons in
     a flat colour.
   - The draw list already has rect, outline, line, polygon, text and image commands
     (`native/hosts/godot/draw_list.cpp:40-85`).
2. **A flat colour per body, by content.** A straight chord through the liquid under the room's light: XYZ over 401
   nm of `light × exp(−depth·chord)`. That is microseconds per body, made again only when its content key changes. It
   is far cheaper than `optics_truth` (thousands of rays a pixel, `optics_reference.cpp:2296-2300`).
3. **Supplies' pictures.** They are already painted flat, under the pass (`ui_paint.cpp:375-381`). They are built
   ahead (`res://pictures/supplies.json`, `chem_lab.hpp:111`) or captured by the CPU truth on a thread
   (`ui_notebook.cpp:408-470`, 1 to 8 s each). They work unchanged in OFF.
4. **An optional step above placeholders.** Pictures of **empty glassware**, keyed by glassware and size like
   `picture_key` (`ui_notebook.cpp:380`) and captured ahead by `capture_box`, with the flat liquid drawn inside. A
   full picture per vessel cannot work, because contents change every step and would change the key.
5. **Instrument screens drawn flat.** The viewer's plot (`st.picture`, `ui_compose.cpp:121-139`), the balance's display
   (`:140-153`) and the spectrophotometer's two displays (`:154-169`) are all CPU `Picture`s, handed to the pass as
   Screen bodies. In OFF they become `image` commands.
6. **The thermal camera.** Its screen is a Sensor body: GPU, LWIR, through the relay (`ui_compose.cpp:98-121`,
   `optics_pixel.glsl:6760-6940`). Its hottest, coldest and centre readings are already CPU (`camera_read`,
   `ui_geometry.cpp:328-347`). In OFF, show either:
   - the readings over a flat palette swatch; or
   - a coarse CPU LWIR image (for example 80x60 sensor pixels, a CPU ray each at 0.16 to 0.46 µs: 1.5 to 2 ms
     progressively over a few frames).
7. **The probes, decoupled.** Split `compose()` into bodies, then `optics_compose(scene)` (display only), then
   `read_probes` (`ui_compose.cpp:738-748`). Add a `cg_ui_instruments()` (or let `cg_ui_frame` run `read_probes`) that
   needs no GPU scene. The probes already read their own `reading` scene, made again at most every 100 ms or when a
   probe moves (`ui_readout.cpp:83-93`, `READING_EVERY_MS`, `ui_impl.hpp:366`). Their CPU budget is already bounded:
   `PROBE_BUDGET_MS = 2.0` and `PROBE_RAYS_MOST = 16384` (`ui_impl.hpp:364-365`). So in OFF the probe costs what it
   costs today, about 2 ms of CPU, plus about 4 ms when the reading scene is rebuilt (GAME_SPEC §19, Stage 42).

Also: the web's wasm CPU is slower and often single-threaded. Probe and capture budgets may need to scale there.

### 2.2 The steps above OFF

The tiers set the dials of §1 as *ceilings*; a governor (§2.4) moves the continuous ones within a tier. The numbers
are **starting hypotheses to calibrate**, not measurements.

| | LOW | MEDIUM | HIGH (default M3 Pro) | ULTRA | MAX |
|---|---|---|---|---|---|
| Aimed at | Iris Xe, 780M or 890M, Arc 140V, M1 or M2 base | M3 or M4 base, RTX 3050 or 4060 laptop | **M3 Pro**, M4 Pro, RTX 3060 | M3 or M4 Max, RTX 4070 or 5070, RX 7900 | RTX 4090 or 5090, M3 Ultra |
| Code variant | LEAN (legs 1) | LEAN | FULL | FULL | FULL |
| Render scale (per axis) and upscale | 0.5 (960x540, 1/4 the pixels), spatial upscale | 0.75 | 1.0 | 1.0 | 1.0 at 1080p, or the native output up to 2.0 (4K) |
| `rays` (per frame, at 1x) | 40k | 120k | 300k, governed down while moving | 300k to 1M | 1M to 3M |
| `budget` (pts/px/frame) | 4 | 8 | 16 | 32 | 64 |
| `TARGET` / `SETTLED_POINTS` | 4 / 64 | 3 / 96 | 2 / 128 | 2 / 128 | 1 / 256 |
| `LEAST_BATCH`, `PROXY_POINTS` | 16, 8 (floors) | 16, 8 | 16, 8 | 16, 8 | 16, 8 |
| Meetings `TRACE_MOST` | 8 (1.2 to 1.9% vis. vs 128) | 8 to 12 | 16 | 16 | 32 (0.45%) |
| Legs (reflections) | 1: none | 2: first clear surface | 3, **leg 2 deferred while moving** | 3 always | 3 always |
| `BEAM_DEEPEST` / `BEAM_BETWEEN` | 1 / 0.5 (O8 then knowingly fails) | 2 / 0.5 | 2 / 0.5 | 2 / 0.3 | 2 / 0.1 to 0.2 |
| `MAX_LAYERS` (runtime cap) | 2 | 3 | 4 | 4 | 4 |
| Thermal relay | `RELAY_MOST` 128, `PRECISION` 1e-2 | 256 / 3e-3 | 1024 / 1e-3 | as today | 2048 / 5e-4 |
| Kept pool | 64 MiB | 128 MiB | 384 MiB | 384 MiB | 1 GiB |
| Re-key throttle (a body re-keying every step) | ≤10 per second | ≤20 per second | every step | every step | every step |
| Pass rate while moving | every 2nd frame | every frame | every frame | every frame | every frame |

How the table was built:
- **The floors.** `LEAST_BATCH = 16` and `PROXY_POINTS = 8` hold in every tier. They are GAME_SPEC §12.2's
  correctness rules, not quality.
- **Leg 2 deferred while moving.** This is TDD_33's "settling yields to motion" (`RAY_POINTS_A_BEAM`) applied to
  Stage 133's leg 2. While a pixel's beam is being retraced, its third leg waits until it rests. That recovers the
  3 to 6 ms Stage 133 added in motion (TDD_133:87-90) and leaves the settled picture unchanged, so O4 still holds.
  It is the most likely single change to bring HIGH to 8.3 ms on the M3 Pro.
- **The re-key throttle.** A body whose content key changes every step (a steaming bath, a reaction) re-keys at most
  N times a second, or only when its estimate moved by more than one on the eye metric. It generalizes the "plain"
  rule (`optics_pixel.glsl:6620`). This is what addresses the tubes scene (§0.4) below HIGH.
- **MAX.** The extra headroom of a 4090 or 5090 (§3) goes first into **pixels** (a 4K output, or 2x2 supersampling
  of 1080p rims and lines), then into TARGET 1 and more meetings. Points spent beyond what the eye sees are wasted:
  O3 already reaches settled none-visible at TARGET 2.

### 2.3 Render scale and upscaling

- 1080p is baked in (§1.4). The general route is the **view transform** from Stage 42.
  - The lab already composes bodies at a view (`at_view`, `ui_readout.cpp:6-37`: positions, sizes, depth and relays
    scaled).
  - The host already carries pixels between views with the RESAMPLE pass (`optics_compute.cpp:136-171`,
    `anchor_place`).
- A render scale `s` would mean:
  - the scene composed at view scale `s` into the top-left `s·1920 x s·1080`;
  - the shader's 1920, 1080, 1919 and 1079 read from the header;
  - the wall table and the corner lattice sized to it;
  - then an **upscale pass** into the shown texture.
- **Godot's own scaler cannot be used.** Its 3D scaling modes (bilinear, FSR 1.0, FSR 2.2) apply only to 3D
  viewports: "Resolution scaling is currently not available for 2D rendering"
  ([resolution scaling, 4.7](https://docs.godotengine.org/en/4.7/tutorials/3d/resolution_scaling.html)). Our pass is
  a compute texture shown by a TextureRect, so the upscaler has to be our own compute pass.
- **Spatial is the realistic choice.** FSR 1 (EASU plus RCAS) or bilinear needs only colour.
- **Temporal is a poor fit.** FSR 2's temporal upscaler needs motion vectors, depth and a jittered projection
  ([FSR2 manual](https://gpuopen.com/manuals/fidelityfx_sdk/techniques/super-resolution-temporal/): quality modes
  1.5x, 1.7x, 2.0x, 3.0x per axis). The pass's history is already a temporal accumulator keyed by content, and it
  makes no motion vectors. MetalFX has spatial and temporal scalers on Apple platforms (Apple's page gave no text to
  quote here), and the temporal one needs the same inputs.
- **Pixel-exact features need care.** Grid lines, labels and instrument screens are drawn flat over the pass, so they
  stay sharp. Glass rims and narrow lines are what an upscaler blurs, which is why LOW alone should go to 0.5.
- **Retina already upscales.** The 1920x1080 canvas is stretched to the Mac's panel (`project.godot`: `stretch/mode =
  canvas_items`). A native-resolution MAX means the window's real size, about 3024x1964 on a 14" MacBook Pro.

### 2.4 Choosing the default: calibration, then a governor

1. **A first-launch calibration.**
   - What it plays: a short, bounded play (a slice of `data/plays/cost.json`: carry, pour, stir, plus a 10-frame
     restart), from HIGH downward.
   - What it picks: the highest tier whose p95 frame is within the display's refresh (or 8.3 ms).
   - Where it is kept: in `user://`, re-run when the GPU or driver name changes (`RenderingDevice.get_device_name`)
     and offered in settings.
   - It needs a window: headless runs no pass (`TDD_96:385-388`).
   - On the user's M3 Pro it **must land on HIGH by construction**. The user's requirement is that the default keeps
     up there, so HIGH is *defined* by tuning on that machine until cost.json's marks keep 8.3 ms. The tubes scene is
     tracked as a known exception, with its own target.
2. **A frame-time governor within the tier.** It moves `rays`, `budget` and the render scale inside the tier's band.
   Model it on Unreal's dynamic resolution:
   - a frame-time budget;
   - a history of frames;
   - a change threshold and a least period between changes;
   - a "panic" drop after consecutive over-budget frames.

   (Unreal: `r.DynamicRes.FrameTimeBudget`, `HistorySize`, `ChangePercentageThreshold`, `MinResolutionChangePeriod`,
   `MaxConsecutiveOverbudgetGPUFrameCount`, min 50% / max 100% screen percentage;
   [UE docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/dynamic-resolution-in-unreal-engine).)
   - **Timing is the catch.** "The device's own timestamps give nothing on Metal" (`chem_lab.hpp:102`; TDD_33). So
     the governor would read CPU-side frame deltas, as `play()` does. With vsync those come in whole refreshes, so it
     counts misses (a delta over 1.5 refreshes) instead of reading ms.
   - It must check `cg_ui` CPU time first, as TDD_96's 6.9 ms floor shows. The pass dials do nothing for a
     CPU-bound frame (Unreal's `CPUBoundScreenPercentage` is the same idea).
   - To verify on 4.7: whether `RenderingDevice.capture_timestamp` / `get_captured_timestamp_gpu_time` now work on
     Metal.
3. **The two together.** The user, or the calibration, picks the tier, which is a *ceiling*; the governor keeps the
   frame within it. "Settles slower" is the cheap direction to give up. "Shows wrong" is not, and the floors of
   §2.2 guarantee that.

---

## 3. The hardware landscape

FP32 peak = shader lanes × 2 × boost clock. It is a coarse proxy (see the caveats after the table).

| GPU | FP32 TFLOPS | vs M3 Pro 18c | Source |
|---|---|---|---|
| Intel Iris Xe (96 EU) | ≈2.1 (derived: 768 lanes × 2 × 1.35 GHz) | 0.33x | derived; not fetched |
| Apple M1 (8c) | 2.6 | 0.4x | [flopper](https://flopper.io/docs/architectures/apple-m1) |
| Apple M2 / M3 / M4 / M5 (base) | 3.6 / 3.5 / 4.3 / 4.15 | 0.55 to 0.67x | flopper (same page) |
| Intel Arc 140V | 4.2 | 0.65x | Tom's Hardware table via [Notebookcheck search](https://www.notebookcheck.net/Intel-Lunar-Lake-iGPU-analysis-Arc-Graphics-140V-is-faster-and-more-efficient-than-Radeon-890M.894167.0.html) |
| AMD Radeon 780M / 890M | ≈4.5 / 5.9 single-issue (×2 counting RDNA3 dual issue) | 0.7 / 0.9x | derived (768 or 1024 SP × 2 × 2.9 GHz) |
| **Apple M3 Pro** (14c / **18c**) | ≈5.0 / **6.4** (derived: 18 × 128 × 2 × ≈1.40 GHz) | **1.0x** | derived (consistent with M3 Max 40c = 14.2 on [cpu-monkey](https://www.cpu-monkey.com/en/igpu-apple_m3_max_40_core)) |
| Apple M4 Pro (20c) / M5 Pro | ≈8.1 (derived) / 8.29 | 1.3x | flopper |
| RTX 3060 | 12.8 (3,584 × 2 × 1.78) | 2.0x | [NVIDIA compare](https://www.nvidia.com/en-us/geforce/graphics-cards/compare/) |
| Apple M3 Max (40c) / M4 Max (40c) | 14.2 / 16.2 to 18.4 | 2.2 to 2.9x | cpu-monkey; [nanoreview](https://nanoreview.net/en/gpu-compare/apple-m4-max-gpu-40-core-vs-apple-m3-max-gpu-40-core); flopper |
| Apple M5 Max (40c) | M4 Max +≈20% graphics | ≈3x | [PetaPixel](https://petapixel.com/2026/03/03/apple-debuts-m5-pro-and-m5-max-chips-for-demanding-pro-workflows/), [Apple](https://www.apple.com/newsroom/2026/03/apple-debuts-m5-pro-and-m5-max-to-supercharge-the-most-demanding-pro-workflows/) |
| Apple M2 Ultra | 27.2 | 4.2x | flopper |
| RTX 4070 / RTX 5070 | 29.2 / 30.8 | 4.6 / 4.8x | NVIDIA compare (5,888 × 2 × 2.48; 6,144 × 2 × 2.51) |
| AMD RX 7900 XTX | ≈30.7 single-issue (61.4 dual issue) | 4.8x | AMD spec (6,144 SP, 2.5 GHz); the page timed out, values from the known spec |
| RTX 5080 | 56.3 (10,752 × 2 × 2.62) | 8.8x | NVIDIA compare |
| RTX 4090 | 82.6 (16,384 × 2 × 2.52) | 13x | NVIDIA compare |
| **RTX 5090** | **104.9** (21,760 × 2 × 2.41) | **16x** | NVIDIA compare; [Tom's Hardware](https://www.tomshardware.com/uk/tag/rtx-5090) |

**Caveats. This shader is not bound by FLOPs.**
- **It is register-bound.** Per-ray arrays "run a hundred times below its arithmetic" (GAME_SPEC §19, Stage 21), and
  one more field costs 0.1 ms (`optics_pixel.glsl:72-74`).
- **It is divergence-bound** (the 2x32 groups).
- **It pays per dispatch.** A barrier or a change of pipeline costs about 1.2 ms on Metal (`optics_compute.cpp:681-684`).
- **The TFLOPS overstate real throughput.** NVIDIA's dual-FP32 (Ampere and later) and AMD's dual issue inflate them
  for mixed integer and float code.
- **A closer proxy** is path tracing without hardware RT. Blender Open Data averages: RTX 4090 about 10,880 against
  M4 Max about 5,200, so about 2x where TFLOPS says 4.5x
  ([9to5mac](https://9to5mac.com/2024/11/17/m4-max-blender-benchmark),
  [wccftech](https://wccftech.com/apple-m4-max-chip-belender-benchmarks-against-rtx-4090/)). Those include OptiX,
  which uses RT cores the pass cannot.
- **Planning range:** a 5090 is about **5 to 15x** the M3 Pro for this pass. Calibrate on real hardware.

**"The strongest GPU a player will reasonably find."** The Steam survey, November 2026
([Steam](https://store.steampowered.com/hwsurvey/videocard/)):
- the top five: RTX 5070 3.91%, RTX 3060 3.74%, RTX 4060 Laptop 3.61%, RTX 4060 3.44%, RTX 3050 3.26%;
- the top end: **RTX 5090 0.43%**, RTX 4090 0.71%, RTX 5080 1.84%, RTX 4080 / 4080 SUPER 0.67 / 0.62%, RX 7900 XTX 0.42%;
- integrated: Iris Xe 1.77%; Radeon integrated entries about 3.4% together (780M 0.33%).

So MAX should target **the RTX 5090 or 4090 class**: about 80 to 105 TFLOPS and 24 to 32 GB. The median player is an
RTX 3060 to 5070, which is HIGH to ULTRA by FLOPs and probably HIGH in practice. A real share of players sit at LOW.
"The framerate limitations" should mean the display's refresh, capped at 120 (GAME_SPEC §19). On 4K at 144 to 240 Hz
the frame budget shrinks, so MAX should be held by the governor, not fixed.

**Godot 4.7 compute, by platform:**
- Forward+ and Mobile use Vulkan, Direct3D 12 or Metal, and support compute. Mobile carries "a performance penalty
  on older devices".
- Compatibility (OpenGL, WebGL) has neither compute nor RenderingDevice
  ([renderers](https://docs.godotengine.org/en/4.7/tutorials/rendering/renderers.html)).
- The project uses Forward+ (`engines/godot/project.godot`: `config/features=("4.7","Forward Plus")`).
- Web export in 4.7 is still WebGL 2 through Compatibility
  ([Cinevva on 4.7](https://app.cinevva.com/news/2026-06-19-godot-4-7-released), a secondary source). A community
  WebGPU fork of 4.6.2 with compute exists but is unofficial ([godotwebgpu](https://github.com/dwalter/godotwebgpu)).
- **So:**
  - web gets OFF only;
  - a desktop forced to Compatibility (old GPUs) gets OFF only;
  - every RD backend can run LOW and up;
  - D3D12 and Vulkan compile times on Windows are unmeasured. Godot's shader baker exports Vulkan and D3D12 on
    Windows, and Vulkan and Metal on macOS (pipeline-compilations page).

---

## 4. How other real-time path-traced or spectral apps expose quality

- **Progressive accumulation with adaptive sampling** (Blender Cycles): a noise threshold (adaptive sampling), max and
  min samples, a time limit, and a denoiser. A pixel stops when its estimated noise is under the threshold. Our
  `TARGET` and `SETTLED_POINTS` are that design (noise per pixel on the eye metric, `optics_pixel.glsl:6655`). The
  Cycles sampling manual page refused automated fetch (403):
  https://docs.blender.org/manual/en/latest/render/cycles/render_settings/sampling.html. The design doc should cite it
  after a manual check.
- **Named presets over a few groups** (Unreal scalability levels Low to Cinematic, and Godot's project quality
  settings). Each preset sets several cvars; specialization constants are recompiled per change, with an ubershader
  to hide the stall ([Godot pipeline compilations](https://docs.godotengine.org/en/4.7/tutorials/performance/pipeline_compilations.html)).
  Lesson for us: a tier change in-game will stall on a FULL/LEAN switch, so show OFF while the other variant compiles.
- **Dynamic resolution held to a frame budget** (Unreal; §2.4). It moves the resolution freely between a min and a
  max, not in fixed steps.
- **Fixed upscaler modes.** FSR2: Quality 1.5x, Balanced 1.7x, Performance 2.0x, Ultra Performance 3.0x; expose them in
  that order (gpuopen, above). Godot's 3D scaling offers 0.5 to 2.0 with bilinear, FSR1 or FSR2, 3D only (§2.3).
- **What this project already has that those lack:**
  - a content-keyed history (no reprojection ghosting by design, GAME_SPEC §12.2 item 4);
  - "settling yields to motion" budgets;
  - a float64 truth of the same source.

  The knob should keep these and add ceilings, not replace them with per-frame sample counts.

---

## 5. Measurement method for each tier

**Plays and benches (all exist):**
- `data/plays/cost.json`: marks settled, carry, pour, rest, stir, fast (600x), infrared, plus `play.gd`'s 10-frame
  restart (`engines/godot/tools/play.gd`; `make pass-cost`, `Makefile:230-233`).
- `data/plays/tubes.json`: Le Chatelier's bench, seven tubes, three in the 80 C bath (TDD_114's stood-tubes scene).
- `data/plays/viewer.json` (probe and viewer, Stage 42) and `thermal.json` (the relay and LWIR).
- `mercury.json`, `complexes.json`, `nested.json`: the legs (reflections) and groups.
- `layers.json` (strata, Stage 127) and `prism.json` (dispersion and cuts).
- `lamps.json` (line spectra, the `LEAST_BATCH` floor).

**What to record, per tier, per mark, three runs, on a quiet machine:**
- The frame's median, p95 and worst (`played()`), and `LAB_PLAY_SERIES=1` for each frame's CPU split (ui, scene,
  pass, paint: `chem_lab.cpp:565-576`).
- The restart's 10 frames, as the validity check. A run where they cost what a settled frame costs "has measured
  nothing" (`TDD_96:385-390`).
- **Settle time:** frames until the screen's total ask is 0. The `asked_` buffer already holds it on the GPU
  (`optics_compute.cpp:604-609`); read it back for measurement only, a frame late.
- GPU memory allocated, and the first-compile seconds for each code variant, run cold and then cached. The cold
  windowed run needs a longer `perl alarm` (TDD_127:92-93, TDD_133:90).
- The CPU floor: the same play headless, which runs no pass.

**Accuracy per tier** (the eye metric; visible means above 8, `colour.hpp` `EYE_VISIBLE`):

| Check | What it is | What it shows |
|---|---|---|
| **O4 against the tier's own truth** | The GPU's settled picture held to the reference compiled with the tier's knobs (§1.5), through `optics_parity` and `optics_compare` (`optics_reference.cpp:2296`; `make screenshots`; `LAB_SHOT_PARITY` on a play, `chem_lab.cpp:299-306`). | Whether the GPU implements the tier. It must hold as today: 0 visible. |
| **The tier against the full truth** | The same comparison against today's truth. Scaled tiers: the upscaled picture against the native truth. | The tier's visual cost: covered pixels, % visible, the worst, and the mean. `LAB_O4_PRINT=1` for the worst pixels. |
| **In motion** | `chem_tool study frames` (the reference's frames, CPU, per tier) on the cost bench and the prism demo, laid out as GAME_SPEC §12.2's tables. | Visible pixel-frames, persistent runs (6 frames or more), points per pixel per frame, wasted points, settle time. |
| **The eye** | The user's blind palette and scene test (GAME_SPEC §12.2, Acceptance) for the default tier at least, and a side-by-side for LOW and OFF. | The user's verdict, per the "judge colour by eye" memory. |

**The hardware matrix:**
- the user's M3 Pro, which defines HIGH;
- ideally a low machine (M1, or Iris Xe or 780M under Vulkan or D3D12), a mid one (RTX 3060 to 5070) and a top one
  (RTX 4090 or 5090).

The top end probably needs a cloud Windows or Linux GPU with a real display context, since headless runs no pass.
Report each tier's numbers in a TDD phase table like `docs/TDD_33_FAST.md:110-132`.

---

## 6. Open questions for the design doc

1. Should leg 2's deferral while moving (HIGH) count as a quality change? The settled picture is unchanged, but the
   first frames after motion lack inner reflections.
2. Render scale means re-plumbing the 1920x1080 constants (§1.4). Is that one stage of its own, ahead of the tiers?
3. Should OFF draw vessels from flat swatches alone, or from empty-glassware pictures captured ahead plus a flat
   liquid?
4. Should a tier switch in-game that crosses LEAN and FULL show OFF placeholders during the compile, or be allowed only
   from the menu or at restart?
5. A Metal GPU timer: if `capture_timestamp` still returns nothing on 4.7, the governor works from vsync misses alone.
