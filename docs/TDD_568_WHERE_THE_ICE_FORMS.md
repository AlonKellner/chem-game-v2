# Stage 568: where the ice forms (T-REN-ZOOM-15)

After Stage 564 the slowest close view was `freezing_point`'s: 13.9 ms a frame at 6x, every frame. The bath's ice forms and melts a
little at every step of the lab, and each step had all that is seen through the beaker traced or coloured again. All times are on the M3 Pro, the
views of `make census CLOSE=1` (a tutorial played by a person, then its busiest vessel seen 2.4 and 6 times closer).

| Phase | What | Status |
|---|---|---|
| 568.1 | What is traced again, and why | Done (§1) |
| 568.2 | What is held up by height drawn on rows that stay | Built (§2) |
| 568.3 | A pixel coloured again only where the body it reads was drawn anew | Built (§2) |
| 568.4 | A vortex that creeps | Built (§2) |
| 568.5 | Rays that part go on too | Built (§2) |
| 568.6 | The frost Stage 441 puts on the cold beaker | Built (§2) |
| 568.7 | Timed | Done (§3) |
| 568.8 | The user's look | Signed off 2026-12-17 |

## 1. What is traced again, and why

Of 1,382 pixels sampled on `freezing_point`'s vessel at 6x, about 453 were traced again in a frame and none went on untouched. Three causes:

- **The fine ice's haze.** A liquid draws what it holds up from 64 samples between the vessel's floor and its level, each a share of their mean.
  Ice forming at one height moved the mean, and the level with it, so all 64 changed at once.
- **The stirred surface.** The vortex spans many rows. Its level creeps as the ice forms, and each 16th of a pixel had every ray through
  those rows traced again.
