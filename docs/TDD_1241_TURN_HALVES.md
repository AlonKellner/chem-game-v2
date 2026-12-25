# Stage 1241: a pixel's history halved at its tile's turn to a slight move

## The failure

`kept.1` (the kept renderer against a fresh one, frame by frame) failed on Stage 946's branch after Stages 1213 and
1233 had mended its corners: worst 8.85 on the eye metric at frame 1992, pixel 916,1012, in the infrared-lit flask.
A probe of that pixel's history step, kept and fresh (scratch `s1233probe`, PROBEH):

- Frame 1908: a liquid's index moves slightly (Stage 564); every tile waits (`bent_waits`). The kept pixel's key is
  unchanged, so it is idle: not stepped. The fresh one is stepped and its colour moves by 0.316; the drift rule ages its
  points (386 to 371).
- Frame 1914: all tiles turn and the rays move. The fresh pixel's estimate moved by 0 since its last step: halved
  (Stage 440), 193 points. The kept pixel's moved by the whole 0.316 at once, over the quarter the halving rule allows a
  settled pixel: its history started again (436 to 0).
- After that, the kept pixel's young history was noisy and redder than the fresh one's for some 80 frames.

Mishap confirmed the lab state is identical in both runs (no burner lit): the difference is the renderer's bookkeeping.

## The change

At a tile's turn to a slight move, a pixel whose rays moved has its history halved, as Stage 440 halves one whose estimate
moved by under a quarter, whatever its estimate moved: what it found along its old rays weighs half, aged by the
drift rule (`points * 0.5^moved * 0.5`; the young rule's one point or a half for one not settled). The pixel knows its
tile turned this frame by the wait before and now: it waited at the scene before (`lift_first(p) >= 1 - waited`) and
does not now (`lift_first(p) < 1 - waits`). The wait as the scene before had it is put in a fourth `STOOD` vector
(`STOOD_VECS` 4; `optics_scene.cpp`, its `.x`).

Not done: a colour turn held back while a tile waits (tried first: no effect, the kept pixel was idle, not waiting
on a colour turn); re-tracing waiting tiles every frame (the cost Stage 564 saved); a wider quarter (a limit widened
after seeing the numbers).

## Checks

- `kept.*` on Stage 946 with 1241 (scratch `s1241on946`, 1213 and 1233 and main within): 10 of 10 passed.
- `kept.*`, `bent.*`, `next_body.*`, `shown_behind.*` on 1241 over main: 48 of 48 passed.
- The GPU's cost: the step reads two table values and one `lift_first` (four `lift_place`s) only in a pixel whose key
  changed, once a frame: under the noise of a frame's time.
- `tools/shader_budget.json` written (`check_shader_budget.py --write`).

## Records

None move: the lab is not touched, and the CPU's kept renderer's records are held by `kept.*`.
