# Stage 1747: the rendering guard, phase 1 (studies only)

The user (inbox/user_words.md, 2026-12-29): 15:31Z a fast per-pixel frame (a straight z chord, absorbance only, few
spectral bands), shown where a slow pixel is unsettled and very different from it; 15:38Z settled truth > slow > fast >
flat; 15:40Z the fast frame for low-resource machines and the web; 16:42Z "The threshold for fast & unsettled agreement
may be low, tune it using the actual target image and try to minimize the error." Phase 1 measures before anything is
built into the pass; phase 2 waits for the Judge.

## How it was measured

`chem_tool study carry --guard 4,8,16 --guard-flat 1` (`native/hosts/headless/carry.cpp`), on GitHub's runners, step 6
(the truth on every 6th pixel of what each mark's moves cross), the plays carried, carried_over, carried_opaque, poured
(each near mark alone: the frames hold 1.4 M stepped pixels), view_moves (pans together, each zoom alone), emulsion (no
truth read: nothing in it moves). Per judged pixel, against the settled truth (`tear.hpp`'s `truth_now`), on the eye
metric: flat (one colour per body), fast (`optics_straight`: each vessel in its own turned frame, the chord across its
outline at the pixel, wet below its level along the room's up, the glass by Schlick reflection; K bands; "mean chord" a
body's mean chord for every pixel), slow (the pass), the ceiling (for each unsettled pixel whichever of fast and slow is
nearer the truth) and the plain rule (unsettled and eye(slow, fast) > T shows fast) for T in 0, 1, 2, 3, 4, 6, 8, 12, 16,
24, 32, 48. O50 (torn share, holes, jumps) is read for slow, the ceiling and fast alone as pictures in their own right.
Runs: run/stage-1747/3975ff864, 0faccc1a0, be055d8cb.

## Per scene

Mean eye error against the truth (pixels judged); O50 frames are frames over a limit (20 % torn, or holes).

| scene | flat | fast (K 4) | slow | best plain T | ceiling | fast within 8 | O50 frames slow / ceiling / fast | worst torn slow / ceiling | bad that PixelState trusts | swaps back / swaps |
|---|---|---|---|---|---|---|---|---|---|---|
| poured tilt far | 9.11 | 3.40 | 2.10 | T 48: 1.94 | 1.24 | 86.6 % | 0 / 0 / 10 | 18.50 / 13.21 % | 2.0 % of 649 | 770 / 1469 |
| poured held far | 15.27 | 4.92 | 2.11 | T 48: 2.30 | 1.70 | 81.9 % | 1 / 1 / 27 | 24.70 / 20.22 % | 0.0 % of 875 | 383 / 763 |
| poured upright far | 15.30 | 5.07 | 2.33 | T 48: 2.45 | 1.78 | 81.8 % | 2 / 0 / 6 | 36.00 / 26.32 % | 0.0 % of 796 | 454 / 921 |
| view_moves pan | 0.70 | 0.19 | 0.08 | T 48: 0.08 | 0.05 | 99.5 % | 0 / 0 / 41 | 0.10 / 0.49 % | 10.0 % of 40 | 1068 / 1622 |
| view_moves pan back | 0.71 | 0.18 | 0.07 | T 48: 0.07 | 0.05 | 99.6 % | 0 / 0 / 0 | 0.10 / 0.20 % | 6.1 % of 33 | 1295 / 1886 |
| carried across | 6.82 | 1.92 | 0.93 | T 48: 1.04 | 0.60 | 92.0 % | 1 / 2 / 37 | 16.70 / 11.54 % | 0.9 % of 820 | 2033 / 4581 |
| carried before another | 4.93 | 2.43 | 1.41 | T 48: 1.42 | 0.85 | 90.0 % | 0 / 0 / 8 | 10.20 / 4.19 % | 2.7 % of 1974 | 3012 / 6110 |
| carried set down | 6.82 | 3.34 | 1.96 | T 48: 2.19 | 1.18 | 88.5 % | 0 / 0 / 3 | 15.40 / 10.00 % | 6.3 % of 1256 | 1201 / 2430 |
| carried close | 4.74 | 3.22 | 1.54 | T 48: 1.87 | 0.96 | 88.6 % | 0 / 0 / 4 | 9.20 / 4.85 % | 5.6 % of 7047 | 9622 / 19699 |
| carried to pour | 3.29 | 1.51 | 0.87 | T 48: 0.94 | 0.49 | 94.0 % | 0 / 0 / 17 | 8.30 / 2.88 % | 6.3 % of 1050 | 1682 / 3797 |
| carried pour | 12.66 | 3.73 | 2.14 | T 48: 2.22 | 1.46 | 86.2 % | 0 / 0 / 13 | 15.70 / 10.26 % | 2.0 % of 1822 | 1147 / 2199 |
| carried upright | 11.29 | 3.88 | 2.10 | T 48: 2.26 | 1.47 | 85.6 % | 4 / 0 / 10 | 25.40 / 16.67 % | 0.0 % of 1456 | 932 / 1987 |
| carried_over over another | 5.94 | 4.71 | 1.86 | T 48: 2.18 | 1.34 | 80.9 % | 0 / 0 / 8 | 9.20 / 8.09 % | 5.3 % of 8137 | 11796 / 24166 |
| carried_over past both | 6.37 | 4.75 | 2.07 | T 48: 2.19 | 1.49 | 80.6 % | 0 / 0 / 15 | 8.20 / 7.86 % | 1.0 % of 10587 | 16808 / 33946 |
| carried_opaque camera over | 0.55 | 0.10 | 0.09 | T 24: 0.07 | 0.05 | 99.7 % | 0 / 0 / 0 | 2.00 / 0.00 % | 0.0 % of 162 | 3404 / 6401 |
| carried_opaque burner over | 0.40 | 0.10 | 0.13 | T 12: 0.07 | 0.06 | 99.6 % | 0 / 0 / 0 | 0.30 / 0.00 % | 0.0 % of 11 | 10 / 16 |
| poured tilt near | 3.45 | 2.93 | 1.77 | T 48: 1.77 | 1.22 | 88.4 % | 0 / 0 / 4 | 8.90 / 7.06 % | 3.2 % of 23396 | 53612 / 111332 |
| poured held near | 7.22 | 3.35 | 1.32 | T 48: 1.25 | 0.82 | 85.7 % | 3 / 1 / 32 | 25.90 / 14.22 % | 0.1 % of 23022 | 7194 / 15544 |
| poured upright near | 5.95 | 3.23 | 1.38 | T 48: 1.25 | 0.86 | 86.2 % | 16 / 5 / 40 | 39.20 / 24.90 % | 0.0 % of 19232 | 9258 / 17292 |
| view_moves zoom in | 0.96 | 0.79 | 0.29 | T 48: 0.30 | 0.22 | 97.0 % | 0 / 0 / 0 | 1.30 / 0.64 % | 47.8 % of 366 | 1648 / 2518 |
| view_moves zoom in again | 0.65 | 0.60 | 0.25 | T 48: 0.28 | 0.19 | 97.7 % | 0 / 0 / 0 | 8.60 / 4.55 % | 66.3 % of 1309 | 1726 / 2863 |
| view_moves zoom out | 0.42 | 0.15 | 0.05 | T 24: 0.05 | 0.03 | 99.3 % | 0 / 0 / 0 | 0.10 / 0.18 % | 0.0 % of 30 | 595 / 961 |

## Pooled (mean error over every judged pixel)

| T | 0 | 2 | 4 | 8 | 12 | 16 | 24 | 32 | 48 | slow | ceiling | fast 4 / 8 / 16 | flat |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| tune (carried, pans: 1.71 M) | 0.668 | 0.657 | 0.607 | 0.546 | 0.482 | 0.440 | 0.417 | 0.407 | 0.386 | **0.349** | 0.225 | 0.707 / 0.724 / 0.721 | 1.781 |
| report (4.55 M) | 1.987 | 1.975 | 1.890 | 1.749 | 1.445 | 1.341 | 1.214 | 1.068 | 0.907 | **0.907** | 0.612 | 2.005 / 2.046 / 2.038 | 3.260 |

## What it says

1. **The fast frame alone** is nearer the truth than flat in every scene, and within eye 8 on at least 80 % of pixels in
   every scene (the least: carried_over 80.6 %, the pour held far 81.9 %). More bands buy nothing (4, 8 and 16 within
   0.04). As a picture of its own it tears: 10.5 % of what moves on carried, 14.4 % on carried_over, 43 frames over 20 %
   on the far pour. Its cost (`tools/guard/fast_cost.py`, M3 Pro, OpenGL 4.1 on Metal, 1080p): K 4 0.82 ms with 12
   bodies, 1.16 ms with 32; K 8 1.01 / 1.45; K 16 1.42 / 1.89; compile 18-50 ms; 7-30 KB sent a frame. Within the
   Compatibility limit (2.0 ms) at every K; within Forward+'s 1.0 ms only K 4 with 12 bodies (Forward+ itself not
   measured: no Vulkan here). Missing from it: the pour's stream, heaps, layered liquids; the glass is a reflection only.
2. **The plain rule never beats slow**: pooled on the tune list its error falls from 0.668 (T 0) to 0.386 (T 48) and slow
   alone is 0.349; on the report list it reaches slow's 0.907 only at T 48. Where slow and fast differ visibly, fast is
   the wrong one more often than slow. It beats slow only on the pour's tilt far (1.94 against 2.10), held and upright
   near (1.25 against 1.32 and 1.38) and the opaque holds (0.07 against 0.09 and 0.13).
3. **The ceiling** has room: 0.225 against 0.349 (tune), 0.612 against 0.907 (report). It clears 1737's known-wrong
   frames 522, 523 (far) and carried's upright 1231-1237 (4 frames over to none), but it misses the limits: frame 457
   (held far) 20.2 % (slow 24.7 %); upright near frames 891-895 at 21.9-24.9 % (slow: 16 frames, 39.2 % the worst); a hole
   frame held near (806) and two on carried across (286, 308: holes 11.5 and 9.8, where slow has 1).
4. **What no guard reaches**: of the visibly wrong slow pixels (eye > 8), PixelState calls 1.3 % settled and 2.8 %
   confident on the tune list, 0.6 % and 2.1 % on the report list.
5. Not measured: the GPU pass's four known-wrong frames (this is the CPU pass), the user's eight frames apart from their
   marks, a whole frame's 95th percentile, flicker. Stills (flat | fast | slow | ceiling | truth) of frames 457, 516, 520,
   522, 523, 1231 and 1234 are in the runs' files.
