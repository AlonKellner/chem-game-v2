# TDD 1358: The user's nickel crystals, looked at again (Stage 1358)

The user's look at Stage 1196's nickel crystals, 2026-12-25: a bottle of nickel sulfate boiled down on a burner until its crystals grow. Their findings, as the Inbox gave them:

1. the bubble texture stops below the liquid's top;
2. many flickering specks near the water's depletion and while the crystals form (SM1 jumps, to be made smooth, never recorded).

Taken over from Wall (who claimed it) on the Inbox's word (question 1371). Their save is `native/tests/data/nickel_crystals_specks.json`, the user's `lab-1798190062201.json`.

## What each finding is, and whose

| Finding | What it is | Where |
|---|---|---|
| The bubbles stop short | The drawn bubbles ended at the unswollen depth while the surface is the swollen one (Wall's reading) | Stage 1357 (Wall), on main. This stage's test holds the user's save to it |
| Flickering specks | The renderer's grain on the growing, boiling crystal heap: a single frame's colour corrections, never faded because the scene changes every frame and every step | Screen (queued, after 779, 1409 and 1396) |
| A jump at the crystals' onset | The burner's flame changes at once at lab 1177.54 s, as the bottle's temperature steps from 109 to 112.3 °C | Torch, Stage 1413 |
| The lab stops at 17.5 min | X3 on the floor's puddle beside the bottle | Stage 1381 (this session's, landed first, at Watch's ask) |

How the specks were found (the exploring commit 7bbdad859, kept for Screen):

- **An SM1 walk** at a person's pace over the four minutes the crystals grow found 3 jumps: the flame twice, and a 23-tile one at 1319 s. Its samples, one every 4 px, and its `most` of 4 do not see a single pixel's flicker.
- **Every pixel of the bottle, frame by frame** (smooth_first): 50 to 100 pixels a frame change and come back within two frames. They sit at the foot's rows, over the heap, and grow from 1200 s to 1300 s, up to 50 on the eye metric.
- **The foot at 1300 s, side by side** (4× zoom): optics_truth is smooth, while smooth_first over three frames is full of single-pixel yellow, magenta and white specks.

## Test

`test_nickel_specks.cpp`: the user's save played at a person's pace for a minute of frames, the bottle boiling throughout. Every boiling frame's bubbles end at the drawn surface (`depth_cm`, swollen by its vapour) to a pixel's width, 0.05 cm. The limit was set before the play was read.

- **On main with Stage 1357:** 3,600 boiling frames, none short.
- **On main before 1357:** see §Fails first.

A first form held the view's `bubbles_surface` alone. It passed before 1357 too: the flag was right, and only where the picture ended them was short.

## Fails first

The same test on the main this stage began from (before Stage 1357, a look on a branch never landed) fails: all 3,600 boiling frames are short of the surface, by up to 0.63 cm, the swell.

## Records

No behaviour changes: a test and its save. No digest moves.
