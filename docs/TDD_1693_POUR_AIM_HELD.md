# TDD 1693: a pour's aim is held as aimed

Judge, on the user's behalf, 2026-12-28 (after the sweep of Stage 1673, whose doubled hand's pace made "half of the bottom layer" mean 58.5 mL in place of 40.07): "the aim is what the player sees under the pointer when it last moved, held as (this layer, this share), or as mL on the mL column. The liquid pouring away never changes it, only the pointer does, and a pixel's nudge moves it by a pixel's worth from where it was."

## What was wrong, found by a trace

1. **The drawn column and the aim read different scales.** A pointer reads the layers' scale frozen when the pour began (`frozen_scale`: three slots, edges 0, 80.1, 160.3 mL); the layers' column was drawn by it only when the pointer already drove that bar (`held_scale = driven && ...`), else by the live layers. A player who looked at the column before moving onto it saw live lines, then aimed on the frozen ones. At the doubled pace more of the top layer had poured when the pointer came, and the same drawn line meant 58.5 mL. Now `held_scale = pouring || tap_fill >= 0`: what is seen is what is aimed at.
2. **A pixel's nudge in a pour's last second poured past the mark.** Any change of the target while a hand's pour runs sets the hand to Waits, and what runs dies away over `BACK_SECONDS`, pouring 1 to 2 mL more past the new target, which cannot come back (the sweep on main: 1.70 mL under at frame 260, 1.76 at 280, 2.03 at 270, up to 1.04 at 290). A band of 2 px (`BAR_BAND_PX`, Judge's bound, the shake the tests already name) around the height the aim was taken at: inside it the pointer is the hand's shake and takes no aim; outside it the aim follows by what goes past the band, so there is no step of 2 px where it lets go (SM1). It holds on both columns and only while a hand's pour to a mark runs (`hand == Pours`: before it runs, and with keys or a tap's fill, a move is a new aim). The target line is drawn at the aim, not the pointer.

## Tests (test_bar_boundaries.cpp, all failing first on main)

- the nudge sweep (1 px for two frames at every twentieth frame of the pour, 0 to 400): half the bottom layer left, 1 mL as it was in Stage 1678's test; main fails at 260 and 280;
- the late pointer: the pointer stays off the column for 2 s of the top layer pouring, the line between the layers stands where it stood (the surface line goes down with the liquid), and half the bottom layer is left (main: the lines moved 35.8 px, 14.2 mL off);
- the true move: 4 px either way at every twentieth frame; the figures below.

## The true move, by frame (left of the bottom layer's half, 40.07 mL wanted; mL)

The pointer is moved 4 px for good at frame kn of the pour (down: asks for 3.2 mL less left, up: 3.2 more). Main is the build before this stage; the figures are what was left minus 40.07.

| kn | down, main | down, here | up, main | up, here |
|---|---|---|---|---|
| 0, 20 | -3.67 | -3.67 | 2.75 | 2.75 |
| 40 | -3.67 | -2.06 | 2.75 | 1.15 |
| 60-120 | -3.65 to -3.50 | -2.04 to -1.89 | 2.79 to 2.92 | 1.19 to 1.32 |
| 140-220 | -3.44 to -3.26 | -1.88 to -1.67 | 2.96 to 3.20 | 1.39 to 1.54 |
| 240 | -3.21 | -1.63 | 1.25 | 1.25 |
| 260 | -3.21 | -1.70 | -1.70 | -1.70 |
| 280 | -3.24 | -1.76 | -1.76 | -1.76 |
| 300 | -3.22 | -1.60 | -0.51 | -0.51 |
| 320-400 | -3.25 | -1.62 | -0.46 | -0.46 |

Before the pour runs (kn 0, 20: its second, the hand's turn) the whole four pixels is the aim (3.2 mL, and the pour's own 0.46 mL past); once it runs, only what is past the band (1.6 mL). The up moves in the pour's last second (kn 260-300) ask for more to be left than still can be: the liquid cannot come back, so what the pour has reached is left, the same on main and here (1.70, 1.76 and 0.51 mL under the aim): the cost of the pour's last second, named, not widened (Judge: "(B), a hand that tilts back at once, is a stage for later if those figures are large"). Nowhere is this stage worse than main.

## Records

No digest moves (the lab and kernel are untouched).
