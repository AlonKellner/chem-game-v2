# Stage 534: the lone slow frames of a close view (T-REN-ZOOM-9)

Since Stage 511 a close view holds its frames on the mean, and one frame in some fifty took two to four times as long: the
first of an arrival (a zoom, a pan), and one where what a vessel holds is drawn anew. Each is one hitch. All times are on the
M3 Pro, the zoom play (`data/plays/zoom.json`: Le Chatelier's three tubes standing in their bath, from the fit to 6x).

## 1. What they were

**Where a liquid is drawn anew: 25 ms at 6x, 15 to 18 at 3.8x.** Stage 495 colours changed pixels in turns, at a stride set
by a count kept of them from frame to frame. Since Stage 496 a liquid is drawn anew only when it has moved visibly, seldom
more than once in a second or two. By then the count has fallen to none, so the frame coloured every pixel at once: 188,000
to 196,000 at 6x, 19 ms of the lean pass. (Where the liquid was drawn anew again two frames later, the count was known and
the colouring took 8.5 ms.)

**An arrival's first frame: 33 to 35 ms at 6x, 25 at 3.8x, 16 to 18 at 1.6x, 10 at 2.4x.** The passes come to half of that at
most. The rest was no pass at all. The pool of kept beams (Stage 33) grew with what the view needs: a new buffer, cleared, and
the old one copied into it.

| Arriving at | The pool | Time |
|---|---|---|
| 1.6x | 91 to 142 MB | 8.7 ms |
| 2.4x | stands | none |
| 3.8x | 142 to 307 MB | 17.7 ms |
| 6x | 307 to 384 MB | 23.2 ms |

## 2. The rules (GAME_SPEC §12.3)

- **A frame counts its own changed pixels** (`colour_stride_past`). Once as many have come as the stride has room for under
  the rays' budget, the rest wait by the longest stride, eight frames. A turn at the longest stride is a turn at every
  shorter one, so no pixel waits longer than before. **O42** now holds the first frame of a change too, which it left out.
- **The screen's pool is made whole at once**, 384 MB as the game opens, and a closer view finds it there. A side-by-side
  screen's still grows with its view: it has a quarter of the pixels, and two more whole pools would be 768 MB.

## 3. Measured

A player's governed frames (`make pass-times PLAY=data/plays/zoom.json GOVERNED=1 TURNS=3 WITH="LAB_KEPT_WHOLE=0,LAB_FIRST_TURNS=0"`),
three turns of each; the frame in which the play takes its picture left out.

| Mark | The worst frame of three turns, ms: before | now | Frames over 16.7 ms: before | now |
|---|---|---|---|---|
| arriving at 1.6x | 17.8 | 10.5 | 2 | 0 |
| arriving at 2.4x | 12.7 | 10.7 | 0 | 0 |
| arriving at 3.8x | 24.8 | 10.0 | 3 | 0 |
| settling at 3.8x | 17.0 | 10.9 | 3 | 0 |
| held at 3.8x | 18.0 | 14.1 | 3 | 0 |
| arriving at 6x | 34.6 | 15.1 | 3 | 0 |
| settling at 6x | 24.8 | 13.9 | 6 | 0 |
| held at 6x | 24.8 | 16.0 | 3 | 0 |

Twenty-three frames over 16.7 ms of the close views' 2,556, and none now. The mean frames are within the turns' range of each
other, but arriving: 8.4 ms at 6x from 9.2, 6.8 at 3.8x from 7.7.

**The picture.** Settled, the screenshots' fifteen views against the truth (O4), the same hour: 29, 30 and 31 pixels visibly off
in all; 33 and 30 with both rules off; 38 in the record. One view is over its own record in every run, with or without the
stage: the boiling flask, 7 each time (9 and 10 with the rules off) for 2 recorded on 2026-12-12 (Stage 442).

**What it gives up.** Memory: the game holds 384 MB of the GPU's from its start, where a bench at its fit took 91 and the first
close zoom took the rest. A liquid drawn anew reaches some of its pixels up to seven frames (58 ms) later than the others, as a
steadily changing one has since Stage 495.

## 4. Tried and left out

**An arrival's corners in turns.** The corners' pass traces the whole lattice in an arrival's first frame (3 to 9 ms), for
pixels traced over the twenty after it. With each corner waiting for the first of its four pixels, the first frame was no
shorter and the next eight were longer (3.8x: 10 ms from 7.5, the corners 3 ms in each): the corners of one frame are then
scattered, and a GPU's group runs as long as its slowest.

## 5. Open

- An arrival's first frame at 6x is still 13 to 15 ms (one refresh late): the corners' 6 to 9 ms and the wall's 4, on a GPU
  that has wound down while the view moved.
- The first dozen frames of a bench just opened, and the lift of the rays' limits at the fit: 13 to 17 ms (`settle fit`).
- A side-by-side screen's pool still grows at its closer views.
- `make screenshots` fails on the boiling flask's record (above), on main too. Which stage since 442 moved it is not shown.

## 6. Tests

- `test_work.cpp`: the rule; a change after a quiet time under the least budget is coloured within it from its first frame and
  whole within eight, where by the count kept alone every pixel is coloured in the one frame and **O42 fires** (its self-test).
- `LAB_PASS_TIMES` prints what the timing lacked: `PK` (the pool made or grown, its milliseconds), `PR` (a view's change
  resampled), `PW` (the pixels changed, moved or arrived in the frame, and the count kept).

## 7. Phases

| Phase | What | State |
|---|---|---|
| 1 | The slow frames taken apart, pass by pass and by what is no pass | done |
| 2 | A frame's own changed pixels counted; O42 extended | done |
| 3 | The pool whole at once; the corners' turns tried and left out | done |
| 4 | The user's look and the sign-off | signed off (2026-12-16) |
