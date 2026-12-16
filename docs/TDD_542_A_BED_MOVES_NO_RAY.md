# TDD 542: a bed seen through moves no ray

Stage 542 (GAME_SPEC §12.3 "Drawn as it was until it moves visibly", §18 O12, O43; R-GPU-5, R-GPU-1). What Stage 536
left of the freezing point's ice bath seen close: its frames came in bursts.

| Phase | What | Status |
|---|---|---|
| 542.1 | What the bursts are; longer turns tried (§1) | Done |
| 542.2 | No ray traced again for a bed seen through (§2) | Done |
| 542.3 | A pixel whose rays part follows its colour through a melt (§3) | Done |
| 542.4 | The pictures against the truth (§4) | Done |
| 542.5 | The A/B (§5) | Done |
| 542.6 | The tests (§6) | Done |
| 542.7 | The user's look and sign-off | Signed off (2026-12-16) |

## 1. The bursts

Since Stage 536 the view (`data/plays/nested.json`, two tubes in the ice bath at six times the fit) takes 13 ms a frame on
average: 6 to 10 ms most of the time, and four frames of 26 to 34 ms each time the ice has visibly melted, some every 19
frames. Those four are Stage 464's turns: the beams that cross the bed's cone, traced again a quarter a frame.

**Longer turns do not help** (tried, not kept). At sixteen turns in place of four the mean went from 12.7 ms to 14.4: no
frame over some 20 ms, but 238 of 250 over 8.34. A frame in which the full pass traces anything costs some 7 ms, however few
its pixels are; spread over more frames, that is paid more often.

## 2. No ray to trace

Crushed ice is seen through (Stage 490): no ray bends in it or ends there. How deep a line of sight passes it (`bed_depth`)
is read in three places, `haze_along`, `spot_haze` and `layer_at`, all of them where a kept ray is *coloured*. None is where
a ray is traced. So a change of the bed moves no ray, and Stage 536's span of rows (from the bed's top to where its cone
comes to the glass) was still too much: there is none to name.

`optics_scene.cpp`: where a vessel's bed is seen through before the change and after it, the bed adds no rows to what
changed. Its pixels are coloured again, as they are for a liquid's colour. What is traced still is a beam that brought the
vessel's own light as light (Stage 281's guard): that light holds the bed's colour.

| Beams traced again a frame, the view held (every 12th pixel) | 2 s | the next 2 s |
|---|---|---|
| Stage 536 | 71.1 | 64.7 |
| This stage | 12.6 | 9.7 |

## 3. The history of a pixel whose rays part

A pixel whose rays part (at an edge, some go by one body and some by another) has its corrections' history started again
at any change of what lies in what it looks through, traced or held (Stage 248, which spared the tracing alone and kept the
picture value for value). With the estimates right to the bit, such pixels still began to refine anew at every melt.

Where no row changed, no ray moved: the change is one of colour. The pixel now follows it as every pixel follows a liquid's
colour (`beam_means`, `colour_waits`: the rule asks that some row changed, `q.zone.x <= q.zone.y`). A change that names rows
is as it was.

## 4. The pictures

The beams kept are the beams traced afresh at every frame, to the bit (O12).

**Seen close**, against the truth (`study pass --truth`, single precision as the GPU has it; every 12th pixel of 540 by 780,
2,970 a mark; eight marks a second apart after the zoom; the pixels where the two runs differ by over 1 on the eye metric):

| Over the eight marks | Nearer the truth | From the truth in all | Visibly off |
|---|---|---|---|
| This stage, against main (Stage 536) | **4,733**, 1,509 | **11,785**, 18,398 | **45**, 148 |
| This stage, against every beam traced at every read | 821, 1,810 | 7,373, 5,764 | 58, 23 |
| Main, against the same | 1,542, 5,558 | 21,141, 12,741 | 182, 42 |

Each row has its own pixels, so its numbers are read against each other, not against another row's. Main's pixels were
started again at every melt and never finished; this stage's come nearer every second (from the truth, against the run that
traces everything: 1,264 at the second mark, 677 at the eighth).

**At the fit** (every third pixel of the bath, 12,000), 2 s and 4 s after it settles: 226 nearer against main's 93, then 268
against 116; none visibly off, against one.

## 5. The A/B

This stage's tree against the same tree with main's `optics_scene.cpp` and `optics_pixel.glsl` (main 696a53338), each a whole
project with its pictures built ahead; M3 Pro, the governor on, unwaited frames, turn about.

**The close view held ten seconds** (1,200 frames a run, five runs each):

| | Mean, ms | Over 16.7 ms | Over 8.34 |
|---|---|---|---|
| Before | 10.58, 10.85, 10.67, 10.64, 10.72 | 223 each | 291, 316, 291, 291, 296 |
| This stage | 8.14, 7.58, 7.80, 8.38, 7.62 | 6, 5, 5, 6, 5 | 451, 242, 314, 523, 291 |

One run of this stage before these gave 10.7 ms, with 974 frames over 8.34, some minutes after the machine was started. It did not come
again in the five, and nothing was found to explain it.

**The first two seconds and the rest of `nested.json`** (two runs each; a frame's mean in ms):

| | Before | Over 16.7 | This stage | Over 16.7 |
|---|---|---|---|---|
| settled, at the fit | 4.23, 4.67 | 1, 2 of 250 | 3.81, 3.94 | 1 |
| the zoom | 2.12, 2.13 | 0 of 16 | 2.29, 2.18 | 0 |
| **seen close** (a picture taken in it, some 95 ms) | **12.12, 12.72** | 58 of 250 | **9.33, 9.08** | 3 |
| the bench whole | 3.63, 3.49 | 0 of 60 | 3.54, 3.52 | 0 |
| the bath carried | 4.46, 4.13 | 0 of 60 | 4.51, 4.55 | 0 |
| set down | 3.39, 2.93 | 1 to 2 of 250 | 3.25, 3.14 | 2 |

**The middle frame is no shorter, and for a while a little longer** (7.9 and 8.6 ms before, 8.8 and 8.6 now). The governor gives the
picture all the rays a frame has room for, up to 9.2 ms. Main's bursts held it at its least budget (15,000 points) for the whole ten
seconds. Without them it rises to 50,000 to 100,000 while the pixels refine, some five seconds, and falls again as they ask less: then
a frame is 7 to 7.5 ms.

The demo's play (`cost.json`, a run each) is as it was: carried 3.6 and 3.7 ms, poured 4.9 and 4.8, stirred 5.0 and 4.8.

## 6. Tests

`test_rekey.cpp`, each failing with its rule taken out:

- Crushed ice in its meltwater melted visibly three times: no beam is traced again for its rows (as before: 244 of 3,078 a
  melt), and O12 holds after each.
- The same melted a little at each of four frames: of 5,552 held pixels already refined, their estimate moved by under a
  thousandth, none starts its history again (without §3's rule, 118).

## 7. Open

- **What is left of this view's cost is pixels with no record.** Seen at six times, the bath needs more records than the pool of
  kept beams holds (384 MB, 381,000), so a pixel without one traces its beam at its every step, in turns (Stage 382). At the
  whole budget the full pass steps 9,800 to 10,100 of them in every frame, over and over in the same nine turns (some 90,000
  pixels), and takes 7.4 ms of it, whether the ice melts or not. The tiles of the screen's top rows are given their records
  first, whatever is in them. Smaller records, or records first where a beam is traced, would be the next thing to try.
- **An opaque heap** (a sediment rays end in) still names its rows: its rays do move.
