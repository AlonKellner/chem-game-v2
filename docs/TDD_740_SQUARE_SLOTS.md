# TDD 740: a screen square lists 31 bodies (Stage 740)

Stage 591's SM1 rows, owned by Wall (the user, inbox request 170: "fixed forward"). The first of them, hardness step 2
"Until it is empty" (the flask: 6 tiles, by 10.4), was not 591's wall at all. The screen is cut into squares, each
listing the bodies that reach into it, at most fifteen; a sixteenth pushed out the furthest. Under a pipette's falling
stream (15 to 16 pieces 1.7 px wide in one square of the flask's neck) the flask, the furthest, was left out of that
square: its glass was not drawn there for three seconds, from when the stream filled the square until it turned to drops.
591 only moved the timing that brought it out.

How it was found: the "after" frame's table copied into the frame before reproduces the change, and bisecting the
table leaves one value, the square's first slot (the flask's body, 4 -> 39).

**Status: built.**

| Phase | What | Status |
|---|---|---|
| 740.1 | The cause of hardness 2 (a probe of the frames, the table bisected) | Done |
| 740.2 | A: the least covering body goes (question 271) | Taken back (§1) |
| 740.3 | C: 31 slots, the old rule past them (question 301); its cost by `make pass-cost` | Done (§2) |
| 740.4 | The full smooth walk on the final commit; the records | §3 |

## 1. The rule tried first, and why it was taken back

The inbox chose (question 271, A): when a square is full, the body covering the least of it goes. It cleared hardness 2,
and two of main's own standing rows in extraction (39, 47). It made mixtures step 11 worse: a frame of "the screen's own"
by 78.1. At that view a square is 135 px, not 40 (the grid is the layout's, at the view). Fifteen bodies stood in one
square: the column's glass pieces, the flask, the burner, the tripod's parts. The sixteenth, a small opaque piece by the
tripod's ring, covered least of that big square, so A refused it and half the ring went for a frame. A square's area
is not what is seen: a thin opaque bar shows more than a glass pane's grazing edge, and a body's own size fails the same
way (the tripod's bar is smaller than the glass pieces).

## 2. Thirty-one slots

The inbox chose (question 301, C): 31 slots (`GRID_VECS` 8), the old rule past them, measured by `make pass-cost`; a
frame cost beyond noise would have sent it to a measure weighted by what each body is.

A pixel's loop stops at its square's count, so a pixel reads only the bodies its square lists: more slots cost nothing
where squares are not crowded. The table grows by 48 x 27 x 4 vec4s.

`make pass-cost` on the M3 Pro, the mean frame (ms), one pair of runs in each order (the first run of a pair is about 10 %
slower, whichever it is):

| Mark | 740 first | main second | main first | 740 second |
|---|---|---|---|---|
| settled | 1.48 | 1.28 | 1.47 | 1.28 |
| carry | 3.02 | 2.79 | 2.83 | 2.80 |
| pour | 4.94 | 4.47 | 4.59 | 4.43 |
| rest | 5.23 | 4.63 | 4.81 | 4.65 |
| stir | 5.45 | 5.14 | 5.25 | 5.21 |
| fast | 3.55 | 3.23 | 3.33 | 3.25 |
| infrared | 3.92 | 3.36 | 3.35 | 3.35 |

Each run first is alike (740 or main), and each run second.
No cost beyond noise.

The walk of 591's six experiments on it (run 51102715096): hardness and demo clean; mixtures 11 (main's row, 21.2) gone,
the same overflow; extraction 39 and 47 (main's standing rows) gone; alum 19 gone. What stands: separating_funnel 14
(591's, not the overflow), alum 4 and 5 (cleared by Stage 683), alum 18 (Stage 588's, Smooth's).

## 3. Records

Pending: the full walk on the final commit.

## 4. Open

Wall's rows not this overflow, for the next stage: separating_funnel 14 (591), heating_curve 12 (692), triiodide 17
(712), freezing_ideal 8 (670's bath ice pile top).
