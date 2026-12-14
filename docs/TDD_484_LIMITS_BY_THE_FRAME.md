# Stage 484: the limits on a ray lifted while the frame holds (T-REN-ZOOM-2)

The user, 2026-12-14, with the choice of Stage 465's limits (docs/TDD_465_ZOOM_MEASURED.md §10, §11): *we might want
either the governor itself or an equivalent mechanism to turn the optimizations on and off when the frame rate drops,
similar to how the rendering features are enabled as the shaders compile, but driven by the frame rate and its
limiting factors.* And at Stage 465's sign-off: start it.

Stage 465 made five limits on a ray the picture's constants: a bench at the fitted view, whose frame has room, is
drawn with them as a bath seen at 6x is. This stage makes them a frame's values: the picture starts limited, a limit
is lifted where the frame has room for it, and comes back when the frame is missed. The CPU's frames and the truth are
the picture with none, as they were; a view whose frame has room reaches it.

## 1. The design

**Levels.** The five limits are lifted in an order, a level at a time. The order is by what a limit's lifting shows
for what it costs (TDD 465 §3: the tubes at 6x, the sampled pixels visibly apart of 32,400 and the share of the
frame):

| Level | Lifts | Shows (tubes, bottle) | Costs (tubes at 6x) |
|---|---|---|---|
| 0 | nothing: Stage 465's five | | |
| 1 | the meetings: sixteen a body, four turnings back | 99 and 127; 9 and 15 | 6 % and 20 % |
| 2 | the branch inside a vessel (three legs) | 100; 5 | 26 % |
| 3 | the wavelengths (four a ray) | 85; 50 | 32 % |
| 4 | a one-way pixel's corrections: the picture with none | 39; 0 | 10 % at 6x, 32 % at 2.4x, the bottle's settling 5 to 19 ms |

(TDD 465 §11 guessed the one-way pixels' corrections first. They are last: they show the least and cost a still
picture the most.)

**The limits are a frame's values.** The host gives the passes the level's five numbers in the frame's parameters
(the push constant's `plain`, above its bit: no byte more, the block is at Vulkan's least guaranteed 128); the
per-pixel source reads each where it read a define. One compiled pass serves every level: a change of level costs no
compile. §2 measures what that costs against the constants folded by the device.

**A lift is a change of what a pixel's rays are**, so what was kept of them is of the lower level: the count of
lifts (its low six bits, the frame's tag) is added into a refracting pixel's shape key, and a lattice corner, a kept
beam and a pixel's history keyed before the lift are traced again as any whose key moved. A pixel with a record in
the pool traces again in the lift's frame (one longer frame, as a vessel set down is); one without takes its turn
(Stage 464). A lowering changes no tag: what was kept at the higher level is the better picture and stays until
something else moves its key, so a lowering costs no frame and shows nothing at once. The corrections' asking (level
4) is no part of a ray's way: its limit is read where a pixel asks, and no tag is needed for it, but the lift's tag
moves all the same (one rule).

**Who sets the level**: `lab::Detail` (`lab/governor.hpp`), engine-free, beside the rays' governor and fed the same
two numbers a frame (the frame's time, its CPU's part), whether the rays' budget is whole, and the frame's load (the
pixels read by their own rays: the vessels' rectangles on the screen).

- **By trial, not by prediction.** A frame that keeps the target says nothing of how much room it has: a window
  with vsync shows every kept frame as one refresh. So a lift is a probe, as the rays' governor's raise is (Stage
  293): after frames kept for a wait (half a second at first), while the rays' budget is whole, the level goes up by
  one.
- **A lift that misses is taken back**, and the load it missed under is kept: that step waits four times as long
  before it is tried again (two minutes at the most). The wait is the first again once the load has fallen by a
  quarter (a view drawn back, a vessel taken away). So a steady load makes a failed lift ever more rarely, and no
  level flickers.
- **A lift is blamed only for its own load.** Frames missed after a lift under another load (the view drawn nearer,
  a pour begun: the load moved by a quarter) are not the lift's: the level comes down by what the frames missed by,
  each step counted at its usual cost, and no wait grows.
- **Level 0 is the rays' governor's.** While the level is above 0 the rays' budget is left whole; at level 0 a missed
  frame is answered by the budget, as before this stage.
- The governor off (a setting, `LAB_GOVERNOR=0`, a timing's `PLAIN=1`): level 0. A limit the environment asks is
  that at every level (`make run FULL=1`: the picture with none, fixed; a study's version).

## 2. Measured first: a limit as a frame's value against a constant

`LAB_LIMITS_LIVE=1` (a study's switch of this stage's first commit): the five read from the frame's parameters.

Tubes in a bath (`zoom.json`, each pass waited for, two turns, the mark's mean frame, ms; the turns' spread 0.5 at the
median):

| Mark | The game's five, constants | the same, a frame's values | None, constants | none, a frame's values |
|---|---|---|---|---|
| hold at the fit | 9.2 | 8.7 | 11.2 | 11.4 |
| hold 1.6x | 10.6 | 10.4 | 16.2 | 16.7 |
| hold 2.4x | 12.7 | 13.1 | 38.7 | 40.7 |
| hold 3.8x | 17.7 | 18.3 | 54.2 | 56.1 |
| hold 6x | 25.0 | 25.8 | 62.7 | 64.2 |
| arriving at 6x | 26.3 | 26.9 | 66.7 | 68.5 |

A limit the device cannot fold costs 2 to 4 % of a heavy frame (0.6 to 0.8 ms of 25 at the game's five, 1.5 to 2 of
63 with none), and nothing the turns can tell apart at the fit. One compiled pass serves every level.

__LIVE_MORE__

## 3. Tests

__TESTS__

## 4. Phases

| Phase | What | Outcome |
|---|---|---|
| 1 | The limits read from the frame's parameters (`LAB_LIMITS_LIVE`), timed against the constants; the cold compile | |
| 2 | The level's tag in the shape key; a change of level traced again in turns (CPU: the limits' build changes level between frames) | |
| 3 | `lab::Detail` and its check on modelled and recorded frames; the C API; the host | |
| 4 | The GPU: the zoom's plays governed, levels by mark; the pictures at rest | |
| 5 | The user's look and the sign-off | |
