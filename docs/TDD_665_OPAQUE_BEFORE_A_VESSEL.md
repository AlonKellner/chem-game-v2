# TDD 665: an opaque thing before a vessel (Stage 665)

**In short:** the user's report (2026-12-21, in the session): "holding an opaque instrument or object in front of a
rendered object causes the artifact as well. For example, the burner, or any of the instruments." Stages 578 and 583 made
a vessel carried by hand, and one carried before another, look whole as it moves; an opaque thing (a slab or a bar: an
instrument's case, a burner's body) was carried by neither. Carried before a vessel, it was cut into columns of the vessel
behind it, and left ghosts of itself on the vessel. Now a pixel an opaque thing nearer the eye wholly covers ends its view
on it, as the truth's rays do; it is the screen's at once, and uncovered again it waits for no turn.

## 1. What was seen

Measured on the GPU's own frames (`make carry-gpu`, O50's measure: of the pixels a move changed, the share that show an
earlier frame), in a new play, `data/plays/carried_opaque.json`: the thermal camera carried before a red and a yellow
bottle seen 2.4 times closer, set down aside, then the burner carried over them and past both, at a person's pace.

| Mark | Torn, the mean (main / 665) | Torn, the worst frame | Over another body, the mean | Over another, the worst | O50 fails in (frames) |
|---|---|---|---|---|---|
| camera over | 4.8 % / 0.1 % | 17.5 % / 1.9 % | 15.3 % / 0.4 % | 59.7 % / 5.0 % | 2 / 0 |
| burner over | 8.1 % / 0.6 % | 27.3 % / 4.0 % | 21.7 % / 3.6 % | 100 % / 33.3 % | 74 / 0 |

"Over another body" counts a place while the moving thing is still on it: a ghost, which it has left, is never among them.

On main, a frame of the camera over the bottles (`build/s665/camera_over_main.png`): its case and its screen torn into
columns two pixels wide wherever a bottle stands behind it; over the bare wall, whole. The burner the same, with streaks of
itself left on the yellow bottle.

## 2. Why

A pixel's layers are every body of its square over it (`path_of`), and a vessel among them makes it one read by its own
rays (`q.refractor`, `beamed`): so a pixel of the camera with a bottle behind it was the beams' pass's, looking through the
bottle, though the camera before it hides the bottle wholly. Its kept beams were the bottle's; the camera's coming changed
its key, and it was traced again in turns (`record_waits` 2, `moved_stride`, tiles of 2 x 32, up to eight frames apart):
those are the columns. One with no kept beams waited its tile's turn too (`unkept_turn`). The carry (578) and the over-another
turns (583) skip what bends no light: an opaque thing was never carried.

## 3. What changes

