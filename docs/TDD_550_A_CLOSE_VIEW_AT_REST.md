# Stage 550: a close view at rest (T-REN-ZOOM-12)

A vessel seen six times closer took 10 to 14 ms of the GPU's passes in a frame where nothing had changed. All times are on the
M3 Pro, the views of `make census CLOSE=1` (a tutorial played by a person, then its busiest vessel seen 2.4 and 6 times
closer).

| Phase | What | Status |
|---|---|---|
| 550.1 | What a frame at rest is, and where its time goes | Done (§1) |
| 550.2 | Each square of the screen says when what is read there has changed | Built (§2) |
| 550.3 | A tile at rest is left alone by the screen's, the corners' and the lean pass | Built (§2) |
| 550.4 | The air's shimmer drawn only where the wall it moves has an edge | Built (§2) |
| 550.5 | Timed | Done (§4) |
| 550.6 | The user's look | Signed off 2026-12-17 |

## 1. What a frame at rest was

Held at 6x, the Dumas flask in its bath. Each pass ended and waited for, the median frame:

| | screen | corners | lean | full | corrections | meter | all |
|---|---|---|---|---|---|---|---|
| dumas | 5.5 ms | 1.5 | 1.9 | 3.4 | 0.9 | 0.7 | 14.0 |

Nothing moved there. What the scene brought to each frame was counted (`revision` and what differed in the tables):

- **Half of the frames had the same scene, to the bit**: the lab steps 60 times a second and the screen is drawn 120.
- **In the other half, a still vessel differs by its temperature alone**, which shows in no visible light under 500 K, and by
  the air's shimmer about its burner. Its shape or what it holds changed in 2 to 21 frames of 96 (dumas, charles, mixtures).
  What boils or fizzes does change at each of the lab's steps (boiling_point, mountain, fizz).

The passes asked each pixel all the same. To find that a pixel has nothing to do is to find what it looks through: every body
of its square, its outline, its layer, the writing on the glass. The screen's pass did it for every pixel of the screen, the
lean pass again for every pixel of the vessels' rectangles (985,000 here), the corners' pass for every corner of them.

**And the bare wall by a burner was drawn at every frame.** Two thirds of the screen's tiles (21,800 of 32,640) stood within
the shimmer's reach at 6x, some of them under the panels. The air bends a line of sight by 1 mm on the wall at its most, and the wall
is even cells with a line between: nearly every one of those pixels was drawn as it was.

## 2. The rules (GAME_SPEC §12.3 "A tile at rest", §12.5 "Heat shimmer")

