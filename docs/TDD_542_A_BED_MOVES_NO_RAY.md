# TDD 542: a bed seen through moves no ray

Stage 542 (GAME_SPEC §12.3 "Drawn as it was until it moves visibly", §18 O12, O43; R-GPU-5, R-GPU-1). What Stage 536
left of the freezing point's ice bath seen close: its frames came in bursts.

| Phase | What | Status |
|---|---|---|
| 542.1 | What the bursts are; longer turns tried (§1) | Done |
| 542.2 | No ray traced again for a bed seen through (§2) | Done |
| 542.3 | A pixel whose rays part follows its colour through a melt (§3) | Done |
| 542.4 | The pictures against the truth (§4) | Done |
| 542.5 | The A/B (§5) | Open |
| 542.6 | The tests (§6) | Open |
| 542.7 | The user's look and sign-off | Open |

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

(to come)

## 6. Tests

`test_rekey.cpp`, each failing with its rule taken out:

- Crushed ice in its meltwater melted visibly three times: no beam is traced again for its rows (as before: 244 of 3,078 a
  melt), and O12 holds after each.
- The same melted a little at each of four frames: of 5,552 held pixels already refined, their estimate moved by under a
  thousandth, none starts its history again (without §3's rule, 118).

## 7. Open

- **An opaque heap** (a sediment rays end in) still names its rows: its rays do move.
