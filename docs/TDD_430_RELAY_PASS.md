# TDD 430: the cold compile, cut again (Stage 430)

The user, 2026-12-12:

> Perhaps now you can try to improve the GPU test durations and the shader compile times. [...] And perhaps there are
> ways to improved the shader compile times significantly

GAME_SPEC §12.3, §12.7 "Seen while compiling"; after TDD 352 (its §7 "What is left of the cold compile") and TDD 259 §4.

**In short:** no behaviour of the lab changes, so every digest, record and session stays as it was. A sensor's display
whose pixels are read by their own rays (a thermal camera's screen) has its record stepped by a pass of its own, the
relay pass, after the beams' passes. The beams' passes no longer carry a second copy of the tracer for it, and the
cold compile is shorter again.

## 1. What was found

After Stage 352, BEAMS and BEAMS_GROUPS were still most of the cold compile (TDD 352 §4: 141 and 167 s of 167 s on
the clock, four side by side). Metal compiles a pass with every function inlined (SPIRV-Cross), so a pass's compile
grows faster than its size, and each call site of a big function is a copy of it.

Stubbing one function at a time (`make compile-cost STUB=`), on 352's source:

| Stubbed | Every pass ready, on the clock |
|---|---|
| nothing | 164 s |
| `relay_point` | 89 s |

`relay_point` is a sensor display's ray: it is traced through the room by `ray_met`, which calls the tracer inside
bodies (`trace_body`). The beams' passes held that copy for one kind of pixel alone: a display's, stepped after its
own pixel's step (`relay_step`, Stage 46). Within it, `ray_met` also called `trace_body` once more only to start its
search from "nothing met", so each copy of `ray_met` was two of the tracer.

## 2. The design

- **`body_none`.** A `BodyMet` that met nothing, written out once. `trace_body` and `ray_met` start from it, and
  `ray_met` no longer calls the tracer to make one. One copy of the tracer per `ray_met`, not two. The same bits on
  the CPU, in double and in single precision.
- **The relay pass** (`OpticsCompute::RELAY`, the fourteenth; `#define OPTICS_RELAY_PASS`).
  - In a beams' pass (lean or full), a display's pixel is stepped as before. The record's step is left out: the pixel
    is stored stamped negative (`aux.w = -stamp`), its asks not yet summed and nothing shown.
  - The relay pass runs after the full beams' passes, over the rectangles' bounds. It takes the pixels stamped
    negative, steps their records (`relay_slot_at`, `relay_step`), stamps them, sums what they ask for into the rays'
    totals, and shows them, as the beams' pass did.
  - It is dispatched beside the corrections' passes, after their barrier (no barrier of its own where the
    corrections run apart), else after a barrier of its own. It is compiled with groups, as the CPU's frames read
    every scene.
  - A pixel already stepped this run (`abs(aux.w) == stamp`) is not stepped again by a second rectangle's pass.
- **Readiness.** A rectangle's passes are ready only with RELAY too (`rays_built`); where a scene has a display and
  RELAY is not usable, the screen's pass takes everything (`plain`, Stage 197), so its bodies are drawn flat (O38).
