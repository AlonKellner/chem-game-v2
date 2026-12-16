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
| 550.5 | Timed | PENDING |
| 550.6 | The user's look | |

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

PENDING

## 5. What it gives up

PENDING
