# Stage 621: a view in motion shows the room at the view now

The user, 2026-12-20: "One thing I see is that the artifact is very common when zooming and panning, which is obviously
wrong, the correct thing is to have the panned image or the resampled image as the initial pixels, which means we
shouldn't have the artifact at all."

The inbox (2026-12-20): measure before fixing, hold the fix with a mark; the fill outside the anchor is the room's 1x
picture resampled at the current view where a body was seen there, else the bare room drawn at the current view, never a
flat patch; the measure is a mark on the moving frames themselves, on the GPU, against the truth at the view now. And at
question 36: the bench's plate is as static as the wall, so it goes in the room's table the fill draws from (C), not an
extrapolation rule for slabs (B), not left out (A).

GAME_SPEC §12.3 "A view's change resamples the settled pixels", §18 `O50`; R-SMOOTH-1, R-GPU-5.

| Phase | What | Status |
|---|---|---|
| 621.1 | A play that pans, pans back and zooms in and out (`data/plays/view_moves.json`), each move a mark | Done (§2) |
| 621.2 | The tear measure on a view's moving frames: against the truth at the view now (`Ui::optics_now`), the whole room judged | Done (§2) |
| 621.3 | Main by it, on the GPU (the CPU's frames have no view's resample) | Done (§3) |
| 621.4 | Past the anchor: the 1x picture where it shows a body, else the room drawn at the view now | Done (§4) |
| 621.5 | The bench's plate in that room's table, at the radiance the pass shows it (the inbox's C) | Done (§4) |
| 621.6 | The GPU record `bench/carry/view_moves_gpu.json`; gates | Done (§5) |
| 621.7 | The user's look: pan, zoom out, pan back | Passed 2026-12-20 |
| 621.8 | Sign-off | Signed by the user, 2026-12-20 (inbox request 67): "Approved, land and proceed with your recommendations"; the zoom in's softness and the plate's one brightness stay open |

## 1. The cause

While the view moves (Stage 42) the scene is not made again: the resample pass shows the anchor, the last settled
picture, carried to the view now. Where the view now shows what the anchor never held (a pan's new edge, a zoom out's
rim), the pass drew one of two things (Stage 330):

- the room's picture at 1x (`whole_seen`) where a view had once shown that place, resampled: blurred when the view is
  closer than 1x, and stale where the pixel was last seen mid-move;
- else `wall_seen`: the bare wall from Stage 333's tables, which held the wall and its ruling but not the bench's
  plate. The plate is a body (`OpticsBody::Slab`, "bench_plate"), not the room's paint, so a pan or a zoom out showed a
  flat strip where the plate belongs until the view rested and the pixels were traced.

So the strips the user saw were the pass's fill past the anchor, not the arrival turns (Stage 511): at rest the picture
is clean within some six frames.

## 2. The measure

- `data/plays/view_moves.json` (its `data/sources.json` entry): a burner and an acid bottle on the bench, the view fit,
  then five marks of a view's move, each followed by 60 frames at rest: `pan` (12 squares left over 20 frames),
  `pan_back`, `zoom_in` (1.25 a frame over four frames, about the bottle), `zoom_in_again`, `zoom_out` (0.64 a frame).
- `lab::Tear` (Stage 578) judges a view's move: a view's change holds the whole room (`Tear::room`, the view's part of
  the screen) as moved for `VIEW_HELD` (40) frames, and keys are clamped to the screen (`Tear::within`). An unmarked
  frame ends no mark's measure (`cg_ui_tear`).
- The truth while the view moves is the scene made at the view now: `Ui::optics_now()` (the host's scene is left as it
  is; at rest it is `optics()`). The host gives the moving frames to the measure too (`LAB_TEAR`, `chem_lab.cpp`'s
  moving branch).
- `make carry-gpu CARRIED=data/plays/view_moves.json`; the record `bench/carry/view_moves_gpu.json` (O50, GPU only).

## 3. Main, and after

On the GPU, `LAB_TEAR=6`; of what a move changed, the share shown torn (ghost + hole + lagging), in the mean and at the
worst frame:

| Mark | Main | The room past the anchor | With the plate (this stage) |
|---|---|---|---|
| pan | 0.1 % (0.3) | 0.1 % (0.3) | 0.1 % (0.3) |
| pan back | 3.7 % (9.6), holes up to 2,120 a frame, clean 14 frames after | as main | 0.1 % (0.3), holes up to 12, clean 1 frame after |
| zoom in | 0.8 % (1.3) | 0.8 % (1.3) | 0.8 % (1.3) |
| zoom in again | 0.7 % (0.7) | 0.7 % (0.7) | 0.7 % (0.7) |
| zoom out | 3.9 % (11.9), holes up to 646 | 3.9 % (11.8) | 0.1 % (1.3), holes up to 22, clean 1 frame after |
| all | 1.8 % (11.9) | 1.8 % (11.8) | 0.3 % (1.3) |

Main fails O50 in 15 frames (pan back and zoom out); this stage in none. The room past the anchor alone (the middle
column) put the grid back where the flat patches were (the shots, `LAB_RESAMPLE_TINT=1`: the fill blue, the 1x picture
red) but left the plate's strip: its share moved little. The plate in the table removed it.

## 4. The fill past the anchor

`optics_compute.cpp`'s resample pass, mode 0, past the anchor:

- `whole_shown` at the 1x place; a body there (`whole_bare`: the 1x picture is not the bare room drawn at that place)
  shows the 1x picture; else `room_at`, the static room drawn at the view now from the room's table at 1x.
- The room's table (`OpticsScene::wall_tiles`, Stage 333's eight tables about the screen replaced by one): the screen's
  own room at 1x (`Impl::fixed_room`) and the bench's plate as a shape of the room at the radiance the pass shows it.
  The radiance is the truth read at five points across the plate, the median of their luminance
  (`Impl::plate_read`), read again only when the lights or the plate change (`fixed_key`), with the view's part of the
  screen cleared for the read, so the plate is known before a view has shown it. `optics_wall_tiles` takes any number
  of rooms (a directory, then the tables). Zoomed alone: at 1x the anchor covers the room.
