# Stage 578: what moves is shown where it is

The user, 2026-12-18: a vessel held and moved is settled in small regions, blobby columns, and for a moment looks
disintegrated, as if many pieces of it are not there or lag behind. Wanted: where the vessel no longer is, something better
than the vessel at once; where it newly is, its own pixels of the frames before, translated, as a starting point; and a
measure of the distortion a person sees, held, by which the fix is shown to work.

GAME_SPEC §12.3 "What moves is shown where it is", §18 `O50`; R-SMOOTH-1.

| Phase | What | Status |
|---|---|---|
| 578.1 | The measure: tear (`lab/tear.hpp`), `chem_tool study carry`, a play carried by hand | Done (§2) |
| 578.2 | Main measured, the cause confirmed | Done (§1, §4) |
| 578.3 | The carry on the pass's own frames (the CPU's model of the GPU's) | Done (§3) |
| 578.4 | The carry on the GPU (the resample pass's mode 3) | Done (§3, §5) |
| 578.5 | `O50`, the record (`bench/carry/`), `make carry-check` | Done (§2) |
| 578.6 | The measure on the GPU's own frames (`LAB_TEAR`, `make carry-gpu`), its record | Done (§2, §5) |
| 578.7 | The user's look | Passed 2026-12-18: "much better"; what is left is where a vessel moves in front of another (§7) |

## 1. The cause

Since Stages 464 and 537 a pixel whose own kept beam no longer holds (its rays moved: `record_waits` 2) is traced again
only on its tile's turn. A tile is 2 by 32 pixels (the columns), at most 4,096 pixels are traced a frame, and a tile's
turn comes every second, fourth or eighth frame by how many wait (`moved_stride`). Until its turn a waiting pixel stores
nothing: it shows what was at its place.

A vessel in hand moves at every frame, so every pixel it covers waits. Each tile then shows the vessel where it was at that
tile's last turn, and neighbouring tiles' turns are frames apart: the vessel is drawn in strips, each from another moment.

How many wait sets how far apart. With the room whole in view a bottle is some 4,000 pixels: within the 4,096 a frame
traces, so on the GPU each is traced at every frame and little is torn (§5: 2.3 %). At the lab's default 2x and closer, a
larger vessel, or several things moved at once, there are 16,000 and more: a tile's turn comes every eighth frame, and the
strips are up to eight frames apart. That is where the picture shatters.

What was read from the code and what the measure then showed:

| Expected | Found |
|---|---|
| lagging pieces dominate | yes: 28 of a frame's 32 torn samples in the mean, over the whole play |
| a pixel the vessel left over the bare wall shows the wall at once | yes (the screen's pass), but for a rim's row |
| a pixel it left over another body shows a ghost until its turn | few: 0.8 a frame before the other bottle |
| a newly covered pixel shows the wall until its turn (a hole) | some: 3 to 5 a frame |

So the picture is torn by pieces that lag, far more than by ghosts or holes.

## 2. The measure

**Tear** (`lab/tear.hpp`, `src/tear.cpp`). A frame is judged while a body's rectangle moved within its last 16 frames,
over the sampled pixels of the moved bodies' rectangles, as they were and as they are. Each is held to the truth of that
frame's scene (`optics_pixel`) on the eye metric. A pixel visibly off it (above 8) is asked what it shows instead: the
truths of the 8 scenes before at its place are kept, and one of them within half its distance from now's truth explains it.

| Kind | A moved body covers it | It shows |
|---|---|---|
| ghost | then, not now | the body that has gone |
| hole | now, not then | what was there before the body came |
| lagging | then and now | the body as it was |
| off | | nothing earlier: noise, a picture a pixel aside, what is seen through glass |

The **torn share** is ghosts, holes and lagging pieces over the pixels the moves changed (whose truth moved by more than 4
between the kept scenes). A panel's pixels, which the pass leaves clear, are not judged.

**`O50`** (`lab::check_O50`): in a judged frame of a straight move no more than 20 % of what the move changed is torn, no
more than 8 % ghosts, no more than 8 % holes. A count of 8 sampled pixels or fewer is let be: one row of a bottle's rim, a
pixel aside, is that many. The limits are between what main shows and what the carry leaves (§4): main's worst frames are
22 to 44 % torn, the carry's 6 to 21 % (the last on 39 changed samples, under the count let be).

**The study.** `chem_tool study carry --play FILE [--marks a,b] [--step N] [--carry 0] [--turns 0] [--shots DIR] [--json F]`
(`native/hosts/headless/carry.cpp`) plays a play as a host does. For each mark it steps `lab::OpticsFrames` over the part
of the screen that mark's moves cross, every pixel of it, in single precision and as the GPU steps them (lean pass first,
idle steps not taken, tiles at rest, turns), from the play's first frame. The truth is read on every N-th pixel. No GPU,
and the same on every machine. `--shots` writes each mark's worst frame: as shown, the truth, the kinds (ghost red, hole
blue, lagging yellow, off grey).

