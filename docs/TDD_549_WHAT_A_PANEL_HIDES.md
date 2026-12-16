# TDD 549: what a panel hides is not drawn

Stage 549 (GAME_SPEC §12.3 "What a panel hides is not drawn", "A pixel has one kept record"; §18 O47; R-GPU-5, R-GPU-1).
What is left of close views' cost: the pool of kept beams, which a close view fills, and the pixels traced under an open
panel.

| Phase | What | Status |
|---|---|---|
| 549.1 | What a close view asks of the pool (§1) | Done |
| 549.2 | The pool grows where a view needs it (§2) | Done |
| 549.3 | What an open panel hides is left out of the pass (§3) | Done |
| 549.4 | The tests (§4) | |
| 549.5 | The A/B (§5) | |
| 549.6 | The user's look and sign-off | |

## 1. The pool at a close view

A pixel read by its own rays keeps them in a record of 1,072 bytes; the pool held 384 MB of them, 381,000. A pixel with
none traces its beam again at each step, on its turn (Stage 382): some 10,000 a frame, 7.4 ms of the full pass, whether or
not anything in the view changes.

At the freezing point's ice bath seen six times closer the rectangles of rays cover some 475,000 pixels and some 400,000
need a record. A record is 30 of its 67 vec4s full on average (no second branch in seven of ten, no gas in nine), so a
packed one would be near half the size; not tried (§6).

## 2. The pool grows where a view needs it

The screen's pool stays 384 MB until a view's tiles need more, then grows to a quarter over the need, at most a sixteenth of
the machine's memory and 1 GB (`KeptTiles::most_slots`, `capacity`). A side-by-side screen's stays as it was. Where the
device has no room for a larger one, the pool stays as it is.

Grown in one frame, 384 MB to 670 took 35 ms, in the first frame of the closer view. It is now filled beside the old one, 48
MB a frame, and taken once it is whole. The records it carries may have been written since in the old pool: each says whose
it is and of what, so one that no longer holds is traced again, as any is.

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
- **When one shuts**, every pixel's picture is shown again in that frame: a settled pixel is otherwise shown again only in the
  frame the exposure or the bubbles move, and those under the panel missed it.
- The boxes are drawn in to whole tiles (8 pixels across, 32 down), the passes' groups.

## 4. The tests

O47 (`test_covers.cpp`).

## 5. The A/B

## 6. Open

- A record packed to what it holds (30 of 67 vec4s on average): the same pool for twice the pixels.
- The pool, once grown, keeps its size until the game shuts.
