# Stage 521: a lift of the rays' limits, in turns and judged once settled (T-REN-ZOOM-10)

The picture starts with five limits on its rays, and `lab::Detail` lifts them where the frame has room (Stage 484). A lift is
a trial: the level goes up, and comes back where its frames miss. Stage 517 mended a fault that had kept most lifts from
being seen at all: a view of vessels in vessels was not told of them. Told, Le Chatelier's tubes stayed at level 0 at the
fit, where a higher level costs under 6 ms a frame once it has settled.

## 1. Why

A lift traces again every pixel a vessel bends, and each then asks for its corrections. Both came at once:

1. A quarter of the pixels, and every corner of their lattice, in the lift's first frame: up to 32 ms at the fit.
2. Then all of them asking for corrections, of a budget that was whole because a resting view asks for nothing.

`Detail` judged the level by those frames, from the fourth on. It took the lift back and waited four times as long to
try again, and the next trial failed the same way.

## 2. The rules (GAME_SPEC §12.3 "A lift is taken up in turns, and judged once it has settled")

- **Tile by tile.** A lift is taken up by the tiles of the screen (the GPU's groups, 2 by 32 pixels) in a random order,
  as many a frame as hold 4,096 of the pixels read by rays (`lab::LiftTurns`). A tile not yet lifted is keyed by the lifts
  before: nothing of it is out of date, so it goes on as if there had been no lift. It needs no count and no list: a tile's
  place in the order is a hash of where it is, and the host gives one number, the share of the screen lifted.
  A corner of the pixels' lattice is lifted with the first tile it touches.
- **The pace gives way to the frames**: half as many pixels after each frame that misses, 1,024 at the least, and a tenth
  more after each that keeps. At a higher level 4,096 pixels are 5 ms by themselves.
- **Judged once settled.** While pixels are traced, and while they ask for all the budget gives, the level stands and the
  frames are the rays' governor's. A lift that asks for four seconds is taken back.
- **Unless the budget has no answer.** At its least, or held because a cut bought nothing, it can do no more about a miss,
  and the level comes down at once. What its pixels still ask is then not held against the level below.
- **A lift begins with the least budget**, 15,000 points, raised as frames keep the target.
- **A level is kept where its frames keep the target on the mean**: the last 48, to 3 %.
- **A view come closer is at level 0 at once** (a quarter more pixels read by rays), and lifted again when it has settled.

## 3. What was wrong on the way

`lab::check_lifts` runs `Detail` and `Governor` together on a modelled GPU that also pays for what a lift asks. Each fault
below was found there or on the GPU, and is now held by a test.

| Seen | Cause | Rule |
|---|---|---|
| A vessel of 3,000 pixels: one frame of 42 ms (model) | A resting view's budget is whole for want of asks | A lift begins with the least |
| 130,000 pixels: taken back with every frame kept (model) | Two seconds were too few for its corrections | Four |
| The tubes held at level 4 at the fit, 8.5 ms a frame (GPU) | A frame within a tenth of the target counted as kept | The mean of 48 |
| Arriving at 1.6x 9 to 12 ms, for 8.4 (GPU) | The closer view was traced at the wider one's level | Level 0 at once |
| The tubes at 2.4x held at 13.4 ms (GPU); 417 frames in a row (model) | The level waited for a budget that was held | Down at once where the budget has no answer |
| A level refused that its frames would keep (model) | Its own tracing cost what room there was | The pace gives way |

The level to expect: one that keeps the target only with no corrections left would miss it for seconds on the way there. So
the check asks for at least the highest that keeps it with corrections at the rays' least budget.

## 4. Measured

A player's governed frame, three turns about with Stage 517's tree (`make pass-times PLAY=... GOVERNED=1`), mean ms over
the mark. A "held" mark takes a picture, some 70 ms in one frame of 70: about 1 ms of its mean.

| Le Chatelier's tubes (`zoom.json`) | Stage 517 | its level | Stage 521 | its level |
|---|---|---|---|---|
| settling at the fit | 5.0, 4.8, 4.9 | 0.1 | 5.6, 5.7, 5.4 | 0.8 to 0.9 |
| its slowest frame | 35, 33, 34 | | 19, 20, 20 | |
| held at the fit | 5.0, 6.1, 4.7 | 0 | 5.2, 5.2, 4.8 | 2 |
| arriving at 1.6x | 8.4, 8.9, 8.3 | 0 | 6.6, 7.4, 6.4 | 0 |
| held at 1.6x | 5.0, 5.2, 5.0 | 0 | 7.5, 7.5, 8.6 | 1.2 to 2 |
| arriving at 2.4x | 7.7, 7.8, 6.8 | 0 | 6.5, 6.5, 5.7 | 0 |
| held at 2.4x | 5.5, 7.2, 5.3 | 0 | 7.7, 7.8, 8.0 | 0.7 to 1 |
| held at 3.8x | 6.3, 5.9, 6.0 | 0 | 7.4, 8.4, 6.2 | 0 to 0.2 |
| arriving at 6x | 9.8, 10.2, 9.9 | 0 | 10.2, 10.9, 10.2 | 0 |
| held at 6x | 8.7, 8.6, 8.6 | 0 | 8.8, 8.8, 8.9 | 0 |

The views held to 2.4x have the fuller picture within the target; that room is what the longer frames are. At 3.8x and 6x
there is none, and the picture is as it was.

| The cost play | Stage 517 | its level | Stage 521 | its level |
|---|---|---|---|---|
| a vessel carried | 6.9, 6.7, 6.6 | 3.8 to 4 | 6.8, 6.5, 6.6 | 3.9 to 4 |
| poured by hand | 15.2, 14.0, 14.0 | 3.4 | 14.0, 13.9, 14.0 | 2.4 to 2.6 |
| at rest after it | 16.5, 15.0, 14.8 | 2.6 to 2.8 | 14.3, 14.2, 14.3 | 1.2 to 2 |
| stirred | 5.8, 5.7, 5.5 | 2.1 | 6.8, 7.4, 6.4 | 3 to 4 |

### Open

- The pour and the rest after it miss the target at every level: it is not their rays' limits that cost (14 ms at level 0 too).
- An arrival's first frame and one where what a vessel holds is drawn anew: 19 to 45 ms, as before (T-REN-ZOOM-9).
- **Main fails `lab_tests.next_body.7` at every sample, with or without this stage** (CI's thorough runs of both, 2026-12-16: the
  same ray and the same figures to the last digit). In the freezing point's ice bath a ray at 700 nm lands 0.07 px from where the
  truth's does (O9). Stage 517's thorough run passed before it merged Stage 490 (crushed ice seen through); which stage brought
  it is not shown yet. Trains sample sparsely and do not see it.
- A light view seen closer loses its level for the half second before it is lifted again.

### With Stage 518

Stage 518 landed while this stage waited for the user's look. Its kept beams stand where nothing moved by their rays, told by
the shape the scene before had; it told that shape by the last lift, and this stage tells a pixel's by the lifts its own tile
has taken up. The two files merged without a conflict and were wrong together: while a lift waited its turns, no beam of a tile
not yet lifted stood, and a vessel carried had the bench traced again. Both read `lifts_at` now. Held by `pass_limits`: a lift
that waits (no tile's turn come) as a bottle is carried is the play with no lift, its picture and its rays, mark for mark.

## 5. Tests

- `test_detail.cpp`: **O40 (e)** on eight views; its self-tests, a `Detail` that judges a lift by the frames that trace it
  (Stage 484's rule) and one that waits for a budget with no answer; a lift whose corrections never end and one that misses
  at the rays' least are taken back; a level a little over the target is lowered; a closer view is at level 0; the pace.
- `test_kept_tiles.cpp`: each tile is lifted once, whole; a corner is lifted exactly when a pixel it touches is.
- `tools/test_pass_limits.sh` (ctest `pass_limits`): a bottle lifted in turns at 6x settles to the picture with no limits; a lift
  that waits changes nothing of a vessel carried (with Stage 518).
- `smoke.c`: a lift's first share, and the whole at its end.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | The rules, the model and its check | done |
| 2 | Taken up tile by tile on the GPU and the CPU | done |
| 3 | Frames timed against Stage 517, four times; the rules of §3 | done |
| 4 | The user's look and the sign-off | signed off (2026-12-16) |
