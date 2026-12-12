# TDD 352: the cold compile cut (Stage 352)

The user, 2026-12-09:

> One other thing I want to start considering is the shaders compilation time. It's way too long right now, at times I
> need to wait over 5 minutes just to start playing with the up to date shaders.

GAME_SPEC §12.3 (O37), §12.7 "Seen while compiling"; the plan's L-track (`docs/roadmap/REDESIGN.md`), after TDD 259 §4
and §5.

**In short:** no behaviour of the lab changes, so every digest, record and session stays as it was. What changes is how
long the GPU's passes take to compile on a cold start, and which pass traces a correction.

## 1. What was found (TDD 259 §4)

TDD 259 timed the cold compile with one function stubbed at a time. Two full passes take most of it: BEAMS (152 to
172 s) and BEAMS_GROUPS (205 to 255 s), 243 to 294 s in all on two threads. With `beam_correction` stubbed, they
compile in 57 and 59 s, and all thirteen passes in 95 s.

The full passes carried their own copy of the corrections' tracing. Since Stage 221, the parts passes (CORRECT,
CORRECT_GROUPS, compiled in 10 to 23 s) trace a kept beam's corrections, so the full passes needed that copy only in
three cases:

1. The parts passes were not compiled yet (`params.apart == 0`).
2. A sensor's display, whose parts are never put apart: FINISH does not add a display's light.
3. A part with no room: the GPU's list was full (393,216 parts, 65,536 pixels pending), or the beam had no record.

Since Stage 349, a body whose passes are not ready is drawn flat, so nothing becomes invisible if the full passes wait
for the parts passes (case 1).

## 2. The design

- **The full passes are compiled without their own corrections' tracing.** The per-pixel source has a define,
  `CORRECTIONS_IN_PLACE`, true by default. The host compiles BEAMS and BEAMS_GROUPS with it false. Where a part cannot
  be put apart, its band's light is read without a correction, and the part is not counted as one
  (`corrections_taken`), so the pixel's history takes its bands as points and asks again.
- **Every correction is traced by the parts passes, including a beam's first.** Before, a beam traced and kept in this
  frame had its parts read in place (`correction_beam = beam_kept`, -1 for a beam just traced). Now it is read apart
  from the record it was just written to (`beam_kept >= 0 ? beam_kept : beam_record`). O37 found this: the first cut
  dropped 16 corrections over the pour play, every one a beam traced that frame.
- **A rectangle's passes are ready only with its parts passes.** `OpticsCompute::rays_built(groups)` also needs CORRECT
  (or CORRECT_GROUPS) and FINISH. Until then, the host leaves the rectangle to the screen's pass (`plain`), and the
  screen draws its bodies flat (Stage 349, O38).
- **The compile order puts the cheap passes first:** SCREEN, RESAMPLE, METER, EXPOSE, CORNERS, BEAMS_LEAN, FINISH,
  CORRECT, BEAMS, CORNERS_GROUPS, BEAMS_GROUPS_LEAN, CORRECT_GROUPS, BEAMS_GROUPS. A bench with no grouped body is
  drawn in full once BEAMS is compiled.
