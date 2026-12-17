# Stage 564: a slight move of the rays (T-REN-ZOOM-14)

After Stage 553 a close view of what changes held 120 frames a second in the mean, or near it, and still had slow single frames:
at 6x, with the governor on, fizz's worst took 29 ms, the divider's 21, Charles's flask 17. All times are on the M3 Pro, the views
of `make census CLOSE=1` (a tutorial played by a person, then its busiest vessel seen 2.4 and 6 times closer).

| Phase | What | Status |
|---|---|---|
| 564.1 | What the slow frames do | Done (§1) |
| 564.2 | A liquid's index held on its own, where only its colour moved | Built (§2) |
| 564.3 | A slight move of the rays taken up by tiles in turns | Built (§2) |
| 564.4 | A column's bands: near ones are one, a steep front's rays reckoned as they go | Built (§2) |
| 564.5 | What floats in a layered liquid colours only the rows it moved over | Built (§2) |
| 564.6 | Timed | Done (§3) |
| 564.7 | The user's look | Signed off 2026-12-17 |

## 1. What the slow frames do

Each slow frame was matched to what changed in the scene at it:

| View | What moved | What it did |
|---|---|---|
| fizz | its colour, visibly; its index with it, by 0.04 to 0.07 of a pixel | all 414,000 rays traced again over eight frames, 19 to 21 ms each |
| divider | the same; and its column's bands, 9 at one step and 10 at the next | the same, up to seven times in 96 frames at 2.4x |
| charles | its ice's level, by a tenth of a row | every pixel coloured again at each, about every 26 frames |

Stage 537 held a vessel's index with its colours as one: either both stood or both were drawn anew. And a column's bands were neither
held nor signed: their colours could drift to six times the limit with no pixel told.

The divider's bands came and went because the lab splits and joins an even part of a column as it needs. Its two halves hold a
trace of nickel a 10,000th apart, which the picture tells to 0.2 %: one number at one step, two at the next.

## 2. The rules (GAME_SPEC §12.3 "A slight move of the rays")

- **The index is held on its own** (`bends_alike`), by the quarter of a pixel it had. A colour drawn anew leaves it.
- **A move between a quarter of a pixel and one is taken up in turns**: tile by tile, in the order a lift of the limits is, 8,192 of
  the pixels it turns a frame. Until its turn a tile is as before the move in all: its kept rays, its tag, its corners. The scene holds each
  body's tag before the move (`BENT_BASE`) and how much of the screen still waits. While one move is taken up the next waits. Past a pixel a
  move goes at once, in eight frames, as before.
- **A steep front** was taken to bend a ray for the whole width of the vessel. A ray in level at the edge of a front 0.3 mm deep is bent out
  of it within 6 mm of a beaker's 77, so its move is a fifteenth of what was reckoned: 1 to 2 pixels, not 15 to 32. The few rays through such a
  front may move by four in turns.
- **Two layers a step of their rounding apart are one band** (`bands_near`); an edge drawn there before stands until its sides are the
  same.
- **What floats in a liquid coloured by height** says where it moved, as Stage 553's level does. The liquid's own level still colours every row.

## 3. Measured

**A frame as a player has it**, the governor on, held at 6x: the mean, the worst, and how many of 96 frames took over 8.33 ms. Two turns
of each tree, this one and main at 25ef287b6, each timed by its own `pass_times.py`:

| | before | after |
|---|---|---|
| divider | 12.1 and 11.4 ms, worst 21 and 20, 57 and 57 over | 7.6 and 7.2 ms, worst 9 and 8, 8 and 1 over |
| fizz | 10.9 and 10.3, worst 29 and 26, 72 and 60 over | 9.1 and 9.0, worst 16 and 16, 71 and 71 over |
| charles | 5.2 and 5.3, worst 17 and 17, 20 and 22 over | 5.3 and 5.3, worst 14 and 14, 5 and 5 over |
| mountain | 5.6 and 5.4, worst 12 | 5.6 and 5.9, worst 12 and 13 |
| boiling_point | 5.8 and 5.8, worst 8 | 5.7 and 5.8, worst 9 and 8 |
| mixtures | 8.0 and 7.8, worst 19 and 20 | 8.0 and 8.2, worst 20 and 20 |

At 2.4x fizz 8.4 and 8.1 ms to 7.3 and 7.3, its worst 18 to 12. The divider (7.9, 6.3 to 5.3, 7.8), the mixtures (10.0, 7.5 to 6.8, 6.3)
and the mountain (5.8, 6.2 to 6.4, 7.0) have turns as far apart as the trees are. At the fit nothing moves beyond the turns' spread.

**The pictures** of the divider, fizz and charles at 2.4x and 6x, taken as the view is held, against main's and main's against itself. No seam of a
tile shows. At 2.4x the divider has less speckle at the edge between its liquids and under it. At 6x the print on its glass has slightly harder
edges than main's: a column's colours are signed now, so a colour that moves visibly starts the pixel's history again, and the softening of a mark's
edge with it. 694 pixels there differ by more than 8 of 255, where two runs of main differ in 167.

**The screenshots against the truth** (`make screenshots`, O4), twice a tree: 29 and 26 pixels visibly off over the 15 shots, main 25 and 27; 38 recorded.
4_boiling has 9 and 9 where 2 are recorded, main 7 and 9: over its record before this stage, as TDD 550 §4 and 553 §3 have it.

## 4. Tests

`native/tests/game/test_bent.cpp`:

- **O49**: a brine strengthening over 1,500 steps moves its drawn index 13 times; each tile takes each move up once, in its turn, and no frame turns more
  than its room. **O43** at every step: never a pixel from what is there. O49 fires on a move that goes at once, on one all take up in one frame and on
  one taken back.
- A faint blue strengthened by 60 % is drawn anew 18 times and has no ray traced again.
- A column whose middle layer wavers by a 10,000th has two bands at every step.

`test_lay.cpp`: Charles's flask joins O48's views. The column's runs are asked to be drawn anew two thirds as often as they change, not half:
its colours' and its index's each go on their own now.

## 5. What stays open

- **freezing_point** at 6x takes 13.9 ms a frame, every frame: its ice changes shape every fifth step, and every ray that crosses
  it is traced again.
- **fizz** at 6x stays over 8.33 ms in three frames of four, evenly now, at 9 ms.
- **mixtures**' worst frames at 6x, 20 ms, are not these moves.
