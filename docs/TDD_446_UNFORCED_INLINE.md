# TDD 446: the optical pass's Metal source without SPIRV-Cross's forced inlining (Stage 446)

The user, 2026-12-12: "perhaps there are ways to improved the shader compile times significantly". After TDD 436 §6
(each pass's size cut call site by call site, the profile now flat).

GAME_SPEC §12.3. **In short:** no behaviour of the lab changes, so every digest, record and session stays as it was;
the per-pixel source is not touched. The Godot host gives Metal the passes' source with most functions no longer
inlined by force. Every pass's cold compile on the clock went **76 → 22 to 29 s**, the same day and machine (Stage 436's
48 to 52 s were a quiet machine's), with the GPU's frames as they were.

## 1. What was found

Godot's Metal driver turns a pass's SPIR-V into the Metal Shading Language with SPIRV-Cross, and SPIRV-Cross writes
every function `static inline __attribute__((always_inline))`. Metal's front end (the source to AIR, "the library")
then writes out each call where it is made, as TDD 435 §1 found by the passes' sizes, before its back end (AIR to the
GPU's code, "the pipeline") does its own inlining.

Each pass's Metal source (`tools/pass_compile.py --dump`, then `spirv-cross --msl`) was compiled with Metal's own
runtime compiler (`MTLDevice.makeLibrary(source:)`, `makeComputePipelineState`, a source made new each time so that
nothing is cached), one pass at a time, 2026-12-13:

| Pass | Forced: the library, the pipeline | Left to the compiler: the library, the pipeline |
|---|---|---|
| BEAMS_GROUPS | 16.8 s, 7.7 s | 1.5 s, 6.9 s |
| SCREEN | 9.1 s, 8.6 s | 1.0 s, 8.7 s |
| RELAY | 10.6 s, 5.7 s | 1.3 s, 5.5 s |
| BEAMS | 9.8 s, 5.7 s | 1.3 s, 5.6 s |
| CORRECT_GROUPS | 9.9 s, 4.6 s | 0.9 s, 4.2 s |
| **All 14, summed** | **117 s** | **54 s** |

- **The front end's time is almost all the forced inlining** (BEAMS_GROUPS's library 16.8 → 1.5 s). The back end's is
  the same either way (BEAMS_GROUPS's pipeline 7.7 → 6.9 s): it inlines as it would have, and the GPU's code differs
  little (§3).
- **SPIR-V's own word for it is not read.** SPIRV-Cross writes `always_inline` for a function marked `DontInline` too
  (every function so marked: the same source), and reads no option for it. So the host rewrites the source where Godot
  keeps it.
- **Only the large functions matter** (the same compiler, SCREEN and BEAMS_GROUPS, a function's body by its lines):

| Kept forced: bodies of at most | SCREEN | BEAMS_GROUPS |
|---|---|---|
| none (every function left) | 9.8 s | 8.3 s |
| 10 lines (119 and 114 functions kept) | 8.9 s | 7.8 s |
| 80 lines (258 and 249) | 9.5 s | 7.6 s |
| 150 lines (283 and 268) | 11.6 s | 9.1 s |
| 300 lines | 13.8 s | 11.4 s |
| every function (as SPIRV-Cross wrote it) | 18.0 s | 22.9 s |

## 2. The design

- **`native/hosts/godot/msl_unforced.hpp`** (the standard library alone):
  - `locate` reads the bytes `RenderingDevice::shader_compile_binary_from_spirv` returns, a `RenderingShaderContainer`
    in Metal's format (Godot 4.7: `drivers/metal/rendering_shader_container_metal.h`). It checks the container's magic,
    format (`0x42424242`) and one stage. For one stage, the container ends with the stage's header, its code (the
    source, zstd's or as it is) padded to four bytes, and Metal's `StageData` (its source's SHA-256 and size, no library
    compiled ahead).
  - `unforced` leaves to the compiler every function whose body is longer than `KEEP_LINES` (80). A body not laid out
    as SPIRV-Cross lays it out keeps its attribute.
  - `rebuilt` makes the container again, with the new source uncompressed, its size and its SHA-256 (the driver's
    cache key).
- **`optics_compute.cpp`'s `unforced_bytecode`** decompresses with Godot's zstd and hashes with Godot's SHA-256.
  - A container not as read, a hash that is not its source's, or a source with nothing to unforce gives nothing.
  - `compile` makes the shader from the new container (`shader_create_from_bytecode`), and from the SPIR-V as before
    wherever it gives nothing or the shader is not made. On Vulkan (the Linux and Windows smokes) nothing is read as
    Metal's.
- **The corners' passes** (CORNERS, CORNERS_GROUPS) keep every function forced. Left to the compiler they ran 0.1 to
  0.3 ms slower in the carry (§3), and forced they compile in 5 and 13 s, under the beams' passes on the clock.
- **The knobs:**
  - `LAB_MSL_FORCED=1`: every pass as before (A/B in one tree; `pass_times.py --base` swaps the per-pixel source
    alone, not the host).
  - `LAB_MSL_KEEP=n`: the lines kept forced (0: none).
- **`LAB_COMPILE_TIMES`** says each pass's functions unforced, and `tools/compile_cost.py` reads both the new line and
  the old one (a base's).

## 3. What was measured

**The cold compile on the device** (`make compile-cost`, the tree, every pass cold, four side by side; the machine
not quiet, another session's builds):

| Run | On the clock | Summed | BEAMS_GROUPS | SCREEN |
|---|---|---|---|---|
| `LAB_MSL_FORCED=1` (as before) | 76 s | 253 s | 61.0 s | 34.5 s |
| every function left to the compiler | 22 s | 87 s | 15.2 s | 12.0 s |
| bodies of at most 80 lines kept | 29 s | 105 s | 16.3 s | 11.6 s |

**The GPU's frames** (`make pass-times SECONDS=30`, `data/plays/cost.json`, each pass ended and waited for: ms a
frame, a mark's median; the tree turn about with `LAB_MSL_FORCED=1`, two turns each; the passes' sum):

| Mark | Forced | Every function left | Bodies of at most 80 lines kept |
|---|---|---|---|
| settled | 5.37–5.78 | 4.99–5.10 | 5.44–5.61 |
| carry | 7.70–8.21 | 7.76–7.90 | 8.06–8.28 |
| pour | 16.46–16.86 | 16.25–16.41 | 16.45–16.52 |
| rest | 57.07–59.77 | 54.20–58.03 | 55.42–58.95 |
| stir | 21.80–22.01 | 22.09–22.43 | 21.64–22.02 |
| fast | 7.68–8.01 | 8.26–8.30 | 7.94–8.02 |
| infrared | 3.87–4.22 | 4.05–4.07 | 4.21–4.35 |
| restart | 9.14–9.65 | 9.12–9.18 | 9.96–10.07 |

- **Every function left to the compiler:** the screen's pass was slower in every mark, by 0.04 to 0.13 ms (5 to 14 %),
  and the meter and exposure by 0.02 to 0.04. With bodies of at most 80 lines kept, the screen's pass was as before
  (stir 0.80–0.84 against 0.87; pour 0.54–0.56 against 0.58–0.65).
- **The corners' pass**, left to the compiler, was 0.1 to 0.3 ms slower in the carry in both sets (1.46 to 1.69 against
  1.31 to 1.43). It keeps its forcing (§2).
- **The parts' passes' "apart"** moved either way between the sets (restart 5.3 to 5.9 ms in each), as the machine
  does.

**The final set** (the stage as it lands: bodies of at most 80 lines and the corners' passes kept forced; main merged
with Stage 442; three turns each, 2026-12-13 20:15):

- **The cold compile:** 28 s on the clock, 101 s summed (BEAMS_GROUPS 16.2 s, BEAMS 14.5, SCREEN 13.6, RELAY 12.0,
  CORNERS_GROUPS forced 11.5).
- **The frames:** every mark's sum overlaps the forced one's range:

| Mark | Forced | Stage 446 |
|---|---|---|
| settled | 5.35–5.81 | 5.40–5.77 |
| carry | 7.98–8.24 | 7.36–8.00 |
| pour | 16.46–16.61 | 15.98–16.51 |
| rest | 55.32–57.40 | 50.06–56.67 |
| stir | 21.58–21.81 | 21.47–21.60 |
| fast | 7.58–7.92 | 7.71–7.84 |
| infrared | 3.75–4.15 | 4.05–4.19 |
| restart | 8.82–9.54 | 9.17–9.28 |

- **By pass**, one is apart: the full pass in the stir is faster, 10.91–11.20 ms against 11.67–11.82. The screen's
  pass is 0.03 to 0.08 ms slower in the infrared (0.79–0.80 against 0.71–0.76) and as fast or faster elsewhere.
- **`make screenshots`:** O4 within the record, 15 shots, 24 pixels visibly off, 38 recorded.

## 4. Tests

- `native/tests/game/test_msl_unforced.cpp` (lab_tests):
  - A container laid out as Godot 4.7's Metal driver writes one compute stage is located (its code, flags, sizes,
    hash), its source unforced (by the lines kept, 0 none), and made again: everything before the stage as it was, the
    new source, its size and hash.
  - A zstd stage is found by its sizes.
  - Another driver's format, two stages, a library compiled ahead, sizes that disagree, an unknown compression, a
    wrong magic or a cut code give nothing.
- `compile_cost_self_test` reads a line with the functions unforced and one without.
- On the device: `make compile-cost` (the passes cold, §3), `make pass-times` turn about with `LAB_MSL_FORCED=1`, and
  `make screenshots` (O4: the settled pass against the truth, held to `bench/o4/screenshots.json`).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 446.1 | The cause found: SPIRV-Cross's `always_inline`, measured pass by pass with Metal's runtime compiler | built |
| 446.2 | `msl_unforced.hpp`, the host's `unforced_bytecode`, `LAB_MSL_FORCED`; the device's compile and frames measured | built |
| 446.3 | Bodies of at most 80 lines and the corners' passes kept forced; measured again; screenshots; main merged (442) | built |
| 446.4 | The user's look | |

## 6. Open

- **The rewrite reads Godot's container format** (`RenderingShaderContainer` version 2, Metal's format version as of
  Godot 4.7). Another Godot that lays it out otherwise gives nothing to `locate`, and the passes compile as before.
  `make compile-cost` would show that as the old seconds (each pass's "0 functions unforced" under `LAB_COMPILE_TIMES`).
- **A function's lines are a proxy** for what its forced inlining costs the front end: its calls' count matters too.
  80 was chosen from SCREEN and BEAMS_GROUPS alone (§1).
