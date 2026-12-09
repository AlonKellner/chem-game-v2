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

**Over the box: a plume whose heat is kept** (§2's refactor; `lab/plume.hpp`, `data/plume.json`). For an ideal gas at
the room's pressure, rho c_p (T - T_room) = rho_room c_p T_room delta, so a plume's heat flux through a height is
rho_room c_p T_room times the integral of delta w over it, and the air it draws in carries none: the same at every
height, its flame's heat to the air. Its speed and its widths are Heskestad's (as CFAST gives them); its centreline's
delta is solved from its heat at each height, so it can be no hotter than its heat allows, and its contrast falls as it
spreads. Its heat is its burner's: a Bunsen's gas burnt, less its light and less what its vessel takes; a spirit
burner's the kernel's. It begins where the flame's light ends, or where its centreline falls to 900 K over the room if
that is higher, and is blended in from the field's hot gas up to the box's top. Under a vessel it rises from the
vessel's floor as wide as the vessel.

**Turbulence.** The plume's column is times 1 + a N: a, its centreline's temperature fluctuation (0.38 of its excess)
averaged along a line of sight across its eddies (0.136); N, twelve whole-hertz waves (2 to 90 Hz, so the 64 s wrap is
no step) weighed by a Gaussian in their logarithm about the frequency its eddies pass at (its speed over their size),
carried up with its gas, each averaged over the frame's span. No sway: the room's air is still (the user).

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
body carries everything the shader needs, free of the view's scale: in its vec4 8 its refractivity a metre of its
half width, that half width (m), its plume's height over its virtual origin where it begins and its rise a second
there (half widths); in its vec4 6 its turbulence, its excess, radius where it begins and its reach (half widths);
FLAME_CYCLE's z where it begins (a share of its box); REFRACT's z its eddies a radius (a flame has no floor;
FLAME_CYCLE's w is its light's tag, Stage 281); REFRACT's y its layer. A pixel within the flame's box, or within the
plume's reach over it and three of its radii aside, is within its shimmer. The reach is where its steepest bend, its
turbulence's peaks (2.5 rms) included, falls to 1e-5 rad, the same at every zoom.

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

### The refactor: a plume whose heat is kept (the user, 2026-12-09)

**The user's look**: "It's still strange, especially when it's below a vessel. I want the shimmer to be driven by a
temperature contrast, which can't be so extreme at the height it reaches." Then: "The actual thing I want is for the
heat in the air and the shimmer to follow the energy conservation laws. The heat density is limited ... if the heat
disperses - there must be less heat concentration." A general heat-differential shimmer, a flame one case; this stage
the flame's, the next the other sources (a hot vessel's sides and mouth, a hot plate, a cold sinking plume). "Take
whatever the physics give"; "source the values"; no sway, the room's air still.

**Phase 0: what was there.** A Bunsen wide open (its box 22 cm, 973 W at the valve) bent by 1.1e-3 rad 20 cm up in
its turbulence's flicker, where a plume carrying its heat bends by some 3 to 4e-4: three to fourteen times over. Its
mean matched such a plume within 1.3; its turbulence did not, and nothing held the heat. The solver's box is cut at its
sides (its hot gas is wider than its light), so the plume takes over from its tip.

**What was built.**
- `lab/plume.hpp` (`data/plume.json`): a Gaussian plume in still air, its heat flux the source's at every height
  (closed form: its excess H / A(zeta), A going as zeta^(5/3); delta = e / (1 + e), never 1). Its centreline excess is
  within 5 % of Heskestad's at every height. `check_heat` holds it, and fires on one that is not.
- `shimmer::bunsen_heat`: its methane at the valve burnt to steam (802.3 kJ/mol), less its radiant fraction and what
  a vessel takes (`ItemView::vessel_w`, the kernel's flows from the flame's cell into the vessel). A spirit burner:
  the kernel's `released_w` and its plume edge's flow (`ItemView::plume_w`).
- The shader's plume from those numbers; its turbulence about its eddies' frequency; no sway; drawn while it bends
  by 1e-5 rad.
- Found on the way: FLAME_CYCLE's w is the light's tag (Stage 281), so the eddies went to REFRACT's z.