- **`LAB_APART` is retired.** It turned the parts apart off (Stage 221's A/B). Without parts apart, the full passes
  would now trace no correction.
- **The CPU's frames read as the GPU reads.** `optics_pixel_host.inc` defines `CORRECTIONS_IN_PLACE` as
  `!parts_frames`. `parts_frames` is set for a pixel read by its own rays in frames that read parts apart, a display's
  pixel included. O37 compares those frames to the frames read in place (every correction traced where it is), so
  the frames the GPU reads are held to the frames with every correction traced.

## 3. What the fallback costs

- **A sensor's display traces no correction at all**, in place or not. Measured on the camera of `test_lwir.cpp` (a warm vessel and a hot face in its frame), settled: 0 corrections in place, and
  the display read as the GPU reads it is the display read in place, bit for bit, settled to its truth (O25). Held by
  a test.
- **No room:** the close-up, the heaviest mark, reads 62,000 band parts a frame on the GPU (TDD 221 §1), a sixth of the
  list's 393,216. A part past the room is read without its correction and asks again, so a pixel settles later rather
  than off its truth. Not reached in the plays measured.

## 4. What was measured

### The passes' size (`make shader-profile`, `tools/pass_budget.json`)

| Pass | Written out, before | After |
|---|---|---|
| BEAMS | 1,620,298 | 1,153,104 |
| BEAMS_GROUPS | 2,060,367 | 1,373,139 |

### The cold compile on the M3 Pro (`make compile-cost BASE=stage-349`)

Both sides cold, the same machine, one after the other, two passes side by side (as the game compiles them). A
loaded machine (load 16 to 20: the SCREEN pass took 28 to 35 s, 17 s on a quiet one in TDD 259):

| Pass | Stage 349 | Stage 352 |
|---|---|---|
| BEAMS_GROUPS | 416.0 s | 164.7 s |
| BEAMS | 330.4 s | 150.8 s |
| SCREEN | 27.9 s | 34.6 s |
| CORRECT_GROUPS | 30.9 s | 30.4 s |
| CORRECT | 23.2 s | 22.2 s |
| The other eight | 37.0 s | 38.8 s |
| **All 13, on the clock** | **507 s** | **256 s** |

Again an hour later, with another session's GPU timing run beside it: Stage 349 538 s, Stage 352 298 s (BEAMS 357.8
→ 177.9 s, BEAMS_GROUPS 445.1 → 164.8 s; the rest the same within the run's noise).

- **The cold compile is cut by 45 to 50 %** on the same machine at the same time. The full passes are 50 to 63 %
  shorter. Neither run was quiet: the base took 507 and 538 s against TDD 259's 243 to 294 s, so a quiet machine
  should come in at about 2 to 2.5 minutes, not the 1.5 the stubs suggested (TDD 259 §4 stubbed `beam_correction`
  everywhere, the parts passes' copy too).
- **The bodies are drawn in full once BEAMS, CORRECT and FINISH are compiled** (the compile order puts FINISH and
  CORRECT before BEAMS). Grouped bodies need BEAMS_GROUPS and CORRECT_GROUPS, the last to finish. Until then Stage
  349 draws them flat.

### Against main, and four side by side (12-12, `make compile-cost BASE=origin/main`)

Merged with main (Stages 353 to 426: Stage 407's lean passes put their parts apart too), measured again against
main's source on the same machine one after the other, then with the compile order changed (below). The passes'
size against main's: BEAMS 1,702,833 → 1,205,870 written out (−29 %), BEAMS_GROUPS 2,144,658 → 1,426,783 (−33 %).

| Pass | main, two side by side | Stage 352, two | Stage 352, four, the full ones first |
|---|---|---|---|
| BEAMS_GROUPS | 349.6 s | 132.4 s | 167.2 s |
| BEAMS | 293.7 s | 134.6 s | 140.7 s |
| SCREEN | 32.6 s | 29.9 s | 42.2 s |
| CORRECT_GROUPS | 22.4 s | 29.7 s | 26.9 s |
| CORRECT | 24.2 s | 16.1 s | 22.0 s |
| The other eight | 28.2 s | 33.7 s | 37.8 s |
| **Summed** | **751 s** | **376 s** | **437 s** |
| **All 13, on the clock** | **424 s** | **212 s** | **167 s** |

- **The order.** On two threads the two full passes, seven tenths of the summed seconds, ran one after the other:
  BEAMS_GROUPS began only once BEAMS's thread was free. Now four compile side by side (`LAB_COMPILE_THREADS`, 2
  before), and the order is SCREEN, BEAMS, BEAMS_GROUPS, then the small ones. The screen's pass is still first, and
  the parts' passes the full ones wait for (CORRECT, FINISH) are done long before them on the other threads. A
  schedule from the two-thread seconds gave 165 s, as measured. Each pass takes a little longer beside three others
  (the screen's 30 → 42 s); the whole is a fifth shorter.
- **Against main: 2.5 times faster.** Neither machine was quiet (other sessions' builds; Stage 316's game window open).

### The CPU's frames (`make pass-ab BASE=stage-349`)

The same bits against stage-349's shader: 228 marks of 13 plays, in double and in single precision. The CPU's
work (instructions retired) is 0.9996 of the base's. The study's frames read parts in place, so this holds that
the in-place path is untouched; O37 holds the apart path (§6).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 352.1 | `CORRECTIONS_IN_PLACE`; the full passes compiled without it; a beam kept now read apart; `rays_built` waits for the parts passes; the compile order; `LAB_APART` retired; the budgets | built |
| 352.2 | The CPU's frames read as the GPU's (`parts_frames`); O37 over the pour play; a display's test | built |
| 352.3 | The cold compile measured against 349's source; main merged, measured against main's; four side by side, the full passes first | built |
| 352.4 | The user's look (2026-12-12: "Approved, land and proceed") | done |

## 6. Tests

- `test_apart.cpp` (O37): frames read apart, now with no correction in place, are the frames read in place, to
  rounding: settled, re-coloured, and through the cost play (a vessel carried, poured, stirred). Its self-test (parts
  read blind) still fires.
- `test_lwir.cpp` (Stage 352): a sensor's display read as the GPU reads it is what it was, bit for bit, and settles to
  its truth (O25).
- `test_flat.cpp` (O38, Stage 349): every body is drawn by a ready pass or flat, for every combination of passes
  ready; the host's readiness now also includes the parts passes.
- ctest `shader_budget` and `shader_compiles`: the budgets re-written (§4).

## 7. Open

- **A part past the list's room has no correction.** It is not counted, so its pixel asks again. A bench that filled
  the list every frame would settle such a pixel off its truth. A count of the list's overflows on the GPU
  (`LAB_COUNT`) would say whether any play reaches it.
- **What is left of the cold compile** is BEAMS_GROUPS and BEAMS, each two to three minutes on a loaded machine,
  side by side. Next by TDD 259 §4's stubs: `trace_body` and `ray_met`, the tracer inside bodies, measured again on
  this source (`make compile-cost STUB=`).
