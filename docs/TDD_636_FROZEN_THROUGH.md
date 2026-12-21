# Stage 636: a tube frozen through lays no level (T-REN-ZOOM-21)

Stage 634 found the freezing mixture seen close 5 to 7 ms slower a minute in (the census's play) than at 20 s (Stage 573's):
held at 6x 21.0 ms governed against 15.7, on the same build. Findings first, time-boxed to two hours (the Inbox, on the
user's behalf, 2026-12-20, request 55): why, by pass and by what moves; one cause with a fix that is no deep renderer
change is mended as its own stage. Every time here is on the M3 Pro, a mark's mean over 96 frames (TDD 449), the census's
close play of the freezing mixture (`census.play_of`, the person's 60 s; `--seconds 20` for the other).

| Phase | What | Status |
|---|---|---|
| 636.1 | By pass, 60 s against 20 s | Done (§1): the corners' pass, 1.8 to 7.0 ms |
| 636.2 | By what moves | Done (§2): the tubes frozen through, their level told as a liquid come or gone |
| 636.3 | A vessel that holds no liquid lays no level (O52) | Done (§3) |
| 636.4 | Timing, turn about with main | Done (§4): held at 6x 20.9 to 19.6 ms, arriving 20.8 to 17.1 |
| 636.5 | Sign-off | Signed off by the inbox, on the user's behalf (2026-12-20; inbox request 62) |

## 1. By pass

`make pass-times` (each pass waited for), held at 6x:

| | screen | corners | lean | full | apart | meter |
|---|---|---|---|---|---|---|
| 20 s | 2.41 | 1.83 | 2.64 | 10.93 | 0.21 | 0.42 |
| 60 s | 2.37 | 6.96 | 2.07 | 12.66 | 0.28 | 0.46 |

The corners' pass a minute in costs what it costs at a restart (7.14): every corner of most of the screen is looked at
again at every frame. A tile's corners are looked at again where its squares say what lies there changed (Stage 550).

## 2. By what moves

`chem_tool study retrace` (every 8th pixel), held at 6x: at 20 s 2,429 pixels of the sample are traced again a frame, none
for a whole body; at 60 s 3,285, of them 2,227 because a whole body changed. That body is a tube (and its neighbour): a
minute in, both have frozen through (Stage 554, a block whose brine is all in its pores) and hold no liquid. Their lies
still carried a liquid's level (field 15), moved by a hair at every step as the ice and brine within shifted (9.25748,
9.25765, 9.25748, ...). The rows a body's content changed on (`optics_compose`'s zone) take a level that moved where there
was no liquid before and now as a liquid come or gone: everywhere. So on 75 frames of 96 each tube was drawn anew whole,
its squares said so, and every corner and ray through it was traced again.

No ray reads a liquid's level or vortex where there is no liquid: the pass's `inside_medium`, `inside_crossing` and
`inside_normal` only under the head's `b3.z > 0.5`, the truth's (`optics_trace.cpp`) only under `in.liquid`.

## 3. The rule: O52

`optics_compose` lays a vessel's liquid's level and vortex (its lie's 15 to 18, 20 and 21) only where it holds a liquid,
0 else. What a ray reads is the same; the frozen tube's content no longer changes. **O52** (GAME_SPEC §18): every vessel's
body (not a path's, whose 20 is its bridge) that holds no liquid lays those as 0. Checked at every close frame of the
census's plays in `test_lay.cpp` (the freezing mixture: 432 frames with a tube frozen through); its self-test a dry beaker
given a level, or a vortex: it fires.

With it, the study held at 6x: no pixel traced for a whole body (2,227 to 0), 2,193 traced a frame of the sample (3,285).
The GPU, each pass waited for: the corners' pass 6.96 ms to 1.47.

## 4. Timing

`make pass-times ... GOVERNED=1`, the frame a player has, main (698d484d5) and this stage turn about, two turns each, the
census's 60 s play (each turn's mean):

| Mark | main | Stage 636 |
|---|---|---|
| arrive 6x | 20.32, 21.37 | 16.89, 17.40 |
| settle 6x | 21.27, 21.72 | 19.61, 19.83 |
| held 6x | 21.02, 20.82 | 19.44, 19.67 |
| held 2.4x | 7.70, 7.81 | 7.70, 7.73 |

At 6x the turns' ranges do not meet and each is over a millisecond at a mark over 8.33 ms: significant (the track's rule).
At 2.4x the same. The median frame held at 6x went from 22.6 to 18.0 ms; the mean less, its worst frames as they were.

## 5. Open

The freezing mixture a minute in is still some 19.5 ms held at 6x, 15.7 at 20 s: what is left is its bath's own work (TDD
573 §1, §5), the vortex and the ice fronts creeping under some 200,000 pixels, and the full pass's 13 ms a frame. A record
of the bodies a beam met (TDD 573 §3) would spare 15 to 25 % of what it retraces; it is a deep renderer change, held by
the Inbox (request 55) until asked for. Nothing else a vessel does not hold was found laid: a sediment's fields where
there is none (its 22 to 27) are read by none either, but they moved nothing here (the zone takes them only where a
sediment was or is).