**Measured** (`test_shimmer.cpp`, its heat read back from what it bends: the column from the bend's sum across, times
the room's heat a unit of delta, its speed, over 1 + lambda^2):

| burner | to its plume | read back at 0.1, 0.3, 0.6 of its reach | its reach |
|---|---|---|---|
| Bunsen wide open | 907.8 W | 907.4, 907.4, 907.4 W | 2.24 m |
| Bunsen at 0.3 | 377.5 W | 377.3, 377.3, 377.3 W | 1.57 m |
| spirit burner | 63.0 W | 63.0, 63.0, 63.0 W | 0.80 m |
| Bunsen under a beaker taking 300 W | 607.8 W | 607.5, 607.5, 607.5 W | 1.83 m |

A Bunsen wide open releases 950.6 W (its light 4.5 %, 907.8 W to the air); at 0.2, 342 W. Its bend over its box at 4x:
0.23 px 2 mm up, 0.22 at 1.7 cm, 0.18 at 6.8 cm, 0.09 at 27 cm, a hundredth at 1x past a metre. Its contrast's fall is
slow because its centreline is hot near the flame (Heskestad's 500 K at a flame's tip) and falls as z^(-5/3) only once
cooler than the room is warm. Over half a second its bend over the box moves by 0.33 px at 1x; its time's mean is its
mean (0.1057 against 0.1056 px).

**The user's look at the refactor (2026-12-09): "Now I can't see the shimmers at all. Shouldn't I expect to see a
noticeable difference near the flame itself?"** Two causes, both mine:
- The 900 K cap moved where the plume's law begins from the tip (0.53 of a wide-open Bunsen's box) to 0.81, and its
  turbulence moved with it. Between them, over the flame where its contrast is greatest (its mean bend 1.6 px at 4x),
  nothing moved (1e-8 px). The turbulence now begins at the tip again, on the field's gas as on the plume's (the cap is
  the plume's mean's alone); its speed and size there are the plume's law's, read below where it begins.
- Its waves were a narrow band (a Gaussian in log hertz, half an octave) about its eddies' passing frequency, some 80
  to 140 Hz near the flame: a frame of 1/60 s averaged four fifths of it away. They are now von Kármán's spectrum, whose
  slower part (the wider eddies, a person's visible wobble) a frame keeps.

| a Bunsen wide open, at 4x, a frame of 1/60 s | its mean bend | its flicker (rms) before | now |
|---|---|---|---|
| under its tip (0.26 of its box) | 1.56 px | none | none |
| 0.68 of its box | 1.64 px | none | 0.13 px |
| 0.72 | 1.64 px | none | 0.13 px |
| its box's top | 0.23 px | 0.066 px | 0.063 px |
| 1.5 of its box | 0.15 px | 0.088 px | 0.065 px |

At true size this is a wall moved by some 0.05 mm, 37.5 cm behind the flame: a shimmer plain to an eye looks past a
flame at what is far (the displacement goes with the distance behind), not at a wall close behind it. Held by `shimmer:
its gas is turbulent from where its light ends ...`.

**The user's look (2026-12-09): "It looks good. My single issue is that in some cases the refraction index can change
so abruptly that whiskers and hairlines start to appear ... just above the flame there's a thin line"** (a save: the
vapour bench at 6.8x, a Bunsen all but shut, its valve 0.03). Then: "shouldn't it have been smooth already ... the
energy must be conserved, so light cannot be missed, right?"
- **The line**: a flame that small gives its plume's law nowhere in its box to begin (its excess under 900 K only over
  its box's top), so it began at the top, and the field's hot gas under it gave way to the plume in one row: a bend of
  14 px there against 1.7 elsewhere. Now the field is handed to the plume over a quarter of its box at least (from its
  tip, or 0.75 of its box if lower), the plume read under where it begins as its law goes on; the region drawn is as
  wide as the plume wherever it is blended in.
- **Light missed (the user's point)**: each pixel read a pixel's box of the wall moved by the bend at its centre, so
  where two neighbours' bends differed by more than a pixel the wall between their boxes was seen by none (or by
  both): a tear. Now each pixel reads the wall over where its own box is seen, each edge moved by the bend there from
  the columns either side of it; an edge is its neighbour's, so the boxes tile the wall (`shimmer_box`, `wall_box`;
  held to 2e-5 px, the pass's single precision). One more column read a pixel.