- **The compile order:** SCREEN, BEAMS, BEAMS_GROUPS, RELAY, then the small ones, as in 352.
- **The CPU's frames read as the GPU's.** With `fresh` (an invocation's globals as declared: Stage 242), a beamed
  display's record is stepped as an invocation of its own: `globals_fresh()`, then `at(x, y)`. Without `fresh` the
  frames step it in line, as ever; `test_lwir.cpp`'s Stage 352 case holds the two to the bit.

## 3. What was measured

### The passes' size (`tools/pass_budget.json`, written out, against main's)

| Pass | main | Stage 430 |
|---|---|---|
| BEAMS | 1,205,870 | 868,452 (−28 %) |
| BEAMS_GROUPS | 1,426,783 | 923,967 (−35 %) |
| BEAMS_LEAN, BEAMS_GROUPS_LEAN | 318,957 / 318,961 | 207,344 / 207,348 (−35 %) |
| CORNERS, CORNERS_GROUPS | 195,619 / 306,075 | 150,014 / 205,528 (−23, −33 %) |
| CORRECT, CORRECT_GROUPS | 439,849 / 550,305 | 394,244 / 449,758 (−10, −18 %) |
| SCREEN | 550,656 | 505,051 (−8 %) |
| RELAY | none | 326,509 |

(The corners', the corrections' and the screen's are `body_none`'s; the beams' are both.)

### The cold compile on the M3 Pro (`make compile-cost` in each tree, alternating)

Each tree's project as it stands, every pass cold, four side by side; in the order Stage 430, main, main, Stage 430,
on a quiet machine (load 4 to 5):

| Pass | main (two runs) | Stage 430 (two runs) |
|---|---|---|
| BEAMS_GROUPS | 123.6, 125.4 s | 82.2, 83.6 s |
| BEAMS | 103.6, 106.1 s | 69.4, 71.6 s |
| SCREEN | 34.3, 35.5 s | 32.2, 32.6 s |
| RELAY | none | 25.2, 25.4 s |
| CORRECT_GROUPS | 22.6, 23.0 s | 22.1, 22.9 s |
| CORRECT | 15.7, 16.6 s | 16.1, 16.0 s |
| The other eight | 28.6, 28.6 s | 25.5, 25.7 s |
| **Summed** | **328, 335 s** | **273, 278 s** |
| **All, on the clock** | **124, 126 s** | **82, 84 s** |

- **Every pass is ready a third sooner:** 125 → 83 s on the clock. The two full passes are 33 % shorter each; the relay
  pass (25 s) compiles beside them on the third and fourth threads, so it adds nothing to the clock.
- **Summed, the seconds fall less (−17 %),** since the relay pass holds a copy of what left the full passes. The copy
  is compiled once, not twice, and away from the two that set the clock.
- **Less than the stub's cut** (§1: 164 → 89 s, −46 %, on a loaded machine, against −33 % here). The stub took
  `relay_point` out of every pass; here its copy is still compiled, in the relay pass, and the full passes keep the
  rest of what a display's pixel needs.
- A quiet machine: main's 125 s is TDD 352's 167 s measured under load.

### The CPU's frames (`make pass-ab BASE=main WHOLE=1`)

- In double precision, the same bits at every mark: 228 marks of 13 plays.
- In single precision, bench's infrared mark moves, by run: 14 pixels (the worst 1.26 on the eye metric) in one run,
  52 to 53 (the worst 2.34) in two others, none visible. Single-precision CPU frames vary from run to run (TDD 431);
  every other mark is the same bits.
- The CPU's work: 0.9993 to 1.0002 of main's.
- The CPU's fresh frames (the GPU's way) of a display: the same bits as in line (`test_lwir.cpp`), and the thermal
  play's digests with `--fresh` the same as 352's, in both precisions.

### On the GPU

- The thermal play (`make pass-cost PLAY=data/plays/thermal.json`): its frames 6.1 to 6.3 ms, as main's; its pictures
  the same as main's.
- A scratch script (not kept: the GDScript budget is full, 300 of 300): a flask heated over the burner, a thermal camera
  framing the flame, settled, the pass alone held to the truth (O4). Main and Stage 430 give the same numbers: 36,686
  pixels in bodies, the worst 169 at the display's corner, 659 visible. The display shows the flame as main's does;
  the visible pixels are main's as well (§6).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 430.1 | `body_none`: `ray_met` one copy of the tracer, not two; the budgets | built |
| 430.2 | The relay pass: the beams' passes' hand-off, its entry point, its dispatch, readiness, the compile order; the CPU's fresh frames | built |
| 430.3 | Measured: the passes' size, the cold compile against main's, the CPU's frames, the GPU's pictures | built |
| 430.4 | The user's look (2026-12-12: "Approved, land and proceed") | done |

## 5. Tests

- `test_lwir.cpp` (Stage 352's case, O25): a display read as the GPU reads it (fresh frames: now its record an
  invocation of its own) is what it was in line, bit for bit, settled to its truth.
- `test_flat.cpp` (O38): every body drawn by a ready pass or flat; the host's readiness includes RELAY.
- ctest `shader_compiles` (14 passes) and `shader_budget`: the budgets written again (§3).

## 6. Open

- **No screenshot holds a sensor display to O4 on the GPU.** The check above was a scratch script: `screenshot.gd`
  has no room under the GDScript budget. A display framing a flame shows 659 visible pixels against the truth on main
  as on this branch, the worst at the display's corner where its marks are drawn (the hottest and coldest labels
  overlap there). Whether the truth or the pass draws the marks differently is not yet known.
- **What is left of the cold compile:** BEAMS_GROUPS and BEAMS, 83 and 70 s side by side, then SCREEN (32 s) and
  RELAY (25 s). Next by the stubs: what the full passes trace for a pixel itself (`trace_body` within `step_pixel`),
  measured again on this source (`make compile-cost STUB=`).
