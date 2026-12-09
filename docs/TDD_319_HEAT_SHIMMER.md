# Stage 319: heat shimmer over a flame, and the bench's depth

The user, 2026-12-08: what is behind a flame's hot plume wavers (R-LIQ-11). It is deterministic at every timestamp, with
no simulation at run time, so any speed of the clock, forwards or back, shows a frame of its own. The user's approach:
noise times the flame's heat, as the index's change, read by an offset resample of the settled pixels. The bench's depth
belongs to this stage too: a standard laboratory bench, its placed layer in the middle of its depth and the wall flush at
its back. 2026-12-09: "Go ahead with 319, 750 mm bench". On the shimmer's size, the user chose **true size**. Then: "for
a hotter or larger flame it might have a greater effect, the effect should scale realistically."

GAME_SPEC §12.3 (One world, in pixels), §12.5 (Heat shimmer); the roadmap's T-LIQ-10, R-LIQ-11, R-LIQ-8.

## 0. What was there

- The wall stood 284 px behind the bench's plane at every scale: "20 cm at a 250 mL vessel's scale" (Stage 22's
  calibration). Since Stage 134 halved the bench's scale (5.875 px a centimetre at 1x), 284 px was 48 cm.
- A flame's field (Stage 313) holds a hot channel: the column of 1 - rho / rho_room through each line of sight (m),
  its mean and its puffs' harmonics (Stage 314). Only the thermal camera read it (the long-wave).
- Nothing bent what is seen past a flame.

## 1. The design

### The bench's depth

- `Ui::Impl::BENCH_DEPTH_CM` = 75 (EN 13150's clear depth is 600 to 900 mm; 750 mm the user's). The wall stands half of
  it behind the bench's plane, at the bench's scale: `wall_px()` = 37.5 cm x 5.875 px/cm = 220.3 px at 1x, times the
  view's scale. The panels' depth while zoomed (Stage 290) is the same.