- **The squares speak.** Each square of the screen's grid holds a signature of all that is read there to find what a pixel
  looks through (`optics_squares`, at the scene's composing). A temperature is in it only where light depends on it.
- **The screen's pass goes by tiles**, a group of the GPU's each (2 by 32 pixels, the tile the turns are taken by). It looks
  at a tile's pixels, and keeps whether all had nothing to do or waited for a batch, the most any asks and what they ask
  together. While the squares say the same, the next frames ask the tile's turn alone: one group's first thread adds
  what is asked.
- **The lean pass and the corners' pass go by what it kept.** Where no square of the screen speaks, the corners' pass does
  not run.
- **Never at rest:** bubbles or a flame at the frame's phase, a display whose exposure moves, a history started again, a
  view's change.
- **The shimmer is drawn where the wall has an edge to move.** A bend is held to 0.008 rad, some three times the most
  measured; a pixel with one light about it for as far as that is left as it is.

## 3. Tests

`native/tests/game/test_rest.cpp`:

- **O46** through six plays: every pixel whose squares say what they said looks through what it did.
- Frames that leave what rests alone are the frames that look at every pixel, value for value (O41's check), settling, carried,
  poured and stirred; the check fires on frames that do not ask the squares.
- A body a thousandth of a degree warmer says nothing; in the infrared it does; a vessel moved speaks in 6 squares of 1,296.
- The air bends by under three quarters of its bound at 4x and 8x by a flame and a vessel over one, and a pixel over an even
  wall shows the same at three phases.

## 4. Measured

**Dumas held at 6x, each pass waited for**, the median frame (the jobs the passes are given are the same in both):

| | screen | corners | lean | full | corrections | meter | all |
|---|---|---|---|---|---|---|---|
| before | 5.5 ms | 1.5 | 1.9 | 3.4 | 0.9 | 0.7 | 14.0 |
| the tiles at rest | 5.3 | 0.1 | 1.2 | 3.4 | 0.9 | 0.7 | 11.6 |
| and the even wall left as it is | 1.9 | 0.1 | 1.2 | 3.4 | 0.9 | 0.5 | 8.1 |

**A frame as it runs** (nothing waited for), the governor off so that both draw the same: the mean frame in milliseconds, two
turns of each, turn about, `LAB_TILE_REST=0` against the tree:

| | a person acting | held at the fit | held at 2.4x | held at 6x |
|---|---|---|---|---|
| dumas | 2.70 → 2.15 | 3.27 → 2.72 | 4.88 → 3.46 | 13.2 → 10.2 |
| alum | 2.51 → 2.12 | 3.68 → 3.39 | 4.03 → 3.43 | 9.4 → 7.9 |
| boiling_point | 3.24 → 2.36 | 4.72 → 4.07 | 5.17 → 4.43 | 12.0 → 11.0 |
| mixtures | 3.13 → 2.40 | 3.12 → 2.55 | 11.1 → 9.7 | 28.7 → 26.9 |
| divider | 2.33 → 1.71 | 4.87 → 4.44 | 11.4 → 10.6 | 26.0 → 24.8 |
| mountain | 2.69 → 1.92 | 4.89 → 4.41 | 14.8 → 14.2 | 25.8 → 24.8 |
| fizz | 2.95 → 2.17 | 7.25 → 6.75 | 17.8 → 17.1 | 26.3 → 25.3 |
| charles | 2.65 → 1.95 | 4.01 → 3.37 | 9.9 → 9.1 | 22.3 → 21.8 |

Every frame of the game gains half a millisecond to a whole one, not the close views alone; a close view where little changes
gains 1.5 to 3. `LAB_TILE_REST=0` still draws no
shimmer over the panels or past the view, so it is a little better than the stage's base.

**As a player has them, the governor on** (the mean frame, two turns of each; the machine was at other sessions' builds for a part
of it, so the lower turn of each): a person acting 2.1 to 3.1 ms from 2.6 to 3.8; and held at 6x

| | dumas | charles | mixtures | boiling_point | mountain | fizz | divider | alum |
|---|---|---|---|---|---|---|---|---|
| before | 10.2 ms | 12.2 | 12.7 | 8.7 | 10.0 | 12.1 | 11.8 | 7.3 |
| after | 9.9 | 10.8 | 11.3 | 8.1 | 9.6 | 11.9 | 11.3 | 6.7 |

The governor gives a part of what is spared back to the rays, so a governed frame gains less than the one above. One mark was
slower: the mixtures held at 2.4x, 9.5 and 9.7 ms against 7.8 and 9.0 (the limits' level 0 in all four). With the governor off
the same mark went from 11.1 to 9.7; the governor's budget a frame is not in the logs, so which of the two it was is not known.

**The pictures** at 2.4x and 6x of dumas, boiling_point and fizz, the rule against none: no pixel over 4 of 255 off in three of
the six, 8 in one, none off at all in one. The boiling point at 6x has 1,762 pixels off, 998 by more than 4; two runs of
the same tree have 2,098 and 906 (which thread of the GPU takes a frame's last rays is not the same from run to run).

**The screenshots against the truth** (`make screenshots`, O4): 35 and 30 pixels visibly off in two runs, 40 with
`LAB_TILE_REST=0`, 38 recorded. 4_boiling and 4_infrared are over their record in all three, as 4_boiling is on main.

## 5. What it costs, and what stays open

- 16 bytes a tile on the GPU (0.5 MB at 1920 by 1088) and 10 kB a scene for the squares; signing them takes 0.05 ms of the scene's
  composing.
- **What changes is not at rest.** A bath with convection, a fizzing or boiling vessel changes what its pixels hold at each of
  the lab's steps, and at 6x that is most of the screen: 22 to 27 ms ungoverned. Those views want the passes' own work
  cheaper, not skipped.
- Dumas at 6x still traces some 11,000 pixels a frame with nothing changed: those past the pool of kept beams (Stage 549's).
