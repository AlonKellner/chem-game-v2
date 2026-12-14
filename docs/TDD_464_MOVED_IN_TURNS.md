# TDD 464: pixels whose kept record moved traced again in turns

Stage 464 (GAME_SPEC §12.3, "On the GPU, pixels traced again in great numbers take turns"; R-GPU-5, the 8.33 ms frame;
the user's goal of 2026-12-08, "120 fps if possible"). The user asked for the next heaviest mark (2026-12-14) and, shown
the cause and a throwaway's gain, chose to build it ("Build it, show me"): a change of the picture on the GPU (class C),
none on the CPU.

| Phase | What | Status |
|---|---|---|
| 464.1 | A census of every experiment on main (dc5fb272), ranked by a player's mean frame | Done (§1) |
| 464.2 | The heaviest mark's cause: freezing_point's waiting, its pixels traced again (§2) | Done |
| 464.3 | Drawing coarser (the heap held to a quarter pixel, contents to a quarter): measured, futile (§3) | Done, dropped |
| 464.4 | Pixels whose own record moved traced again in turns on the GPU (§4) | Done |
| 464.5 | The A/B, turns on and off in one build (§5) | Done |
| 464.6 | The user's look | Signed off (2026-12-14) |

## 1. The census

`make census CENSUS_S=60` on main dc5fb272 (Stage 450's merge), each experiment's tutorial at a person's pace, the
governor on, M3 Pro. All marks of all 78 experiments: a mean frame of 6.8 ms, 19 % of frames over 8.33 ms. The heaviest
marks, by a player's mean frame:

| Experiment | Mark | Mean | fps | Rays' budget (mostly) |
|---|---|---|---|---|
| freezing_point | waiting | 18.63 ms | 54 | 300k |
| freezing_ideal | waiting | 16.65 ms | 60 | 300k |
| bell_jar | waiting | 15.86 ms | 63 | 90k |
| siphon | waiting | 15.12 ms | 66 | 150k |
| boiling_point | waiting | 12.64 ms | 79 | 139k |
| thermometer_ideal | waiting | 11.42 ms | 88 | 300k |
| fizz | waiting | 11.07 ms | 90 | 185k |

(An A/B of main before and after Stage 455, turn about, found 455 no cause: freezing_point 18.22 to 18.41, siphon
14.64 to 14.87.)

## 2. The cause: freezing_point's waiting

Each pass waited for (`make pass-times`, the governor off): screen 0.81, corners 3.83, lean 1.34, **full 14.32**,
apart 0.27, meter 0.46; the sum 21.9 ms; some 16,000 pixels listed for the full pass a frame.

`chem_tool study retrace --experiment freezing_point` (every 8th pixel): 238 beams traced again a frame (some 15,000
on the screen), every one because its record held no more. Two test tubes' ice grows steadily, no flicker: the heap
some 0.22 px a compose in the close view (161 to 168 px over the mark), the solid's level rising and the liquid's
falling some 0.015 cm a compose. The geometry moves a fifth of a pixel every frame, so the beams over it are traced
again every frame: a true change, not a drawing's noise. After main's Stage 460 (a graded solution's index bends its
rays) the same pixels are traced again mostly for their **shape** (220 a frame) and for rows (70): the solution's index
follows its temperature, and a body's shape tag holds its index rows.

The governor's budget does not reach them: a beam traced again is the full pass's, whatever the budget; only the
corrections are budgeted. The governor held the budget at its ceiling (300k) through most of the mark, its cuts
bought nothing, and it took them back (Stage 293's judging).

## 3. Drawn coarser: futile

TEMP switches on the heap's hold (Stage 431's `HEAP_HELD_PX`, a 64th) and the contents' grain (a 64th), the retrace study
on each: main 238.4 beams traced again a frame; the heap held to a quarter pixel 237.1; the contents to a quarter 206.9;
both 203.5. The geometry moves past any grain a picture would keep, so no grain helps. Not built.

## 4. The rule

The lean pass (Stage 201) steps a pixel first; a step that misses is listed for the full pass. Now a pixel whose lean
step missed **because its own kept record held no more** (`record_moved`, the step's own: the record's head names
this pixel and holds beams, but what its rays found has moved: its shape, its rows, a light's tag) is listed **in
turns** (`moved_turn` in `native/hosts/godot/optics_compute.cpp`):

- at most `MOVED_A_FRAME` = 4,096 such pixels a frame (some 2 ms of the full pass: a quarter of them, 11,500 fewer,
  bought 5.2 ms, 0.45 µs each), by how many there were the frame before (the ask buffer's fourth pair);
- each at least one frame in `MOVED_STRIDE_MOST` = 4: what it shows is at most three frames behind;
- the frame of a pixel's turn by a hash of its place (Stage 382's `unkept_turn`, now `turn_of`);
- a pixel waiting stores nothing and empties its pending parts (as a miss does: Stage 407).

Stepped at once, as before: a history starting again (its key cleared: a restart, a pass newly compiled), a new
exposure (every pixel shown again), a pixel newly covered or a view panned or zoomed (its record another pixel's: the
rectangles moved), a sensor's display (Stage 430's relay), a pixel whose step missed for its corrections alone. A pixel
waiting is not settled (`unsettled()` counts them).

The CPU's frames have no lean pass of the GPU's and never take turns: every digest, golden and record is as it was
(ctest `lab_tests.pass_digest.*`, `lab_tests.lean.*` pass; `shader_budget` raised by its count: 8,465 lines, 62
per-thread globals). `LAB_MOVED_TURNS=0` turns the rule off, for timing (one build both ways: `make pass-times BASE=`
swaps the shader alone, and a base's shader lacks the flag the host reads).

### What it gives up

Where more than 4,096 own pixels are traced again in a frame, the moving thing's picture is a frame to three behind:
the ice's edges, a fifth of a pixel a frame, under a pixel; a vessel turned in place (a pour) as much behind its turn
(its rectangle stands, so its records stay its pixels'). Under 4,096 a frame nothing waits.

### Built in turns

1. A throwaway, every pixel whose lean step missed at its beam's stub stepped one frame in four: the waiting mark
   18.66 to 14.41/14.24 ms (turn about, governed); but a restart took turns too (its waited frame 27 to 86 ms).
2. The share by the rays' budget, as Stage 382's (8 points a beam): nothing gained on freezing_point (19.80/20.18 to
   18.96/20.85): the governor held its ceiling, where 37,500 beams hold all 15,000 pixels, and its cuts to half held
   them still. Bell_jar 7 %.
3. The cap of 4,096 a frame, keyed on the beam's stub: nothing gained (listed 19,500 to 18,500). The lean step misses
   first at a beam's fan or its corrections, before the stub.
4. Keyed on the step's own decision, a record of the same shape that held no more: a fifth of the misses (CPU count:
   95,112 moved, 404,523 not). After Stage 460 most changed their shape.
5. Any record its own: 496,734 moved of 499,635 misses (the rest restarts, 2,893). Kept.

## 5. The A/B

`LAB_MOVED_TURNS` 0 and 1 turn about, one build (stage-464 on main a354cee6), `make pass-times SECONDS=60`, the census's
plays, M3 Pro (the machine's load 3 to 19: other sessions):

| Mark | Turns off | Turns on |
|---|---|---|
| freezing_point waiting, a player's mean | 19.83, 20.56 ms | **15.10, 15.26 ms** (66 fps) |
| freezing_point waiting, waited: full pass | 30.86 ms | 10.17 ms |
| freezing_point waiting, waited: sum | 44.97 ms | 18.66 ms |
| freezing_point waiting, listed a frame | 19,809 | 5,595 |
| bell_jar waiting, a player's mean | 19.33, 18.11 ms | 17.84, 17.74 ms |
| siphon waiting, a player's mean | 14.99, 15.13 ms | 15.25, 11.41 ms (its median 15.81, 14.50: the second turn's frames came apart, not by the rule) |
| freezing_point acting, opening, restart | as off | as off |

Siphon's cost is its corrections (1,649 a frame sampled), which the budget already holds; bell_jar's 4,200 pixels
traced again a frame are near the cap.

## Open

- **freezing_point is still 15 ms.** What is left of its waiting: the corners pass 4 to 5 ms (the lattice's corners
  over the moved rows, traced again whatever the turns), the full pass's 4,096 and their corrections. Corners in turns
  is the next step; it changes the picture the same way.
- **The governor's ceiling where its cuts buy nothing** (§2): a mark whose cost the budget does not hold keeps the
  budget at 300k. Stage 293's judging is right for it; this stage took the unbudgeted work out of its way instead.
- **Siphon, bell_jar, boiling_point**: corrections-bound marks, untouched.
