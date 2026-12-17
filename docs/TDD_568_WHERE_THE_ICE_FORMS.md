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
| 568.6 | Timed | Pending (§3) |
| 568.7 | The user's look | Pending |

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

**Tried and dropped**: the haze's changed rows told to the rays, as the level's are. A haze moves no ray, yet every ray through those rows was then traced
again: 1,100 pixels of the 1,382 in place of 453.

A vortex whose rim moved at each 16th of a pixel and whose rays were traced for where it had been, up to half a pixel away: the rays were then not those of
what is drawn (**O12** failed), and a shared corner's ray and a pixel's own were of two surfaces.

The same samples after the rules: 273 traced again in a frame, about 755 untouched. The mixtures go from 84 to 46, fizz from 37 to 31, Charles's
flask from 14.9 to 11.8, the mountain from 20.9 to 17.1, boiling_point from 40.9 to 34.5. These counts were taken before Stage 441 was merged.

## 3. Measured

TIMES_HERE

## 4. Tests

`native/tests/game/test_lay.cpp`:

- A haze thickening at one height is redrawn there alone, and the cells told are those it was redrawn on.
- `freezing_point` seen close: a third or more of the pixels that were coloured again go on as they were (none did), and each shows what it would
  read again (**O48**).
- A vortex whose level creeps is drawn anew no more than once each quarter of a pixel.

**O43** now holds the haze at each drawn row to a colour's limit, and a stirred surface to a quarter of a pixel. It fires on a sample half as thick again
and on a surface past its hold.

## 5. What stays open

OPEN_HERE