- **Rays that part.** A pixel whose rays part started its history again at any change of what lies where it looks, even on rows
  none of them passed (Stage 248's rule, older than the rows Stage 553 keeps).

## 2. The rules (GAME_SPEC §12.3)

- **What is held up, drawn where it was.** The samples stand on a grid fixed to the vessel's floor, as shares of one haze that stays. One is drawn
  anew only where its haze would be seen to have moved from what is drawn. Not for flocs, nor over a bed seen through.
- **A pixel is coloured again only where the body it reads was drawn anew.** The scene says, for each body, which cells of 12 rows
  changed (`TINTS_LIE`). Such a change traces no ray. A pixel none of whose reading rows changed goes on as it was.
- **A vortex that creeps.** A stirred surface is drawn as it was until a part of it has gone a quarter of a pixel, not a 16th.
- **Rays that part go on too**, where none of them, the corrections' included, passed a changed row.

**The frost.** Stage 441 landed while this stage was being built. It puts frost on the cold beaker's outside, and the same view went from 14 to 38.7 ms a
frame. Two causes, two rules:

- Every pixel read the frost's texture at 4 x 4 places in it, each looking through nine crystals' cells, and four of the frame's passes read every pixel.
  It is read once now, its edges blended over the pixel's width. The passes' sum at 6x went from 38.6 to 19.9 ms.
- Each ring of the frost was drawn anew when its optical depth had moved by a hundredth, finer than can be seen, and each at its own moment: some part
  of it every third frame, and the rays through it traced again. A frost is told now by the light through it, as a mist is, and by its
  crystals' reach, and rings nearly due are drawn anew with the one that is. All of it every 17th frame: the samples traced again in a frame went from 558 to 314.

**Tried and dropped**: the haze's changed rows told to the rays, as the level's are. A haze moves no ray, yet every ray through those rows was then traced
again: 1,100 pixels of the 1,382 in place of 453.

A vortex whose rim moved at each 16th of a pixel and whose rays were traced for where it had been, up to half a pixel away: the rays were then not those of
what is drawn (**O12** failed), and a shared corner's ray and a pixel's own were of two surfaces.

The same samples after the rules: 273 traced again in a frame, about 755 untouched. The mixtures go from 84 to 46, fizz from 37 to 31, Charles's
flask from 14.9 to 11.8, the mountain from 20.9 to 17.1, boiling_point from 40.9 to 34.5. These counts were taken before Stage 441 was merged.

## 3. Measured

**A frame as a player has it**, the governor on, held: the mean, the worst, and how many of 96 frames took over 8.33 ms. Two turns of each tree, this one and
main at 732e99b90 (Stage 441 in both), turn about.

| At 6x | main | this stage |
|---|---|---|
| freezing_point | 38.1 and 38.0 ms, worst 41 and 41, 96 and 96 over | 14.7 and 14.7 ms, worst 22 and 22, 81 and 81 over |
| mountain | 19.6 and 19.8, worst 29 and 30, 96 and 96 over | 8.1 and 8.1, worst 14 and 14, 41 and 40 over |
| boiling_point | 18.1 and 17.7, worst 23 and 22, 96 and 96 over | 8.3 and 8.1, worst 13 and 12, 42 and 30 over |
| mixtures | 14.8 and 15.2, worst 26 and 27, 84 and 84 over | 11.4 and 11.8, worst 22 and 22, 75 and 76 over |
| fizz | 11.6 and 11.6, worst 18 and 18, 72 and 72 over | 8.5 and 8.5, worst 14 and 14, 49 and 48 over |
| charles | 11.1 and 10.8, worst 26 and 26, 89 and 84 over | 7.4 and 7.4, worst 21 and 21, 25 and 23 over |
| divider | 7.2 and 7.3, worst 8 and 9 | 7.2 and 7.4, worst 9 and 9 |

At 2.4x the mountain goes from 18.0 and 17.8 ms to 9.2 and 9.3, boiling_point from 10.2 and 10.3 to 8.8 and 7.6, fizz from 8.7 and 8.7 to 6.0 and 5.9, the
mixtures from 9.5 and 9.6 to 7.8 and 7.9. Charles's flask (5.5 and 8.2 to 5.2 and 5.1) and the divider (7.8 and 7.8 to 5.1 and 7.6) have turns as far
apart as the trees are. freezing_point is as it was (6.7).

What steams had Stage 441's cost too: a mist on the glass is read as a frost is.

**The pictures** as each view is held, this stage's against main's, and main's against itself: pixels of 2,073,600 that differ by more than 8 of 255, and by more than 24.

| | this stage against main | main against main |
|---|---|---|
| freezing_point 2.4x | 4,138, 232 | 0, 0 |
| freezing_point 6x | 321, 52 | 5,572, 2,350 |
| boiling_point 2.4x | 1,314, 279 | 0, 0 |
| boiling_point 6x | 1,953, 9 | 0, 0 |
| mountain 2.4x | 12,616, 8 | 12,025, 38 |
| mountain 6x | 1,520, 57 | 0, 0 |

Nothing of it shows by eye at 6x in the freezing mixture or the mountain.

**The screenshots against the truth** (`make screenshots`, O4), twice a tree. Since Stage 441 the script gave up after three shots, waiting for the last
microgram of the demo's oxide, which the demo now leaves to its next boil (under 0.1 g: Stage 538 makes the same change). With all 15, main is over its
record in two shots, and so is this stage:

| | main | this stage | recorded |
|---|---|---|---|
| 4_boiling | 3 and 5 | 11 and 8 | 2 |
| 4_infrared | 20 and 16 | 12 and 16 | 7 |
| all 15 | 34 and 31 | 32 and 38 | 38 |

The boiling shot's worst pixels lie on the boiling liquid's surface, not on its glass's coat. The record is left as it is: main's
over it too.

## 4. Tests

`native/tests/game/test_lay.cpp`:

- A haze thickening at one height is redrawn there alone, and the cells told are those it was redrawn on.
- `freezing_point` seen close: a third or more of the pixels that were coloured again go on as they were (none did), and each shows what it would
  read again (**O48**).
- A frost growing for 2,000 steps is drawn anew 31 times, all its rings together, never further from what is there than can be told.
- A vortex whose level creeps is drawn anew no more than once each quarter of a pixel.

`test_kept.cpp`'s picture with kept beams against the one with none leaves out a pixel that one of them began again over the same estimate: a pixel
whose rays part now goes on with its 98 points where the other has 8, whose noise the test read as a difference.

**O43** now holds the haze at each drawn row to a colour's limit, and a stirred surface to a quarter of a pixel. It fires on a sample half as thick again
and on a surface past its hold.

Main's sanitizers found Stage 564's `lay.8` reading past a table: the lowest layer of a vessel read the index of the band under it, which it has
none of (`middles` empty, its last index wrapping round), though only a layer that joins the band under it uses that index. It is read now only
there; the pictures are the same, since the index was never used where it was wrong.

## 5. What stays open

- **freezing_point** at 6x takes 14.7 ms. Its full pass spends 0.29 us a pixel on some 33,000 pixels a frame, as rays through the whole vessel are traced again over
  eight frames: at each 17th frame for the frost, and about every tenth when the vortex's depth jumps by some 3 px. Stage 567 (what nears a balance) may
  end the second.
- A growing frost's move could be taken up by tiles in turns, as a slight move of an index is (`O49`).
- `make screenshots`: 4_boiling and 4_infrared are over their record on main since Stage 441, and on this stage (§3).
- **mixtures** at 6x: 11.6 ms, its worst frames 22. **charles**: its worst 21.
