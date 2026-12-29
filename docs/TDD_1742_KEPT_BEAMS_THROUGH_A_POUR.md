# Stage 1742: kept beams are the beams traced afresh through a pour (O12; lab_tests kept.1, kept.2)

**The finding (Judge, 2026-12-29):** main's `kept.1` and `kept.2` (O12: a beam a pixel keeps is bit for bit the beam traced afresh) have been red since
Stage 1673 (the quicker pour). They fail in `cost.json`'s pour, at frame 600, pixel (796, 844). O12 stays exact; no tolerance.

## The cause
- `edge_skip` (Stage 1100, `optics_pixel.glsl`) is a thread global. A ray's turn at a liquid surface's edge (`which == 7`) sets it. The next `edge_crossing`
  takes it as the start of its search (`from = max(TRACE_NEAR, edge_skip)`) and clears it.
- Nothing cleared it at the end of a ray, so the next edge search took it, whichever ray made that search: the next ray of the pixel, or the first of the next pixel.
  The host traces pixel after pixel in one thread.
- The proof: `kept_fresh` on the failing pixel, called alone right after `check_O12`, said **same**. One verdict, two answers, so it depended on what the thread had
  traced before.
- A search begun at another place ends after its 26 halvings at another crossing, apart only in the last bits (the beam's pass and beyond up to 7e-10
  relative). That is enough for O12 to fail.
- A kept beam's fresh trace (`kept_fresh`) and the pass's own trace come after different rays. 1673's quicker pour put a ray's last turn at an edge in front of
  this pixel's first edge search.

## The mend (at the cause, general)
- `trace_one` and `trace_group` begin with `edge_skip = 0.0`. A ray's skip is its own; what its last turn left starts no other ray.
- Branches (`from_here`) are traced after the parent ray has gone on and used its skip, so they never reliably took it; nothing they had is lost.
- On the GPU each invocation began clean, but a pixel's corners and groups are several rays in one invocation, so the same leak was possible there.
  It is closed by the same lines.
- No more is traced: a store per ray. So there is no frame-time measurement of a pour (the Judge's "if more is traced").

## Pixels differing, kept vs fresh (every sampled pixel, every sixth frame of `cost.json`, 1/120 s; a probe test not landed)
| | pixel-frames not the same bits | held and compared |
|---|---|---|
| before (main 928871eae6's shader) | 2: frame 600 (796, 844) and frame 612, both in the pour | 173 101 |
| after | 0 | 173 101 |

## What the green O12 uncovered in kept.1
- On main, the O12 failure stopped kept.1's loop at frame 600. With the mend the loop runs to its end and reaches its shared-corner block check
  (80 x 60 whole pixels over the flask: corners shared vs each pixel's own, Stage 33).
- 3 of 1 564 800 samples differed there: frame 636, pixels (947, 988), (948, 990), (948, 991). Their prox, hist, aux and point counts were identical; only the colour
  differed, through `bubbles_shown`.
- The second colour (Stage 622) had other histories. In the own-corners frames it was taken by ratio (anim.w 1.015625: one change since an exact read). In the
  shared-corners frames it was read exactly (anim.w 1). A ratio is taken only where the beam is held (`beam_held`).
- Stage 518 lets shared corners hold a beam where a pixel's own corners trace it again: "other histories". The test already counted those as apart, but only by
  point count.
- **kept.1 still fails, on these 3 samples, and no longer on O12.** It stays main's known failure, owned by Artifact.
  - The first ask (request 1962) changed the test so that a different second-colour history counted as apart. The inbox refused it: that changes how a test
    is judged after the numbers are seen, and O12 is held exact. The test is main's again, and the reader added for it (`OpticsFrames::second`) is gone.
- The 3 samples, frame 636 (the pour), the colour before the display (linear sRGB), shared corners | each pixel's own:

  | pixel | shared | own | eye metric | anim.w shared / own |
  |---|---|---|---|---|
  | (947, 988) | 0.599201, 0.834821, 0.871101 | 0.598390, 0.834580, 0.871105 | 0.025 | 1 / 1.015625 |
  | (948, 990) | 0.500370, 0.713808, 0.774322 | 0.500293, 0.713777, 0.774322 | 0.003 | 1 / 1.015625 |
  | (948, 991) | 0.372051, 0.593400, 0.615069 | 0.372300, 0.593517, 0.615068 | 0.012 | 1 / 1.015625 |

  Every difference is under 1/300 of `EYE_VISIBLE` (8). The tap (place, body, phase) is the same in both.
- **Can the code make them equal?** Not cheaply.
  - A second colour is read exactly when its beam is traced and taken by ratio when the beam is held (Stage 622). Stage 518 lets a shared corner hold what a
    pixel's own corner traces again, so the two frames meet different points in the second colour's history by design.
  - Equal would need one of three things:
    - every held second colour read exactly. That is a second-colour trace for every held pixel every frame, the cost Stage 622 removed.
    - a shared corner that keeps each pixel's ratio history. Corners serve several pixels with different histories, so it would hold one per pixel, and the
      sharing would be gone.
    - the shared frame taking a ratio where the own did. That makes the shared frame read worse than it can.
  - None is a small stage. The rule for these samples is the user's.

## Other inputs of the same kind checked
- **Every member of the scene** (probe 2): each `OpticsScene` member was grafted from earlier frames into the failing frame. None moved a kept beam untold:
  the beam held whatever the scene. That turned the search from the scene to the thread.
- **The thread globals of the host's trace**, read one by one for state carried from one ray or pixel to the next:
  - `trace_spans`: reset per ray (`beam_trace`).
  - `edge_settle`: set only with `which == 7`, and read in the same turn.
  - `field_moving`: set per frame.
  - the bubbles' cache: forgotten in `Use`.
  - `image_sampled`, `wall_base`, the bubbles' phases, `tap_on`, `force_body`, `force_w`, `bubble_sigma`, `bubble_pixel`: all reset in `Use` per pixel.
  - `edge_skip` was the one carried from ray to ray.
- **`inside_crossing`'s callers**: only `trace_one` and `trace_group`, the two that now clear the skip.

## Records
- None is expected to move beyond its resolution. A crossing found from another start moves in the last bits, and only where a ray's last edge turn met the
  next ray's first edge search.
- The digests are made again on GitHub's runners if moved; any moved row is listed in the land.
- `tools/shader_budget.json`: code_lines +2, and the written-out counts of `corner_step`, `relay_step` and `step_pixel` by what the two lines inline.

## Tests
- `kept.2`: red on main, green here. `kept.1`: no longer fails on O12; it fails on the 3 samples above, main's known failure, owned by Artifact.
  The other eight `kept` cases pass.
- The whole lab on the runners (`make remote-check AREA=lab`).
