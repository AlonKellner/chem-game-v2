# TDD 518: a kept beam stands while nothing moved where its rays flew

Stage 518 (GAME_SPEC §12.3 "A kept beam stands while nothing moved where its rays flew", O12; R-GPU-5, the 8.33 ms frame; the
user's goal of 2026-12-08, "120 fps if possible"). What Stage 512's census left over the frame: a vessel carried by hand.

| Phase | What | Status |
|---|---|---|
| 518.1 | The cause: what a carry traces (§1) | Done |
| 518.2 | Pixels whose own rays moved take turns at a hand's pace too (§2) | Done |
| 518.3 | A kept beam knows where its rays flew, and the scene says where anything moved (§3) | Done |
| 518.4 | A pixel whose beam stands goes on under the key of now (§4) | Done |
| 518.5 | Held to the truth: O12 at every move, what flew and what fires (§5) | Done |
| 518.6 | The A/B (§6) | Done |
| 518.7 | The user's look | Signed off (2026-12-15) |

## 1. What a carry traces

After Stage 512 no phase of any experiment averages over 8.33 ms, and what is left is bursts. Nearly all are one gesture: a
vessel carried along the bench, 9 to 14 ms a frame for the half second it takes, and then its set-down. In peroxide's
minute (15 carries) 169 frames took over 24 ms.

A beam is kept under the places of every body its rays *could* reach (Stage 133: through glass a reflection may go anywhere on
the bench). So at each move of a carried bottle, every vessel on the bench was traced again: some 69,000 pixels, to find the
same rays. The same key says whether a pixel is as settled as it was, so each of them was coloured again as well (the lean
pass 6.5 ms a move), and started its corrections again.

A hand moves one frame in two of a 120 Hz display, so the turns that Stage 464 gives such pixels did not help: they go by the
count of the frame before, which was none.

## 2. Turns at a hand's pace

The count of the pixels whose own rays moved is kept from frame to frame, the most of this frame's and seven eighths of what
was kept (as Stage 495's colouring is). And in a frame the count said would be quiet, the pixels past a frame's share of them
(4,096) wait by the longest stride.

## 3. Where a beam's rays flew

Every free flight of every ray of a beam (its corner rays, its middle ray, and each correction's as it is traced) is taken
into its record:

- **a box on the screen** about its pixel, packed in one float (6 bits a side, the sides as squares);
- once a body has turned the ray, **which cells of the screen it crossed within reach of the nearest layer's plane**, where
  what is carried hangs: 12 by 8 cells, 160 by 135 pixels each, 0.3 of a layer's gap about the plane.

The scene says what moved since the scene before: the box of the bodies that did, as they were and as they are, a complex with
all its bodies; and, where they are all of the nearest layer and no deeper than is read there, the cells of that box. A beam
whose box or whose cells do not meet them is the beam traced afresh. Its record is put under the places of now and stands.

Each part was needed. Pixels traced again a frame over peroxide's minute (the CPU's study):

| | Pixels |
|---|---|
| Before | 37.3 |
| The box alone (a reflection crosses half the screen) | 25.8 |
| And the cells, a whole gap deep | 16.7 |
| 0.3 of a gap | 9.9 |
| A flat thing as deep as it is wide, not as long | 8.1 |

## 4. A pixel whose beam stands goes on as it was

Where a pixel's key is the one the scene before gave it but for the places of what its rays may reach, and its beam stands,
it takes the key of now: not coloured, not started again. It asks that what its rays may reach *look* as they did wherever
they stand, and three things did not:

- a carried vessel's surface row, drawn to a sixty-fourth of the screen's pixels, lay a little higher or lower in its glass at
  each move, which read as a change of what it holds. It is held while the vessel is carried (to a thirty-second of a pixel)
  and until it is drawn elsewhere;
- a flat thing's signature has its place in it: it has a look beside it, without;
- a vessel's print is strokes on the screen: it is told by its strokes in the vessel's frame, their size and their turn.

On the frames of a move the lean pass went from some 6.5 ms to 1.

## 5. Held to the truth

`test_kept.cpp`, "a vessel carried across the bench leaves the beams whose rays fly beside it as they were": 60 moves of a
vessel past others, the settled picture before them. At every move every kept beam is the beam traced afresh (O12), what is
kept of its flights holds at least what its rays fly now, and 5,538 beams are traced again where every move everywhere took
20,814. It fires at each of the 60 moves where the flights are said to be none.

The play with a hand in it compared shared corners with a pixel's own by their colours. Two histories of one estimate may now
differ: one started again, one that stood. They are compared by their estimates, bit for bit, and by their colours where both
have as many points.

**The picture.** `tools/pass_ab.py origin/main --picture --whole`, 13 plays of 228 marks: the plays in which nothing is
carried are main's, bit for bit; the others move where something was carried. Of the sampled pixels further than 1 on the eye
metric from main's, the truth (`study pass --truth`) is nearer this stage's in 1,331 and main's in 1,080; 31 of this stage's are
visibly off it and 59 of main's, in both precisions together. A history that stands has more in it than one started again. The
frames' work on the CPU is 0.99 of main's, 0.92 in the bench's play.

**The GPU's settled pictures** (`make screenshots`): 33 pixels of 15 shots visibly off the truth, main's 30 the same hour, 38
recorded. Both have shots over their own record (the stage's three shots of the crystals, 2 for 1; main's held, boiling and
infrared): where a settled pixel stops differs from run to run, and the record is left as it is.

**A fault found on the way, main's too.** A test's one ray (`optics_ray`) chose no wall, and read the one the last pixel read had
chosen, in another scene: past the end of a smaller one's. The case that asks for such rays (O9) crashed once on Linux, run in one
process after others; the game's rays always have a pixel's wall. A scene taken up now begins at its own wall (`Use`), held by "a ray
asked alone reads its own scene's wall" under the sanitizers.

**With Stage 517.** Its tag of a shape is told the infrared by a sign, and what the scene before had is read through it too
(`stood_before`). A correction's job keeps both what that stage and this one put in its last place: the low part of its beam's
place in the pool stays there, and where its rays flew goes in its second vector, read by nothing once the part is traced.

The two together settled the infrared view wrong: 1,790 to 1,998 pixels of the demo's `4_infrared` off the truth, at each of four
runs, where each stage alone has 4 to 10. The scene says -1 where the scene before had nothing to compare; told of the infrared
that is 0, the visible's tag of a vessel with nothing behind it, and its glass kept the visible's rays. None is now a value no tag
has (`NONE_STOOD`): 4 pixels. Held by "the view turned to the infrared and back" (O12 at each turn), which fails without it.

**A coat that grows (Stage 441).** A coat's drops and crystals turn the rays that cross it, but a coat's shape tag had
its rectangle alone: one that grew within it left the beams through it as they were. On Stage 441 nothing showed it,
since some other coat's rectangle moved at the same step and every beam that might reach it was traced again; with the
rays' flights kept (§3) only those beams are, and `kept: through Le Chatelier's tubes in their bath` found a stale beam
at nearly every check (GitHub, the two stages merged). A coat's shape tag now has its block: the beams that fly through
it are traced again as it grows, and the others stand.

## 6. The A/B

A player's governed frame on the M3 Pro, `tools/census.py`'s plays (a minute of a person at each experiment) against main with
Stage 511, two turns, one after the other. Frames of the acting phase over each length:

| | Frames | Mean, ms | Over 8.34 | Over 10 | Over 16.7 | Over 24 |
|---|---|---|---|---|---|---|
| peroxide, main | 7,201 | 3.28, 3.31 | 469, 468 | 432, 438 | 328, 317 | 180, 219 |
| peroxide, the stage | | 2.64, 2.75 | 339, 207 | 165, 83 | 5, 4 | 3, 3 |
| mixtures, main | 7,201 | 3.13, 3.16 | 255, 258 | 224, 225 | 102, 113 | 11, 11 |
| mixtures, the stage | | 3.18, 3.11 | 281, 281 | 129, 89 | 4, 6 | 1, 1 |
| ammine, main | 5,432 | 3.18, 2.83 | 350, 320 | 287, 282 | 28, 19 | 17, 7 |
| ammine, the stage | | 3.02, 2.72 | 278, 238 | 59, 77 | 4, 4 | 3, 3 |
| freezing_ideal, main | 3,184 | 3.59, 3.81 | 145, 224 | 69, 72 | 3, 4 | 0, 0 |
| freezing_ideal, the stage | | 3.18, 2.67 | 128, 121 | 55, 41 | 2, 2 | 0, 0 |
| demo, main | 6,601, 6,751 | 3.50, 3.28 | 205, 180 | 85, 97 | 7, 14 | 3, 2 |
| demo, the stage | | 3.42, 3.22 | 161, 154 | 80, 69 | 5, 3 | 1, 1 |

Waiting phases are as they were (demo 3.8 for 3.9 ms, ammine 5.6 for 5.5, freezing_ideal 6.1 for 6.3), but for 518.3.

## 7. Open

- **518.1 Corrections spent on pixels that the next move starts again.** About the carried vessel itself everything moves, and
  the frame between two moves spends its whole budget on it. The governor holds it; it finds nothing that lasts.
- **518.2 The set-down.** A vessel put down is of the bench's layer again: the layers changed, so nothing stands, and the bench
  settles over some ten frames.
- **518.3 freezing_ideal's waiting keeps its mean and has more frames just over the target**: some 80 of 600 between 8.4 and 12 ms,
  for main's 10. They are the frames of the two benches' corrections, one at each step of the labs, and a correction costs what
  it did (some 125 ns). The likely cause, not measured: main's step frames traced every moved pixel at once, missed, and had the
  governor lower the rays' budget; in turns they do not miss, and it takes a frame up to a tenth over the target as kept.