**The play** (`data/plays/carried.json`): a bottle of orange dichromate, another bottle and a beaker on the bench, the
room whole in view. Marks: taken from the cabinet across the bench (7 pixels a frame, the cabinet's own jars behind it at
first), before the other bottle, set down, carried again seen 2.4 times closer, to the beaker; then turned to pour and
upright again (measured, not held).

**On the GPU's own frames** (`LAB_TEAR=N`, `ChemLab::tear_frame`; `cg_ui_tear`, `cg_ui_tear_report`). The host, after a
frame's passes, reads back what the pass shows and gives it with the play's mark to the same measure, which holds it to
the truth of the scene those passes stepped; at the play's end the rows are printed and recorded as the study's are
(`lab::TearMarks`, shared). `make carry-gpu` runs the play so in a window (the governor off, some 2 minutes), against
`bench/carry/carried_gpu.json`; `make carry-gpu-record` writes it; `CARRY=0` (`LAB_NO_CARRY=1`) is the pass without the
carry. This is the measure of what a player sees; the study is its stand-in where there is no GPU (§5 for where they part).

**The record** (`bench/carry/carried.json`, `tools/carry_record.py`): each mark's mean and worst share and its most
ghosts and holes, on every 6th pixel. `make carry-check` fails where `O50` does not hold in a straight move or a mark is
worse than its row (a tenth of the mean and 0.3 points, 15 % of the worst and 1.5 points, a quarter of a count and 3:
the pass's source calls the C library, whose last bits differ between machines). `make carry-record` writes it, a worse
row only with `APPROVED=1`. ctest: `carry_record` (the long tier: 200 s on four threads, 314,000 truths),
`carry_torn_without` (its self-test: with `--carry 0` the close mark breaks `O50`), `carry_record_self_test`.

## 3. The carry

One rule for both hosts: **a body that bends the view and moved straight takes its pixels' picture with it.**

- **The scene says the carries** (`optics_scene.cpp`, the table's last 17 vec4s, `CARRY_BASE`). A body that bends the
  view, told from the scene before by its id, as wide, as high, as turned and of the same form as it was, the view the
  same: its index and how far it went in whole pixels, its place now rounded less its place before rounded. A picture
  carried many times is then never a pixel from where its body is, though a vessel on its way stands between pixels
  (Stage 547). At most 16. `OpticsScene::carry_from` is the scene's revision they are from, `carry_box` the part of the
  screen they reach; `cg_optics` gives both to a host. A scene in which nothing moved says what the last said.
- **The per-pixel source** (`optics_pixel.glsl`). `carry_at(p)`: the pixel a carried body bends takes its state from
  `p - shift`; one that such a body bent before (`p + shift` is in it now) and another body bends now starts again.
  `carried_state`: the estimate, history, noise and frames of where it came from, under a key that is no content's and
  no arrival's (`CARRIED`, -4). The wall's state is not carried: the pixel carried from must be a body's, one a step or
  a carry has left. The CPU's frames ask its key (`carried_from`: not the wall's tag, not a history to start again). The
  GPU's pass writes the keys it would read, so it asks the state: a pixel a pass stepped is stamped with its run
  (`aux.w`), the wall's has no stamp, and the stamp goes with a carried state (§5 for why not its frames).
- **Its turn is as it was.** A carried pixel's own beam is the one traced at its place before, which stands no more, so
  `record_waits` says 2 and it waits its tile's turn exactly as a moved pixel did. A frame traces what it traced before.
  When its turn comes its estimate is read where it is; the drift rule keeps its history where that hardly moved.
- **The CPU's frames** (`OpticsFrames::carry(true)`, `optics_pixel_host.inc`): before a frame's steps, where the scene's
  carries are from the scene stepped last. Off by default, as `bare` is: every digest is of frames without.
- **The GPU** (`optics_compute.cpp`): the resample pass's mode 3. An upload whose carries are from the scene uploaded
  before marks them due; the next frame's `run` copies the carries' part of the state images (and what is shown) into
  the anchor's images, which nothing reads while the view rests, and dispatches the pass over that part alone. A view's
  move, a restart: no carry. No tile's rest is forgotten (where a body moved the squares say so). `LAB_NO_CARRY=1`: off.

Why whole pixels: a picture resampled between pixels is blurred a little at each carry, and a tile waiting eight frames
would go soft and then snap sharp at its turn.

Why not the arrived pixels' turn (Stage 511, 12,288 a frame): a body in hand arrives at every frame.

## 4. Measured on the CPU's frames

The pass's own frames on the CPU, `carried.json`, every 6th pixel. Torn share of what a move changed, mean over the
judged frames and the worst frame; the frames in which `O50` does not hold.

| Mark | Main: mean | worst | `O50` fails | Carry: mean | worst | `O50` fails |
|---|---|---|---|---|---|---|
| across | 9.5 % | 35.2 % | 10 | 2.7 % | 15.0 % | 0 |
| before another | 9.1 % | 24.4 % | 9 | 3.0 % | 7.7 % | 0 |
| set down | 10.8 % | 41.0 % | 12 | 4.8 % | 20.5 % | 0 |
| close (2.4x) | 11.4 % | 44.0 % | 6 | 4.5 % | 9.4 % | 0 |
| to pour | 7.0 % | 21.8 % | 4 | 1.6 % | 6.0 % | 0 |
| pour (turned) | 5.9 % | 45.5 % | 6 | as main | | 6 |
| upright (turned) | 11.5 % | 32.6 % | 9 | as main | | 9 |

A frame's sampled pixels by kind, the straight marks' means: lagging 13.7 to 95.3 on main, 4.1 to 41.7 with the carry;
holes 2.8 to 5.5, then 0.6 to 2.0; ghosts 0.1 to 2.1, then 0.1 to 1.2. Off rises from 3.5 to 8.4 a frame to 7.2 to 43.4:
a carried picture is up to a pixel aside until its turn, and at a sharp edge that is visibly off the truth without being
any earlier frame. Visibly wrong pixels in all (torn and off) fall by 22 to 41 % a mark, and what is left reads as one
vessel, not as strips: the pictures (`make carry-study SHOTS=dir`, and `CARRY=0` for main's) show it.

What is still torn with the carry is mostly what is seen through the glass: the wall's lines behind a clear part go with
the vessel until the tile's turn. Seen 2.4 times closer that is 40 lagging samples a frame of 946 changed.

## 5. Measured on the GPU

`make carry-gpu` on the M3 Pro, the same play and sample, the game's own frames; `CARRY=0` for the pass without the carry.

| Mark | Without: mean | worst | `O50` fails | Carry: mean | worst | `O50` fails |
|---|---|---|---|---|---|---|
| across | 2.3 % | 8.8 % | 0 | 1.8 % | 8.8 % | 0 |
| before another | 6.0 % | 18.3 % | 0 | 4.1 % | 9.8 % | 0 |
| set down | 9.0 % | 41.0 % | 2 | 6.4 % | 20.5 % | 0 |
| close (2.4x) | 11.3 % | 36.6 % | 6 | 5.6 % | 12.0 % | 0 |
| to pour | 3.4 % | 9.0 % | 0 | 2.1 % | 9.0 % | 0 |
| pour (turned) | 6.9 % | 36.4 % | 8 | 6.9 % | 33.3 % | 7 |
| upright (turned) | 14.1 % | 38.5 % | 19 | 14.3 % | 42.3 % | 20 |
| all | 7.3 % | | 35 | 5.6 % | | 27 |

Seen closer, a frame's sampled pixels by kind (946 changed): lagging 94.4 to 50.7, holes 6.9 to 1.2, ghosts 2.0 to 1.1;
off 9.0 to 42.0. So the carry halves what is torn where much moves, and takes the worst frames from two fifths torn to an
eighth or a fifth; the pixels off the truth in all fall little (112 to 95 a frame seen closer, as many as before with the
room whole in view), because a carried picture is up to a pixel aside until its turn. Held to the truth by the count
alone (`LAB_SHOT_PARITY`, a picture in the middle of a move) the two are within a fifth of each other; the pictures are
not alike: without the carry a bottle in vertical strips, with it one bottle.

**Where the CPU's frames and the GPU part.**

- With the room whole in view the CPU's frames tear four times more than the GPU without the carry (9.5 % against 2.3 %).
  The frames count the moved pixels that come before one in a frame by its place in its row times the window's height
  (`optics_pixel_host.inc`, Stage 537's), which for a small body in a tall window passes 4,096 after a dozen pixels of a
  row: nearly all wait eight frames, where the GPU traces every one at each frame. Seen closer both wait eight frames and
  agree (11.4 % and 11.3 %). The study's rows with the room whole in view are therefore of more waiting than the GPU does.
- The first carry on the GPU smeared the bottle along its way, seen closer, and the CPU's frames showed nothing of it. The
  pixel carried from was asked whether it was a body's by its frames and the points it asks for; on the GPU a pixel
  traced again in the middle of a move has neither (its history started again, it asks for nothing), so it was not
  carried from, kept what its place showed, and the next frame's carry took that along. Found by colouring the pixels
  that refused (all but the bottle's edge). Now the key on the CPU and the pass's stamp on the GPU (§3).
- After a move ends, on the GPU a hundredth or more of what it changed still shows an earlier frame sixteen frames on, in
  four of the six moves, with the carry and without; the CPU's frames are clean in three (§7).

**The frame's cost.** The play's marks on the GPU, a frame's mean over three turns about, with the carry and without
(`make pass-cost PLAY=data/plays/carried.json`, the same build, `LAB_NO_CARRY=1`): across 7.05 and 7.08 ms, before another
7.46 and 7.51, set down 6.71 and 6.73, close 5.36 and 5.45. Nothing: the carry is one dispatch over the moved bodies' part
of the screen and four copies of it, and the frame traces what it traced before. (The marks after, the turned ones, run in
two modes of 3.7 and 6.4 ms from turn to turn, with the carry and without: frames paired, Stage 449.) The resample pass is
532 instructions longer (§6).

**Settled pictures.** `make screenshots`: every shot as its record but the boiling flask's two (12 and 16 pixels visibly
off of 44,461, 2 and 7 recorded), which are the same with the carry off (12 and 17): not this stage's.

## 6. Tests and gates

- `native/tests/game/test_tear.cpp`: the measure (the truth is not torn; a picture two moves behind is, by each kind, and
  `O50` fires on each); the rows by mark (`TearMarks`: lines and record); the carry (63 % of a carried bottle's pixels
  show what the pixel they came from showed, 0.5 % what their own place did, where without it 5 % do by chance; `O42` and
  `O12` hold through it; nothing is carried at rest).
- ctest `carry_record`, `carry_torn_without`, `carry_record_self_test`; `capi_c_smoke` (the scene's 17 more vectors,
  `cg_ui_tear`).
- By hand, as the screenshots are (no runner has a GPU): `make carry-gpu` against `bench/carry/carried_gpu.json`.
- `tools/shader_budget.json`: `path_of` asked at one more place, 60 lines, 3 functions, 2 per-thread globals.
  `tools/pass_budget.json`: the resample pass 11,984 instructions to 12,516; the others 2 more each.
- `tests/support/scene_file.hpp`: the scene's three new members.

## 7. Open

- **A vessel moved in front of another** (the user's look, 2026-12-18): where the two overlap the strips are still there.
  The next stage's.

- **After a move ends** the GPU keeps a hundredth or more of what it changed an earlier frame's for over sixteen frames
  (four of six moves; the carry changes nothing of it). Which pixels is not found: the measure gives no picture of a GPU
  frame yet (`Tear::shot` is the study's). Likely those with no record of their own, which wait a turn of their own
  (`unkept_turn`), or tiles gone to rest. A stage of its own, R-SMOOTH-1.
- **The CPU's frames wait more than the GPU** with the room whole in view (§5). The count of those before a pixel could
  be the frame's own running count, as the GPU's is; it moves `O42`'s tests and the study's rows.

- **A body turned in hand** (poured from) is not carried: its picture would have to turn, and its liquid's level does not
  turn with the glass. Measured: 5.9 % and 11.5 % torn in the mean, 45.5 % at the worst.
- **A body that changes size** on its way (out of the cabinet while zoomed, Stage 547) is not carried until it has its
  size. The anchor's resampling could carry it scaled.
- **What is seen through a carried glass** goes with it until the tile's turn. The glass's own part and what is behind
  it are one estimate in a pixel's state; to carry one and not the other they would have to be kept apart.
- **A pixel aside.** Carried by whole pixels, an edge is up to a pixel from where it is until its turn.
- **A vessel's kept beams could be carried too**: in its own frame its rays are the same, and over a plain wall nothing
  would need tracing again. A cost stage of its own.
- **The GPU's pixels with no kept record** (`unkept_turn`) are not in the CPU's frames, which keep one for every pixel.
  With the carry they show the carried picture while they wait; the measure does not see them.
