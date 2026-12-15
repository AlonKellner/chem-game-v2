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
- **Judged once settled.** While pixels are traced, and while they ask for all the budget gives, the level stands and the
  frames are the rays' governor's. A lift that asks for four seconds, or misses with the budget at its least, is taken back.
- **A lift begins with 30,000 points**, and the governor raises that as frames keep the target.

## 3. What the model showed first

`lab::check_lifts` runs `Detail` and `Governor` together on a modelled GPU that also pays for what a lift asks. Before any
run on the real one it found two faults in the first version:

- With the resting view's whole budget, a vessel of 3,000 pixels took its lift in one frame of 42 ms. Hence the 30,000.
- A wait of two seconds took back a lift of 130,000 pixels just before its corrections were in, with every frame kept.
  Hence the four.

It also says which level to expect. One that keeps the target only with no corrections left would miss it for seconds on the
way there. So the level to reach is at least the highest that keeps it with corrections at the rays' least budget.

## 4. Measured

(to come)

## 5. Tests

- `test_detail.cpp`: **O40 (e)** on five views; its self-test, a `Detail` that judges a lift by the frames that trace it
  (Stage 484's rule: level 0 for 3); a lift whose corrections never end and one that misses at the rays' least are taken
  back; the whole screen is lifted within two seconds, no frame over its share.
- `test_kept_tiles.cpp`: each tile is lifted once, whole; a corner is lifted exactly when a pixel it touches is.
- `tools/test_pass_limits.sh` (ctest `pass_limits`): a bottle lifted in turns at 6x settles to the picture with no limits.
- `smoke.c`: a lift's first share, and the whole at its end.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | The rules, the model and its check | done |
| 2 | Taken up tile by tile on the GPU and the CPU | done |
| 3 | Frames timed against Stage 517 | |
| 4 | The user's look and the sign-off | |