- **Smoothness**: a bilinear read of the field's grid has a gradient that steps at every cell's edge, and the bend is
  that gradient: the hot gas is now read by a quadratic B-spline (nine cells), mirrored over its axis, carried past
  its box's sides (faded from 0.7 of its half width to 1.3, not cut at 1) and under its bottom. Every fade is C2.
  The turbulence under a vessel grew from the floor in one row (its tip at the box's top): its ramp now goes on over it.

| at 7x, its bend's most change from a pixel to the next | before | now |
|---|---|---|
| the user's save, a Bunsen at 0.03 | 14.3 px (its box's top) | 0.35 px |
| a Bunsen under a beaker, moving | 5.0 px (its floor) | 0.20 px |
| a Bunsen wide open | 0.53 px | 0.48 px (its base: the burner's mouth) |

A pixel's box is seen from 0.43 to 1.56 px a side (no fold). Held by `shimmer: no tear, no step ...`.

**The user's look (2026-12-09): "a strange pixelated artifact which appears for some of the flicker loop, it's on the
sides"** (a save: the vapour bench at 6.4x, a Bunsen at 0.46 under a flask on gauze, its water warming). On the GPU the
flask's glass, its sides and its waterline, broke into speckle every few tenths of a second and settled again: its pixels'
histories started over.
- **Ours**: a flame's shimmer lies in its body's vec4s 6 and 8, FLAME_CYCLE's z and REFRACT's x and z, and those were in
  its light's tag (Stage 281) and its shape's tag (Stage 33). Its plume carries what the flask does not take, which moves
  at every step as the water warms, so both tags moved at every step and every kept beam that met the flame was traced
  again. The shimmer is drawn as a pixel is shown and read by no ray: it is now in neither tag. Held by `shimmer: a
  flame's shimmer is in no tag a kept beam is held to ...` (the light's tag moved between two moments before, 595804 to
  352241).
- **Not ours**: what remains is the flask's own. Its contents' signature (IDS's y: its liquid's rows, its level and its
  surface) and its content tags move as its water warms and expands, every 50 to 500 ms at 1x on this save, and a
  pixel whose rays pass the rows that moved starts again (Stage 77's rule: its rays moved). The glass's steep sides and the
  waterline are where the rays reach the surface. Main does the same: on the GPU, the save played on main (10dc2f19) and on
  this branch, its flask's sides start again at the same shots (every 30 frames or so), the speckle as large. Left to a
  later stage: a level moved by a hair could carry its pixels' histories over.

## 3. Open

- Other sources of heat, and of cold (the next stage, the user's): a hot vessel's sides (their boundary layer, from
  its rings' losses) and its mouth, a hot plate, an oven, a cold vessel's sinking plume; laminar or turbulent by its
  Rayleigh number. `lab/plume.hpp` takes a cold source's heat already.
- A vessel over a flame: its hot gas goes round the vessel's sides; the plume rises from its floor as wide as it,
  drawn over it.
- Glass behind or around a flame (the wall seen through a beaker past the flame) is not moved.
- A flame's soot absorbs a little of the wall's light; the shift through it is added whole.
- Heskestad's laws are a fire's far field; near a small flame they are taken from where its light ends, no hotter than
  900 K over the room. His profiles carry some 0.75 of the heat in their mean (Tamanini 2018); here the mean carries
  it all.
- A Bunsen's radiant fraction is a diffusion flame's and a premixed one's, not a Bunsen's measured.
- The turbulence is a band of twelve waves, not eddies of every size.
- The bend's dispersion (air's index by wavelength) is not drawn: one index, at 589.3 nm.
- The flat tier (no compute) draws no shimmer.
- A flask's water warming moves its level by a hair every few steps, and the pixels whose rays cross those rows start
  again: speckle on its sides that settles (main's too, Stage 77's rule).
- Gas whose composition differs from the room's bends light at any temperature (its refractivity by its molecules, as
  its density by its heat): a gas leaving a mouth (Liquid's cloud gives its outflow's composition), carbon dioxide
  poured, a burner's unburnt gas. A later stage (the user's, 2026-12-09).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The bench's depth: `wall_px()` from 750 mm; the flame's long-wave at its own scale | done |
| 2 | `lab/shimmer.hpp` (`data/shimmer.json`); the scene's shimmer slots; the shader's `shimmer_bend`; the screen pass's bare wall and a flame's pixels | done |
| 3 | Tests (`test_shimmer.cpp`); records; docs | done (every golden record as it was) |
| 4 | The commit gate; the GPU's pictures; the user's looks (an eye's least; then the refactor asked) | done |
| 5 | The refactor: `lab/plume.hpp` (`data/plume.json`), a Bunsen's heat, a vessel's share; the shader's plume, no sway; tests (its heat read back); docs, sources | done |
| 6 | The commit gate; the GPU's pictures; the user's look ("can't see the shimmers at all") | done |
| 7 | Turbulence from the tip again, von Kármán's spectrum; a test of it | done |
| 8 | The commit gate; the user's look (whiskers and a line over a small flame) | done |
| 9 | Light kept (`shimmer_box`: the pixels' boxes tile the wall); the hot gas by a B-spline, carried past its box; the field handed to the plume over a quarter of its box at least; C2 fades | done |
| 10 | The commit gate; the user's look (speckle on a flask's sides) | done |
| 11 | The shimmer out of the light's and shape's tags; a test of it | done |
| 12 | The commit gate; the user's look | done |
| 13 | Signed off by the user (2026-12-09); the land | done |