- `LAB_RESAMPLE_TINT=1`: the fill tinted (a study's knob).

Tested natively: `view: zoomed, the room a view in motion draws where none has shown a body is the room at 1x with the
bench's plate at the radiance the pass shows it` (`test_view.cpp`), with its self-test (the room's table alone, no
plate: the plate unseen).

## 5. Records and gates

- `bench/carry/view_moves_gpu.json` written by `make carry-gpu-record`; a second run gave the same numbers.
- The CPU's records (`carried.json`, `carried_over.json`): their zooms are unmarked and their marks at rest. Their GPU
  twins, run on this branch: every mark as main at Stage 557 (`9bba4c5c5`) to the digit, a frame's number apart (a
  moving view's frames are now counted: +31). Both fail their records as main does: `close` (O50 in 2 frames, 30.7 %
  at the worst, against 11.98 recorded) and `past_both` (11.03 against 9.13), Stage 557's taken-up vessel eased nearer:
  Stage 612's.
- No digest moves: the CPU's frames have no view's resample, and the scene at rest is as it was.
- `tools/pass_budget.json`: RESAMPLE's budget written again (`room_at`, `whole_bare`: 101 functions to 103, 13,053
  instructions to 13,287, 50,640 written out to 55,872); no other pass moved.

## Open

- `zoom_in` keeps 25 ghosts a frame (most 78) and 14 frames to clean: the anchor resampled closer is blurred inside the
  anchor, where the fill has nothing to say. A closer view's first frames are the anchor's pixels at a larger scale, as
  the user asked; sharper needs tracing, which the arrival turns do.
- The plate's radiance is one value: its shading across the plate is not drawn while the view moves (within 2 % of the
  truth's luminance in the test).