- **`path_of`** (`native/game/shader/optics_pixel.glsl`): an opaque thing (form 3 or 4; not a print, a coat, a sensor's
  display) on a layer nearer the eye than every body listed before it in the square (painting order, far to near), covering
  the whole pixel (`cover` and `solid` 1), ends the pixel's view: what came before it is none of its layers (nothing bends it,
  it is the screen's), and its key is apart from every other (`ENDED_KEY`, -10, less its own). A thing standing in a vessel
  is on its holder's layer, so it ends nothing: it is seen through the vessel's glass as before. A pixel its edge covers a
  part of looks through the vessel still, and takes the ended key alone: as the edge passes it waits for no turn. Without
  that the burner left dashed outlines of its edge on the glass (`build/s665/`: the most ghosts of a frame 11 and the
  camera's 31; 0 and 1 with it).
- **`record_waits`**: a pixel whose view an opaque thing ends now, or ended (its kept key's), waits for no turn.
- **The lean pass** (`native/hosts/godot/optics_compute.cpp`): one an opaque thing has just uncovered is no history going on
  as it was (`going_on`), so where its kept record holds no more its beam is traced at once, not at its own turn
  (`moved_turn`, Stage 464, asked after the lean step). Without it the burner left a dithered trail of itself: O50 failed in
  3 frames of its move, the most ghosts of a frame 42 (11 with it; the camera's 121, 31 with it), before the edge's key. Tried first and dropped,
  for it changed nothing measured: letting one with no kept beams past `unkept_turn`.
- `lab::optics_refractor` (`optics_scene.hpp`): which vessel bends a pixel's view (the pass's `path_of`), for the test.
- `tools/shader_budget.json`: the shader's lines of code 10058 -> 10083.

## 4. Verification

- `lab_tests` "tear: an opaque thing carried before two bottles ends the view of every pixel it wholly covers ..."
  (`test_tear.cpp`): carried_opaque's "camera over", every move: each pixel the camera wholly covers within the bottles'
  rectangles (its rounded corners and its edge's ring aside) has no vessel bending it (573,048 of 573,048), and the bottles'
  own pixels it does not cover are bent by their bottle as before, their keys none of the ended ones; at its edge there are
  pixels the bottle bends whose key is. With main's shader: 106,104 of 573,048.
- The CPU's frames show the camera as the truth on main too (they model no `unkept_turn`, Stage 578's lesson): the GPU's
  frames are the measure (`make carry-gpu`), held to `bench/carry/carried_opaque_gpu.json`.
- `carried_over` (a bottle before two others) holds its GPU record on 665. `carried` does not, on 665 and on its base alike
  (e51bafa77, the shader as main's: "across" 2.21 % against 1.7 recorded): main's, since Stage 588 (the inbox gave it to
  Smooth, 2026-12-21).
- **The record on the branch is the one made before the edge's key** (665.4). The final build is
  better in its torn shares (the camera 0.29 % -> 0.11 %, the burner 1.85 % -> 0.63 %), but one row is worse: the burner's jumps over
  another body, 2.58 % -> 3.09 % of what a move changed there (the all row 1.64 % -> 1.94 %). That is at the check's limit: one run of the final
  build passed it, the next did not. `make carry-gpu-record` writes a worse row only once approved: asked with the sign-off.
- **Its cost on the GPU: none measured** (`make pass-times PLAY=data/plays/carried_opaque.json WHOLE=1`, three turns each, turn
  about, M3 Pro). The pass's list: camera over 5.19 ms (5.18 to 5.72) -> 5.43 (5.38 to 5.46), burner over 4.36 (3.68 to
  4.87) -> 4.09 (3.95 to 4.66): the turns' ranges overlap. The frame's mean 11.84 -> 11.62 ms and 11.15 -> 11.10. The base is
  main's shader (a5f4f24c2) with `ENDED_KEY` defined out of reach, for the host's part of the pass names it.
- **The experiments a burner stands in, walked first** (rate, heating_curve, precipitate, copper_cycle; run
  [50866780647](https://github.com/AlonKellner/chem-game-v2/actions/runs/50866780647)): nothing of 665's. heating_curve's step 10 (the ice, 20.9 over 9 frames) is not
  in 588's record and is main's: main's own walks without 665 (45d18b38b, 41b4a2177) have the same nine frames, to the digit.
- **The walk of all 93, once, on the final commit** (675723a45; run
  [50884651317](https://github.com/AlonKellner/chem-game-v2/actions/runs/50884651317)): 81 hold SM1; nothing new is
  665's. Every other row it finds is in walks without 665 to the digit: alum 4, 5, 18, ammine 5, 6, demo 31,
  extraction 26, 27, hardness 2, iodine_clock 12, mixtures 11, quota 6, separating_funnel 14, specific_heat 6, heating_curve
  10 (683's full walk 352882b84, 664's, 691's, main's 126cdcfd6). charles 3 is main's jump (the scene's order: Stage
  652 mends it), the same frame, 14 tiles, 11.1 against 10.9: named `body 29` on 665 rather than the syringe, where the
  pixel the walk samples first ends on another body now, so it counts as the screen's own. With 652 on main, charles is
  walked again alone.

## Phases

| Phase | What | State |
|---|---|---|
| 665.1 | The report measured on the GPU: a play of the camera and the burner before two bottles | done |
| 665.2 | `path_of` ends a pixel's view on an opaque thing nearer the eye; uncovered, no turn waited | done |
| 665.3 | The test (`optics_refractor`); the shader's budget | done |
| 665.4 | The lean pass: one just uncovered waits for no `moved_turn` (the burner's ghosts); O50 holds in every frame | done |
| 665.5 | A pixel the thing's edge covers a part of takes the ended key too (the dashed outlines) | done |
| 665.6 | The walk of all 93 (the shader's path is every picture's); the GPU's carry records; the look | walked; record and look asked |

## Open

- **The first frames of glass just uncovered** are noisy: its estimate starts again (its history was the vessel's before
  it was covered, and is not kept while it is). Not measured apart.
- **A few pixels at the burner's rim over a bottle** are torn still (33.3 % of a handful in the worst frame, 3.6 % in the
  mean). Not traced.
- **The thermal camera's display in vertical colour stripes** once it is set down and on (`build/s665/burner_over_665.png`):
  main's too, not this stage's. No owner yet: told to the inbox with the ask.
- **An opaque thing on the same layer** as the vessel behind it (both on the bench) ends nothing: as before.
- **`carried`'s "across"** above its GPU record on main: Smooth's (Stage 588).
