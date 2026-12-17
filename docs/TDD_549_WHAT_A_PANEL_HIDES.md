# TDD 549: what a panel hides is not drawn

Stage 549 (GAME_SPEC §12.3 "What a panel hides is not drawn", "A pixel has one kept record"; §18 O47; R-GPU-5, R-GPU-1).
What is left of close views' cost: the pool of kept beams, which a close view fills, and the pixels traced under an open
panel.

| Phase | What | Status |
|---|---|---|
| 549.1 | What a close view asks of the pool (§1) | Done |
| 549.2 | The pool grows where a view needs it (§2) | Done |
| 549.3 | What an open panel hides is left out of the pass (§3) | Done |
| 549.4 | A pixel that lost its record takes its turn (§4) | Done |
| 549.5 | The tests (§5) | Done |
| 549.6 | The A/B (§6) | Done |
| 549.7 | The user's look and sign-off | Signed off (2026-12-17) |

## 1. The pool at a close view

A pixel read by its own rays keeps them in a record of 1,072 bytes; the pool held 384 MB of them, 381,000. A pixel with
none traces its beam again at each step, on its turn (Stage 382): some 10,000 a frame, 7.4 ms of the full pass, whether or
not anything in the view changes.

At the freezing point's ice bath seen six times closer the rectangles of rays cover some 475,000 pixels and some 400,000
need a record. A record is 30 of its 67 vec4s full on average (no second branch in seven of ten, no gas in nine), so a
packed one would be near half the size; not tried (§7).

## 2. The pool grows where a view needs it

The screen's pool stays 384 MB until a view's tiles need more, then grows to a quarter over the need, at most a sixteenth of
the machine's memory and 1 GB (`KeptTiles::most_slots`, `capacity`). A side-by-side screen's stays as it was. Where the
device has no room for a larger one, the pool stays as it is.

Grown in one frame, 384 MB to 670 took 35 ms, in the first frame of the closer view. It is now filled beside the old one, 48
MB a frame, and taken once it is whole; the first piece costs some 20 ms (the device takes the whole buffer in at its first
use), each after it one. The records it carries may have been written since in the old pool: each says whose it is and of
what, so one that no longer holds is traced again, as any is. The new places are then given to 192 tiles a frame (12,288
pixels, as many as are traced of a view come to rest): given all at once they held a frame 36 ms.

## 3. What an open panel hides

With the larger pool the freezing point's close view came out slower, 24 ms a frame from 22. In a lab that runs at 60x its
contents move at every step, and a pixel with a record of its own is traced again at each: 46,000 pixels a frame in the full
pass, from 34,000. Its picture showed the larger waste: the notebook stands open over the right half of the bath, opaque, and
everything under it was traced.

`optics_leave_out` cuts the open panels' boxes out of the scene's rectangles, so no beam, corner or record is spent there,
and the host sends the screen's own pass and the exposure's meter round them.

- **By what is open, not by what was painted.** The screen is painted after its scene is made: boxes read from the paint
  would hide a panel's place for one frame after it shut, and show there what was drawn before it opened.
- **The exposure's meter leaves them out too.** It takes the brightest part of the picture; a flame hidden as it burnt and put
  out since would have kept the rest of the room dark.
- **When one shuts**, what it hid is shown again if the exposure moved meanwhile: a settled pixel is otherwise shown again only
  in the frame the exposure moves, and those under the panel missed it. The exposure's pass keeps the one they were shown at
  and decides. (Shown again at every shutting, whether it had moved or not, every pixel was traced in that one frame: 112 to
  127 ms, and 90 at a zoom's end.)
- The boxes are drawn in to whole tiles (8 pixels across, 32 down), the passes' groups.

**What is seen as it shuts**: the place it hid shows the picture the view carried there and is traced in turns, as after a zoom
(Stage 511): faint dots along the liquid's surface and the brim for some sixteen frames, 0.13 s at 120 Hz and a quarter
of a second at this view's rate.

## 4. A pixel that lost its record

A pixel given its place in the pool after it settled holds no beam there until its content next changes. Then each counted as
newly covered, which is traced at once: 118,000 in one frame of the Dumas flask, 62 ms, half a second after the pool had grown.
One whose key says as deep a liquid and as much glass as it showed (within a fiftieth: `looks_alike`) now takes its turn as a
pixel whose rays moved does, seven frames late at the most. One that showed the wall or another body is stepped at once, as
before.

| Dumas flask, 6x, settling | Worst frame |
|---|---|
| Main | 19.8, 19.9 ms |
| The pool grown, all at once | 61.5, 62.6 ms |
| In turns | 26.6, 31.1 ms |

## 5. The tests

- O47 (`test_covers.cpp`): random boxes cut from random rectangles, every pixel compared; on the screen, the notebook, the
  notices, the debug panel and the experiments' list opened and shut over glass seen close.
- `test_kept_tiles.cpp`: the pool's sizes by the machine's memory; a pool grown gives the tiles without a slot theirs and moves
  no other's.

## 6. The A/B

M3 Pro, the governor on, whole projects turn about, two runs each (milliseconds a frame, mean). Main is Stage 542 with Stage
537.

| View | Main | This stage |
|---|---|---|
| Freezing point, notebook open, 2.4x held | 9.2, 9.5 | 6.8, 6.8 |
| Freezing point, notebook open, 6x held | 22.0, 21.9 | 14.5, 14.5 |
| The same, over 16.7 ms (of 96 frames) | 94, 92 | 1, 3 |
| The same, notebook shut (240 frames) | 19.8, 19.7 | 21.8, 21.5 |
| Dumas flask, 6x held | 14.2, 14.4 | 10.5, 11.2 |
| Mixtures, 6x held | 15.1, 15.0 | 13.8, 14.0 |
| Ice bath, ten seconds held | 8.5, 8.0 | 6.9, 6.8 |
| The same, over 16.7 ms (of 1,200 frames) | 3, 4 | 14, 15 |
| The bench's play (`cost.json`), every mark | | as main's |

**What it costs.** The freezing point with its notebook shut is 2 ms slower: its lab runs at 60x, every content moves at every
step, and pixels with records are traced again within eight frames where those without waited longer. The ice bath has some
ten more single frames over 16.7 ms in ten seconds: seven in the first 26 frames, while the pool is filled and given out, and
eight in one spell after some nine seconds (18 ms each, where main has three), when its contents move and the kept pixels take
their turns.

**With Stage 550** (a tile at rest, landed just before), the same views: the freezing point with its notebook open 13.6, 13.5
ms, shut 20.2, 20.1; the Dumas flask 4.8; the ice bath 5.1 over ten seconds, 11 frames of 1,200 over 16.7. Joined, the screen's
tiles are counted from each part's corner, and in the frame a panel goes the corners' pass runs whatever the squares say: the
tiles it hid were not asked while it stood.

**Nothing hidden stays as it was.** The lab paused, the notebook shut after the zoom in one run and before it in another, then 400
frames: the two pictures differ (by over 3 of 255) in 1.7 and 1.8 % of the pixels where the notebook had stood and 1.8 and 2.0 %
beside it, the grain of tracing in another order; the same run twice differs in 0.3 to 0.7 %.

## 7. Open

- A record packed to what it holds (30 of 67 vec4s on average): the same pool for twice the pixels.
- The pool, once grown, keeps its size until the game shuts.
- The larger pool's first piece, some 20 ms in one frame.