- A flame's long-wave was read at the wall's scale (`wall_px / 20`: 14.2 px a cm, as the cone's calibration had it).
  It keeps that scale (`OpticsRoom::lwir_px_per_cm`), so the thermal camera reads every flame as before.
- A scene made by hand keeps 284 px (the demos', the tests').

### Heat shimmer

**The physics.** Air's index goes as its density (Gladstone and Dale): n - 1 = (n0 - 1) rho / rho_room, where n0 - 1 is
dry air's at the room's temperature (Edlén's standard air at 589.3 nm, 2.7713e-4 at 15 C, times 288.15 / T). A line of
sight through the flame's gas has optical path (n0 - 1) (L - C) more than vacuum's, C its column of 1 - rho / rho_room:
the field's hot channel. The ray is bent by the path's gradient: theta = -(n0 - 1) grad C, away from the hot core. The
wall it meets moves by theta times its depth behind the flame: the wall's behind the bench's plane, and a gap for each
layer the flame is nearer.

So the bend **scales with the flame** by itself (the user's ask): a hotter flame has a deeper column, a wider flame a
longer one, and a Bunsen with more gas both. Nothing is tuned per flame.

**Over the box: the plume.** A flame's box ends where its light ends; its hot gas rises on as a buoyant plume (Morton,
Taylor and Turner). Its width grows as its height over a virtual origin (`spread`, 0.12, the box's top row's e-width over
it). The total of its column across it goes as that height's -1/3 power, so a point's column goes as s^(-4/3) (s the
height over the origin as a share of the top's). The box's top row is stretched to that width. Its puffs are carried up
with its gas (at its rise speed, slowing as s^(-1/3)) and fade (exp(1 - s)).

**Turbulence** (the user's noise times heat). From its box's top the plume's column is times 1 + a N, where:
- N is six waves whose crests rise with the gas. Each is a whole number of hertz, so the pass's 64 s wrap is no step,
  and each is averaged over the frame's span (sinc).
- a grows from nought at the box's top to `intensity` (0.4) x sqrt(`path_share`) (0.25) over one origin's height. The
  intensity is a plume's temperature fluctuations as a share of its excess; the path share is how much a line of sight
  through many eddies averages them down.

**Where it is drawn: the screen's pass, never the trace.** Shimmer moves the picture by a fraction of a pixel. So it
is drawn as each pixel is shown, from what the screen already has; nothing is traced again:
- **Bare wall** (no body covers the pixel): the wall shown at the pixel plus its bend. The wall is a closed form of the
  place (`wall_shown`), so this is exact. On the GPU such a pixel is shown again every frame while a flame's shimmer
  reaches it. It is keyed apart from the wall's own key, so once nothing shimmers there it is shown as the wall again.
- **Through the flame** (a pixel whose cache names a flame): its settled colour plus the wall where the bend takes it,
  less the wall at the pixel. The flame lets nearly all the wall's light through.
- **Anything else** (a vessel over the flame, the burner, a held thing): unmoved. A body at the flame's own layer is
  as near as the flame is, so its bend moves it by next to nothing; one in front is met before the plume.

**What is drawn where.** The header's twelfth vec4 lists up to four flames (their first bodies). Each flame's first
body carries in its vec4s 8 and 6 everything the shader needs, free of the view's scale:
- its refractivity;
- its drawn half width (m);
- its plume's origin and rise (half widths, and half widths a second);
- its turbulence;
- its column's steepest at its top;
- its layer;
- the least bend drawn.

A pixel within a flame's box, or within the plume's reach over it, is within its shimmer. The reach is how far the
bend at the box's top (its turbulence's too, eight times over), falling as s^(-7/3), stays above the least a person at
the bench sees (`shimmer::least_px`: the eye's resolution on the wall, and never under `least_px`, 0.02 px).

**What is not state, and what instruments read.** Shimmer is drawn only as a pixel is shown. No pixel's history, key or
estimate holds it, and `colour()` (what an instrument's probe reads) is the mean scene's, without it. Every digest and
record stays as it was.

## 2. Findings

All on the CPU's frames, `test_shimmer.cpp`, the screen's 1x (5.875 px a cm, the wall 220 px behind).

**The bend at true size.** Its most, each flame at its mean:

| Flame | Most bend at 1x | Sum over the screen (px^3) |
|---|---|---|
| Bunsen, wide open | 0.22 px | 174 |
| Bunsen, 0.3 open | 0.18 px | 216 |
| Bunsen, at its least | 0.19 px | 188 |
| Spirit burner | 0.24 px | 47 |

- At 4x a Bunsen wide open bends by 1.74 px, at 8x by 3.62 px: twice the zoom, twice the bend, once its edge is
  resolved. At 1x its box is 8 px wide, so a pixel's bend averages a sub-pixel edge: 0.22 px there, not 1.74 / 4.
- Its angle at 4x is 1.74 / (4 x 220) = 2.0e-3 rad, at the box's top, a third of its width from its axis. A small
  flame's schlieren shows 1e-4 to 1e-3 rad over most of it, more at a sharp edge.
- **What scales with the flame** (the user's "hotter or larger"): the angle goes with the gas's temperature contrast,
  -(n - 1) grad C. Its column grows with the path, and its gradient shrinks with the width, so a small flame bends a
  line of sight about as much as a large one. A spirit burner's most bend is the Bunsen's. What grows with the flame is
  how much of the picture moves: the Bunsen's sum is 3.5 to 4.6 times the spirit burner's.
- **The valve.** Closing a Bunsen's air makes its flame taller and lazier, so the least moves about as much as the most
  (the valve is no measure of size). Over a turn of the valve in 160 steps, the sum's biggest step is 1.3 % of its most,
  4 times its median step.

**In time.** Over its plume, in steps of 1/1200 s: the bend moves over 0.09 px; the biggest step is 4.3 times the
median. The wrap at 64 s is no bigger a step. A frame a second long shows its waves averaged to nothing (two such
frames 0.37 s apart are 5e-11 px apart).

**At 4x over a striped wall** (3 px stripes): 195 bare pixels and 2237 seen through the flame move by more than 0.02
(of the display's range). The most is 0.39. What an instrument reads (`colour()`) is the same with or without it,
pixel for pixel.

**Two cuts that were steps.** Both were found by the bend at 8x being four times that at 4x (a step's gradient is the
same in pixels at every zoom):
- The field's box ends where its light ends, but its hot gas is wider. Its column is now faded to nothing over the
  box's last 0.3 across, not cut.
- Under the burner's mouth the column was cut. It is now faded over a twentieth of the box's height; what is there is
  the burner itself.

**Bugs on the way.**
- The scene's body counter is past a body when its slots are written: the header named the next body.
- The least bend drawn was not written.
- A wide-open Bunsen stands still, so its pixels have no animated cache. Whether a pixel looks through flames alone is
  now read from its path's layers.

**On the GPU** (`data/plays/shimmer.json`, `make pass-cost`: a Bunsen at the screen's 4x, wide open, then at 0.3):
the frame 6.9 ms, as a settled frame was. Its first pictures showed the wall over a wide-open flame's box unmoved,
frame after frame, though `bend()` there came to 0.6 px. The CPU's own frames of the game's scene showed the same:
- The wall is drawn row by row, each row a whole pixel: a pixel read at a place bent by less than half a pixel read
  the same row, and moved only across (`wall_span` is continuous along its row). Over a flame its bend is mostly
  across, and the wall there is even between its lines: nothing showed.
- A bent pixel now reads the wall over the rows its box covers, each by how much of it (`wall_rows`); an unbent one
  as before, bit for bit (`wall_shown` is untouched).
- Held by a test of the game's own scene (the play to its 8x mark): over the box, 126 pixels move a level or more in
  0.05 s (none before).
- What shows depends on what is behind: a line of the wall within the plume's reach wavers; an even wall shows none,
  as in a room.

**The user's look (2026-12-09): "very stable and not really shimmering".** Over a real Bunsen the air above the flame
wavers. Here it did not, for two reasons:
- The solver's field is laminar and axisymmetric: it kept a wide-open Bunsen's hot column still up its box's whole
  height, some three times its visible flame's, and the turbulence began only over its box, where the bend had fallen
  to some 0.1 to 0.6 px.
- Over the box the bend is mostly across, and the wall there is even between its lines.

So the turbulence now begins where the flame's light ends (its tip) and grows over its visible height above it, in its
box as over it; its waves are carried up with the gas from its tip (a function of the time less how long its gas has
been rising). And the plume sways with the room's draught (0.1 m/s, a still room's; ASHRAE 55 and ISO 7730 take
0.2 m/s as still air), leaning by the draught over its rise as its height over its tip.

| | before | now |
|---|---|---|
| a wide-open Bunsen's bend over half a second, its flame (4x) | still | still |
| the same over its tip, in its box (4x) | still | 1.9 px |
| over its box at 1x, as the time moves | 0.09 px | 0.32 px |
| the game's scene over its box at 4x: pixels moved a level in 0.05 s | 126 | 338 |

Its tip: 0.53 of a wide-open Bunsen's box. Its tilt: a wide-open Bunsen's 0.068 rad, at 0.3 open 0.081, a spirit
burner's 0.21. The tip moves smoothly with the valve (a steep stretch near 0.44 open, some 0.02 of the box's height a
valve step of 0.004; no step more than 1.3 times the longer beside it).

The time test's pooled "biggest step at most 8 times the median" no longer held: its lowest place lies outside the
swaying plume half the time (its median step none). It is now each place's: no step more than 1.5 times the longer
beside it (1.05 measured).

The strength stays design: its measurements (Dai, Tseng and Faeth 1994, and others) could not be read for the number.

**The user's look (2026-12-09): "the shimmer is unbounded, it goes upwards infinitely".** A plume has no top: by
Morton, Taylor and Turner's, a Bunsen's gas 27 cm over its burner is still some 175 K over the room, its bend some
1.5e-4 rad (0.1 px at the screen's 4x, the wall 37.5 cm behind): what was drawn there (0.07 to 0.2 px) is of that order.
What made it look unbounded:
- Its eddies were the same 11 to 43 Hz all the way up. They now grow with the plume and slow with it, each frequency as
  s^(-4/3) (a plume's speed over its width): some 16 turns a second over the box, 4.5 at 22 cm.
- It was drawn to a bend of 0.004 px, far under what a pixel shows, so at 4x it reached the cap of 64 half widths
  (46 cm), cut there. It is now drawn while its bend could move a sharp line of the wall by a level of its colour
  (0.02 px: the line's contrast some 43 levels), faded to nothing over the last 0.4 of that height.

| over its box (4x) | its most bend | turns a second |
|---|---|---|
| 0.7 cm | 2.5 px | 16 |
| 9 cm | 0.65 px | 7 |
| 18 cm | 0.22 px | 4.8 |
| 26 cm | 0.03 px | 3.8 |
| 31 cm on | none | |

**The user's looks (2026-12-09): "it looks huge, very unrealistic"; "close to the flame it looks fine, the problem is
that it stretches too high"; "too extreme on large heights, I expect the effect to fade almost completely after some
height".** The bend falls slowly with height: by McCaffrey's plume correlation a 1 kW Bunsen's gas is still some 160 K
over the room 30 cm up, its bend half its bend at 10 cm. What keeps a real shimmer near its flame is the eye. A bend is
seen where it moves the wall by more than the eye resolves there: some one minute of arc, 0.29 mm on a wall 1 m away.
Near a Bunsen the wall moves 0.6 to 1 mm; higher up, under a tenth of a millimetre. The cut was in the screen's pixels
(0.02 px), so the more the screen zoomed, the higher it reached: it drew what no one at the bench could see.
- It is now drawn while it moves the wall by more than the eye resolves (one minute of arc at 1 m: `eye` in
  `data/shimmer.json`), in the flame's own half widths, so it ends at the same height at every zoom.
- Where it ends is estimated from the bend at the box's top. That estimate held its turbulence four times over and fell
  short of the turbulent bend actually drawn (2.5 px over the box against some 1.5): with the eye's least it ended 2.9 cm
  over the box, under bends the eye resolves. It is now eight times over: its height ends where what is drawn falls under
  the eye's least.

| over its box | its most bend (4x) | the wall moved | turns a second |
|---|---|---|---|
| 0.7 cm | 2.5 px | 1.1 mm | 16 |
| 2.9 cm | 1.6 px | 0.68 mm | 13 |
| 4.3 cm | 0.97 px | 0.41 mm | 11 |
| 5.0 cm | 0.33 px | 0.14 mm | 10 |
| 5.7 cm | 0.01 px | | 8 |
| 6.4 cm on | none | | |

At 8x the same heights (5.7 cm). A finer grid of pixels shows more of its finest waves (the wall moved 1.2 to 2.2 mm
near the box at 8x), which a pixel's width averages at 4x.

**The records.** Every experiment's strict run against its golden record (`make verify-check` on the runners, 69 min)
passes as it was: the wall's depth and the shimmer move no reading.

**O18 at half the pixels** (`lab_tests.view.3`), once merged with Stage 265 (everything on the bench 3 px higher):
48 of 4201 rays apart, the allowance 42.
- Each was a ray through the acid's jar, which is a lens: a layout's pixel's ray lands some pixels from its
  neighbour's on the wall.
- The check took a pass's pixel as whole when its layout's four rays brought one light. The pass's own ray, read
  between them, met a line on the wall that all four missed.
- The check now reads the layout at the pass's own point too: an edge there is an edge within the pass's pixel.
- It still fires on a pass whose wall stands at the screen's depth.

## 3. Open

- A vessel over a flame: its hot gas goes round the vessel's sides. The plume is drawn rising straight from the floor's
  top row, and wherever a body covers a pixel it is not drawn.
- Glass behind or around a flame (the wall seen through a beaker past the flame) is not moved.
- A flame's soot absorbs a little of the wall's light; the shift through it is added whole.
- Its waves are some twice as many across a half width as a plume's eddies (its size of its width), so the turbulent
  bend is about twice a measured plume's; near the flame the user found it right, so it stays.
- A line's motion is seen at less than its static acuity (hyperacuity); the eye's one minute of arc is where the shimmer
  is plain, not where a careful eye loses it.
- The turbulence's intensity, where it begins, the plume's spread and the room's draught are design values (the
  measurements could not be read for their numbers). Its turbulence is six waves, not eddies of every size.
- The bend's dispersion (air's index by wavelength) is not drawn: one index, at 589.3 nm.
- The flat tier (no compute) draws no shimmer.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The bench's depth: `wall_px()` from 750 mm; the flame's long-wave at its own scale | done |
| 2 | `lab/shimmer.hpp` (`data/shimmer.json`); the scene's shimmer slots; the shader's `shimmer_bend`; the screen pass's bare wall and a flame's pixels | done |
| 3 | Tests (`test_shimmer.cpp`); records; docs | done (every golden record as it was) |
| 4 | The commit gate; the GPU's pictures; the user's look | |
