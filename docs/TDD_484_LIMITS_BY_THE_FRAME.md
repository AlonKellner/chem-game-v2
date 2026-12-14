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

**A change of level is a change of what a pixel's rays are**, so what was kept of them no longer holds: the level's
tag (the four that change a ray's way: not the corrections' asking) is in a refracting pixel's shape key. A lattice
corner, a kept beam and a pixel's history keyed by another level are traced again, in turns under the frame's budget
as any pixel whose kept record no longer holds (Stage 464): never the whole screen in one frame. While they do, the
picture is of two levels, pixel by pixel, as it is of two passes while one compiles.

**Who sets the level**: `lab::Detail` (`lab/governor.hpp`), engine-free, beside the rays' governor and fed the same
two numbers a frame (the frame's time, its CPU's part).

- It measures the frame at its level over a window, after the frames a change of level takes to be seen.
- It keeps, for each step between two levels, what the step multiplied the frame's part past the CPU by when it was
  last taken (a prior from §2's table before any). A level is lifted when the frame predicted at the next one keeps
  the target with a margin, and only while the rays' budget is at its ceiling; it is lowered when the frame is missed,
  to the highest level predicted to keep the target (level 0 where none: then the rays' governor cuts its budget, as
  it did).
- A lift that misses is taken back and its step's factor is what was measured: the same load does not try it again.
  A factor is forgotten when the frame at the lower level has moved by a quarter since it was learned (another view,
  another bench): then the prior stands again. So a steady load makes at most one failed lift, and no level
  flickers.
- The governor off (a setting, `LAB_GOVERNOR=0`, a timing's `PLAIN=1`): level 0, or the limits the environment asks
  (`FULL=1`: the picture with none), fixed.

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
