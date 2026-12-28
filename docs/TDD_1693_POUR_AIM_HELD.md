# TDD 1693: a pour's aim is held as aimed

Judge, on the user's behalf, 2026-12-28 (after the sweep of Stage 1673, whose doubled hand's pace made four Stage 1678 bar cases fail): "the aim is what the player sees under the pointer when it last moved, held as (this layer, this share), or as mL on the mL column. The liquid pouring away never changes it, only the pointer does, and a pixel's nudge moves it by a pixel's worth from where it was."

## What was found

1. **The four failing bar cases (`bar target by side`, :640, :667, :739, :779) were the fixtures'.** "Half of the bottom layer" was found from the layers' column's top line, which is the liquid's surface and goes down as the top layer pours: at the doubled pace more had poured when the pointer came, the line stood higher and half of "the layer" meant 58.5 mL for 40.07. The fixtures now read the bottom layer's slot (from the line above it to the bar's foot). The drawing needed no change (a first reading that it did was refuted by the review: every bar a pour drives is drawn driven). The late-pointer test guards that on main too.
2. **A pixel's nudge in a pour's last second poured past the mark.** Any change of the target while a hand's pour runs sets the hand to Waits, and what runs dies away over `BACK_SECONDS`, pouring 1 to 2 mL more (the sweep on main: 1.70 mL under at frame 260, 2.03 at 270, 1.76 at 280).

## The mend (`bar_follow`, `hand_frame`)

While a hand's pour to a mark runs (Pours, and the Waits its own move sets): a pointer within `BAR_BAND_PX` = 1.1 px of the height the aim was taken at is no new aim; past it the aim comes up to `BAR_LAG_PX` = 0.5 px behind the pointer without a step (at the band's edge it stays where it was); a crossing to the other column is always a new aim (Stage 1678); and a pointer that stands (not one that moves: its count starts again) inside the band, off the aim, for `BAR_DWELL_S` = 0.25 s is meant; the band holds in every Waits of a hand's pour to a mark, the first wait after the approach included, where the aim stands, and is the aim (a nudge lasts a frame or two). The band is Judge's 2 px made smaller: Stage 1678's own checks (the line under the pointer to 1.5 px, half a layer to 1 mL) cannot hold with a band of 2 px, and none of them was loosened. The dwell is there because a pointer slowing to a stop in steps under a pixel was swallowed by the band (the line 1.54 px off at :589; main passes it).

## Tests (test_bar_boundaries.cpp)

- the nudge sweep (1 px for two frames at every twentieth frame, 0 to 400): half the bottom layer left, 1 mL as in Stage 1678: fails on main at 260 and 280, passes;
- a true move of 4 px each way at each twentieth frame (below), a move over eight frames (the line steps by no more than 1 px a frame), a level crossing mid-pour (the line is at the pointer, within the marks' snap), the late pointer (a guard: main holds it as well, with the fixture mended);
- a hand that trembles by fractions of a pixel for a second, never standing, leaves the aim (fails without the dwell's restart on a move);
- all 16 `bar target by side` cases pass at the doubled pace (Stage 1673's build) and at pace 1.

## The true move, by frame (left of the bottom layer's half, 40.07 mL wanted: mL over; 4 px = 3.2 mL)

| kn | down | up |
|---|---|---|
| 0, 20, 40 | -3.67 | 2.75 |
| 60-120 | -3.65 to -3.50 | 2.79 to 2.92 |
| 140-220 | -3.45 to -3.24 | 2.99 to 3.19 |
| 240 | -3.26 | 1.49 |
| 260 | -3.25 | -1.63 |
| 280 | -3.23 | -1.80 |
| 300-400 | -3.22 to -3.20 | -0.51 to -0.46 |

A true move is the aim once it is held a quarter second: within 0.25 mL of what main leaves at every frame (main: 1.25, -1.70, -1.76 at 240, 260, 280 for up). The moves up in the pour's last second ask for more to be left than still can be: the liquid cannot come back, so what the pour has reached is left (1.6 to 1.8 mL under): the cost of that second, named, not widened. A pointer standing still after a layer's slot has drained keeps its aim (the slot is the aim's own).

## Cases that pass on main without the stage

One nudge-sweep case fails on main, and is the stage's reason; the others guard what the band must not cost:

passes on base: bar target by side: at a person's pace, a pour aimed part way up a layer leaves that share of it, a hand's shake not moving it (Stage 1678): its fixture now reads the bottom layer's slot, not the surface line, and the case still holds what Stage 1678 made it hold on main (a shake is no aim); it moved with the fixtures' mend, not with a behaviour
passes on base: bar target by side: at a person's pace, a pointer coming late to the layers' column, the top layer having poured meanwhile, aims at what it sees: the line between the layers stands, and half the bottom layer is left (Stage 1693: a guard; main holds it too): a guard: the late pointer aims at what it sees on main as well (the cause of the pace-2 fault was the fixture, not the drawing); it keeps the claim from coming back
passes on base: bar target by side: at a person's pace, a true move of the pointer by four pixels either way, at any frame of the pour, leaves what it asked for by what has not yet poured, and the band of two pixels is no step (Stage 1693, Judge: the sweep of a true move): a guard against the band's cost: a true move that is held is the aim on main and here alike (within 0.25 mL), and the band's step is no more than a pixel; it fails when the band swallows a move
passes on base: bar target by side: at a person's pace, a move of four pixels over eight frames moves the aim by no more than the pointer does a frame and a pixel, and a nudge after it is a pixel's worth (Stage 1693): a guard against the band's cost: main follows the pointer one to one, so a move over frames steps by no more than its own pixels there; it fails if the band's release steps the line
passes on base: bar target by side: at a person's pace, crossing from the layers' column to the mL column at one height mid-pour is a new aim, the band no hold on it (Stage 1693): a guard of the band's one wired exception: main aims at every crossing; it fails if the band holds a crossing (the review's blocker)
passes on base: bar target by side: at a person's pace, a true move of the pointer by four pixels either way, at any frame of the pour, leaves what it asked for by what has not yet poured, and the band is no step (Stage 1693, Judge: the sweep of a true move): a guard against the band's cost, as the others: a true move that is held is the aim on main and here alike (within 0.25 mL); it fails when the band swallows a move

## Records

No digest moves (the lab and kernel are untouched).
