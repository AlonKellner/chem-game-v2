# TDD 221: What the close-up costs, and a kept beam's parts read apart (Stage 221)

GAME_SPEC §12.3 (The beams' pixels are stepped first by a lean pass; A kept beam's parts are read apart), §18 (O37).
The roadmap's T-GPU-4 (Le Chatelier's bath seen close) and T-GPU-5. The user, 2026-12-06: "Profile the 20 ms first";
"find why the listed pixels cost so much"; "Confirm it with the Metal tools, then fix it"; on the fix, "Corrections
across lanes (Recommended)".

**The pictures do not move** beyond rounding: the parts are the same arithmetic, summed in another order (O37). Every
digest, record and session as it was (the optical pass is the screen's alone).

## 1. Where the time goes

Measured on the GPU (M3 Pro, Metal, windowed). The play is `data/plays/tubes.json` up to its `close` mark: Le
Chatelier's bath zoomed 1.25⁸, held there for 360 frames (`build/close.json`). Ungoverned at the governor's floor
(`LAB_GOVERNOR=0 LAB_RAY_POINTS=30000`), each pass timed by a stall after it (`LAB_PASS_TIMES=1`, a `PT` line a
frame). Settled frames (the corners under 2 ms), ms a frame:

| screen | corners | lean pass | full pass | meter | pixels listed |
|---|---|---|---|---|---|
| 0.6 | 0.3 | 3.6 | **56.8** | 0.6 | 275 + 1,698 |

The full pass reads some 2,000 pixels and costs 57 ms; the lean pass reads 125,000 and costs 3.6. It is two dispatches
(the lists without groups, then with), run one after the other: a change of pipeline orders them.

**What it is not** (each a knob in the host, kept for diagnosis; §4):

| experiment | knob | full pass | so |
|---|---|---|---|
| the beam read at one call site in `step_pixel` (the shaders 3.6 / 2.72 MB → 2.30 / 1.77 MB) | (kept: it is the source now) | 57 → 57 | not the code's size |
| the working groups spread over the cores, a group in every 16 | `LAB_FULL_SPREAD=16` | 55.7 → 56.0 | not where groups run |
| 16 groups each stepping the first group's pixels | `LAB_FULL_SAME=16` | 5.4 (one) → 5.0 (16) | not contention between groups |
| the list dealt as cards (entry e to group e mod G) | `LAB_FULL_DEAL=1` | 56.7 → 54.4 | not costly neighbours sharing a group |
| the lists' first groups alone | `LAB_FULL_GROUPS=k` | 1: 5.3, 16: 45.8, all: 54.7 | the cost grows with the slowest groups found |
| a pixel's batch at most k bands | `LAB_BATCH_MOST=k` | 16: 55.0, 4: 30.9, 0: 7.0 | **the cost is the batch** |

**The cause: latency, a pixel's batch run serially on one lane.** On the CPU (the same source;
`test_listed.cpp`, `LAB_LISTED_STUDY`) the slowest listed pixels take 16 bands, each with its correction's ray, and
each band reads its wall and colour step by step: 350 to 720 µs a pixel on a CPU core. On the GPU one lane runs it all
while its group's other lanes wait, and the GPU is near idle around it (about 30 groups in flight). Counted on the GPU
(`LAB_COUNT=1`): the full pass reads 62,000 band parts a frame (a pixel's most 20 on average, 133 steps).

**Confirmed with Instruments** (Xcode's `xctrace`, 'Metal GPU Counters', attached to the running game:
`wip/stage-221/attach.sh`). The shader timeline (`metal-shader-profiler-intervals`) shows the full pass's two
dispatches as the frame's two long intervals, one after the other; its shader list gives each pass's code size (the
table's first row); the spill events record up to 4.4 KB spilled per command buffer, so the long serial batch also
waits on memory. Per-PC samples stay empty when exported from the command line.

Stage 201's "close-up 52 → 13.3 ms" (`docs/TDD_201_LEAN_PASS.md` §4) does not reproduce: its own commit measures
57 ms at the close mark. No regression since; the figure is corrected there.

## 2. The parts read apart: the parts pass and the finishing pass

A kept beam's read is a sum over its bands' parts (`beam_read`): each part's light (`beam_band`: its walls and colours
step by step) and, for one in four (or every one where rays part), its correction's ray (`beam_correction`). Each part
is independent of the others. So the full pass no longer reads them:

- **The full pass puts each part in a list** (`part_put`, `OPTICS_CORRECTIONS_APART`): where it is (the pixel's path,
  the place), the band (its ends and the wavelength), its weight, the beam's slot, the correction's stride. A pixel's
  parts are chained (each names the one before), and its estimate so far, less the parts, waits in a pending record
  (`corrections_pending`). Its history is not yet taken.
- **The parts pass** (`CORRECT`, `CORRECT_GROUPS`: the source with `OPTICS_CORRECTION_PASS`), dispatched indirectly
  over the list, a thread a part: the part's light, plus its correction, times its weight.
- **The finishing pass** (`FINISH`, `OPTICS_FINISH_PASS`), a thread a pending pixel: its parts summed back along
  the chain, added to its estimate, its history taken (`history_take`, the step's own arithmetic, one function now),
  its state stored and its colour shown.
- **Read in place, as before**: a part of a sensor's display (relay ≥ 0); a beam traced this frame (it is in the
  thread's registers, not the pool); the lean pass; a part past the list's room (131,072 parts, 65,536 pixels
  pending). `LAB_APART=0`: none apart.
- One buffer (`jobs_`, binding 26, 5 MB): the three dispatches' arguments, then the parts (six vec4s each) and the
  pending records.

**On the CPU** the frames read the parts apart where asked (`OpticsFrames::apart`): each pixel's parts kept aside,
then read and taken in a finish as the GPU does (`parts_finished`, in `optics_pixel_host.inc`). O37 holds such frames
to frames read in place.

## 3. Measured

The close mark (as §1), back to back, `wip/stage-221/apart.sh`:

| ms a frame | full pass | parts + finish | the frame |
|---|---|---|---|
| parts in place (`LAB_APART=0`) | 56.8 | | 69 |
| parts apart | **7.4** | 10.9 | **37** |

Frames that re-key (a lab step, the corners over 2 ms) still cost some 38 ms in the full pass: beams traced again, a
separate cost (§6).

`make pass-cost` (`data/plays/cost.json`; ms a frame, the play then every history started again; `wip/stage-221/cost_on.txt`,
`cost_off.txt`):

| mark | in place | apart | in place, again | apart, again |
|---|---|---|---|---|
| settled | 6.73 | 6.95 | 6.90 | 5.37 |
| carry | 6.99 | 6.94 | 6.90 | 6.92 |
| pour | 8.02 | 8.35 | 14.44 | 14.48 |
| rest | 8.01 | 8.25 | 13.40 | 13.71 |
| stir | 6.93 | 7.00 | **26.20** | **6.86** |
| restart | 6.90 | 6.86 | 11.78 | 8.47 |

Nothing slower beyond the runs' noise; the stir after a restart, where every pixel corrects, 26 → 7 ms.

**O4** (`make screenshots`, the GPU's settled picture against the truth): mark for mark the same with the parts apart
and in place (`LAB_APART=0`); the few visible pixels at some marks are main's (`docs/TDD_215_ONE_SURFACE.md`: 3_pour_panel
8, 14_held 5, 4_boiling 1, 4_infrared 1, 7_chosen 1).

## 4. The knobs kept for diagnosis

In the host (`optics_compute.cpp`), each for timing alone (the picture is not held where it is set):
`LAB_PASS_TIMES` (each pass's time, the lists, the parts), `LAB_COUNT` (the band parts and steps read), `LAB_APART=0`,
`LAB_FULL_SPREAD`, `LAB_FULL_SAME`, `LAB_FULL_DEAL`, `LAB_FULL_GROUPS`, `LAB_BATCH_MOST`, `LAB_TRACE_MOST`,
`LAB_LEAST_BATCH`, `LAB_DUMP_SPIRV` (each pass's SPIR-V). On the CPU: `test_listed.cpp` (`LAB_LISTED_STUDY`), what each
pixel stepped in full did and cost (`OpticsFrames::study`, `ray_points`).

**Instruments' traps**: launching Godot under 'Metal GPU Counters' hung at the trace's save (94 minutes, holding the
GPU's lock); attaching to the game once it is at its mark, with a time limit, saves.

## 5. Invariants and tests

- **O37** (`lab::check_O37`, `test_apart.cpp`): frames whose kept beams' parts are read apart are, pixel for pixel,
  state and colour, the frames read with them in place, to a relative 1e-12 (a sum's terms in another order):
  settled, at a change of colour alone (716 corrections traced in the frames after it), and every fourth frame of the
  cost play to its rest mark; both with the lean pass first, as on the GPU. Self-test: parts read apart without their
  corrections' rays (`apart(true, true)`) fire it.
- O35, O36, O12 and the rest of the optics' checks unchanged: the CPU's source now compiles the parts' branch
  (`OPTICS_CORRECTIONS_APART`) everywhere, reading in place where it is not asked.
- O4 as §3.
- **The shader's budget** (Stage 242's `tools/shader_budget.json`, written again at the merge): code lines 6,540 →
  6,628 (the parts' branch in `beam_read`, `History` and `history_take`), functions 264 → 265 (`history_take`), its
  per-thread globals 31 → 35 (`correction_beam`, `correction_share`; `count_parts`, `count_steps` for `LAB_COUNT`);
  `step_pixel` written out 1,071,844 → 292,656 (its beam read at one call site). On the CPU each part begins with
  its globals as declared where the frames keep them fresh (`OpticsFrames::fresh`), as the parts pass's invocation
  does; O37 is held so.

## 6. Open

- **The parts pass costs 10.9 ms** at the close mark, its two lists one after the other. A part's correction could be
  a job of its own, apart from its light.
- **Re-keyed frames**: some 38 ms of the full pass is beams traced again at a lab step (T-GPU-4's remainder).
- Stage 233 (in progress elsewhere) changes `step_pixel`'s state and `shown()`: the finishing pass loads and stores
  what the step does, and follows it at the merge.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 1 | Each pass timed on the GPU (`LAB_PASS_TIMES`); the CPU's study of the listed pixels (`test_listed.cpp`) | done |
| 2 | What it is not: code size, placement, contention, neighbours (§1's table) | done |
| 3 | The cause shown (`LAB_BATCH_MOST`) and confirmed with Instruments | done |
| 4 | Corrections apart (first), then whole band parts apart: the parts pass and the finishing pass | done |
| 5 | O37 on the CPU, its self-test | done |
| 6 | The user's sign-off ("Passed, land it", 2026-12-06) | done |
