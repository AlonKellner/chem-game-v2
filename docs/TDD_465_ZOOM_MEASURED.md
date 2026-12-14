# TDD 465: the zoom's cost measured, and what limits on a ray would spare (T-REN-ZOOM-1)

Stage 465 (GAME_SPEC §12.3; §19; R-GPU-5; the user, 2026-12-14). Zooming into a vessel drops the frame rate and
leaves the picture grainy for seconds. The user asked where the cost is and for the ways to hold 120 frames a second
with a picture that looks right, and offered limits such as "a ray refracts at most twice": *a refracted image that is
not refracted again is hard to notice, as one reflection a ray already is; test which limits bring a significant
gain, show me those, and I choose the trade*.

This stage changes nothing a player sees. It builds the measure (two plays that zoom, a count of the frames a view
takes to settle, six limits on a ray as a study's knobs, each off unless asked), measures, and shows the user the
limits that gain. What is taken is Stage 2's of the track (`docs/roadmap/ROADMAP.md`, T-REN-ZOOM), after the user's
choice.

## 1. What was built

**The plays.** `data/plays/zoom.json` (Le Chatelier's bench: three stoppered tubes standing in a steaming bath, a
picture that changes at every step of the lab) and `data/plays/zoom_beaker.json` (one beaker of acid, a picture that
does not change), each seen at the fit and then four times closer by 1.25 squared (1.6x, 2.4x, 3.8x, 6x), with a mark
for each view's arrival (24 frames), its settling (120) and a hold (70), and a shot at each hold.

**The limits** (§3), in the per-pixel source under `#ifdef`s, as Stage 221's `LAB_TRACE_MOST` is: the Godot host
writes each one asked in its environment as a define before a pass's source (`optics_compute.cpp`), so a pass with a
limit is another shader, compiled for the study. With none asked the source is main's, token for token: ctest
`shader_budget` counts the source as the game holds it (`tools/check_shader_budget.py`, `held()`: a study's blocks
left out, their `#else` kept) and its counts are main's, to the line.

| Knob | Values | What a ray past it does |
|---|---|---|
| `LAB_TRACE_MOST` (Stage 221) | 16 (the game), fewer | A ray that has met so many surfaces of a body goes straight on with what they passed |
| `LAB_TRACE_TURNS` | 4 (the game), fewer | The same, for the times a ray is turned back inside a body (total internal reflection) |
| `LAB_BENT_MOST` | all (the game), 2, 1 | A vessel behind those that have bent the ray is met as it lies: its colour and depth where the straight ray crosses it, as a flat thing is |
| `LAB_MEMBERS_BENT` | all (the game), 1 | Of a vessel and what stands in it (a tube in a bath), only the first bends the ray; the rest are met as they lie along the ray's line inside it |
| `LAB_LEGS` | 3 (the game), 2, 1 | 2: no branch inside a vessel (Stage 133's second reflection). 1: no reflection walked at all; a surface's reflected share shows the wall at the pixel |
| `LAB_NODES` | 4 (the game), 2, 1 | A ray is traced at 2 wavelengths (or 1, at 550 nm) and the others land where those do (2: between them, linearly); a prism's and a grating's rays keep 4 |

**On the CPU**: `chem_tool study pass --play data/plays/zoom.json --limits` steps the pass's frames through a third
build of the per-pixel source, the headless host's own (`native/hosts/headless/pass_limits.cpp`: `optics_single.cpp`
under other names with `OPTICS_LIMITS_HOST`, each knob read from the environment once; `OpticsFrames::single_from`
puts it in the single build's place). The lab's library does not hold it. ctest `pass_limits`: none asked, the single
build's frames digest for digest; `LAB_NODES=1`, fewer rays.

**On the GPU**: `make pass-times PLAY=data/plays/zoom.json PLAIN=1 WITH='LAB_NODES=1 LAB_LEGS=2' OUT=limits_zoom` times
the tree's source with each knob set as a version of its own, turn about with none (`tools/pass_times.py --with`);
`SHOTS=dir` keeps each version's pictures at the play's shots. `tools/limits_page.py` writes
`build/limits/index.html` from the pictures and the tables: each limit's picture beside today's, or in its place at
a click, with the milliseconds.

**The frames a view takes to settle**: `chem_tool study retrace --play FILE --after N` (the study of Stage 347, now
for any play) steps N frames more once the play is over and says after how many the picture was settled (under a
thousandth of the sampled pixels reading anything, eight frames running).

**A lattice by the rays' geometry**: `native/tests/game/test_grid.cpp`, a second study beside Stage 201's
(`LAB_GRID_STUDY=1 make check LTC="grid: *rays*"`), §5.

## 2. The zoom's cost

__ZOOM_COST__

## 3. The limits: what each spares

__LIMITS__

## 4. The pictures, and the look

__PICTURES__

## 5. A coarse lattice with the rays' geometry interpolated

Stage 201 filled a block's inner pixels with its corners' colours and found 41 to 53 % of a close bath fillable.
The plan's fifth stage would interpolate the rays' geometry instead (where a ray lands, what its surfaces passed, its
chords) and shade each pixel itself. Measured here on the truth's own tracer (`optics_ray`, three wavelengths), a
window of 256 x 256 pixels at the middle of the vessels: a block of k pixels is filled where its four corners' rays go
one way and every inner pixel's own ray is within a tolerance of the corners' bilinear one; it is *told* smooth by
its corners and one ray more, its middle's.

__LATTICE__

## 6. What this means for the track

__RANKING__

## 7. Open

- **The bench's infrared mark in single precision is not the same from run to run** on main (43d2fd9b): `chem_tool
  study pass --only bench --build single` gives another digest for mark 9 (`infrared`) at each run, in main's own
  build as in this stage's (six runs, six digests; its pixels read 19,017 to 22,749). `make pass-ab BASE=main` therefore
  says "another" on that one mark whatever the change (125 pixels, the worst 2.3 on the eye metric, none visible).
  Every other mark of the thirteen plays is main's, bit for bit, in double and in single precision. Not this stage's
  to find: something of that mark reads a value it did not write, or the clock.
- `LAB_BENT_MOST` reaches only a vessel held in front of another: the walk meets one vessel (with what stands in it) a
  layer, and a bench's vessels stand side by side in one layer. Its gain is the carried marks' alone.
- Each limit's cold compile on the device is not timed here (a define folds on the device, not in the SPIR-V the gate
  counts): Stage 2's, for the limits taken.

## 8. Tests

- ctest `pass_limits` (`tools/test_pass_limits.sh`): the limits' build with none asked steps the single build's frames
  (digests and rays, every mark of `zoom_beaker.json`); with `LAB_NODES=1` the frames move and the rays are fewer.
- ctest `shader_budget` (`tools/check_shader_budget.py --self-test`): a study's block is not counted, its `#else` is.
- ctest `shader_compiles`: the fourteen passes as the host assembles them, none asked, within their budgets (each
  limit's define compiles too: `tools/pass_compile.py --define OPTICS_NODES_ASKED=1`, by hand).
- `tools/limits_page.py --self-test` (ctest `limits_page_self_test`): two pictures apart in three pixels of sixteen,
  a table's gain, the page's pairs.
- `tools/pass_times.py --self-test` as it was.
- Studies, asserting nothing: `LAB_GRID_STUDY=1` (§5); `study retrace --after`.

## 9. Phases

| Phase | What | Outcome |
|---|---|---|
__PHASES__
