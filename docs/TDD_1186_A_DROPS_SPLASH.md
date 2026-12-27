# TDD 1186: a drop's splash (Stage 1186)

GAME_SPEC §11 (Drops, A splash), §18 SM1, §20 `drop_splash`. TDD 1190 §6.3's first item. The inbox's answer to question
980, on the user's behalf: "measured shapes, declared, cheap"; masks over the geometry there is, at about a flame's or a
swirl's cost, no new 3D geometry; a splash where the drop meets the surface, then the plume, which "must draw for every
drop as the user asked, across layers and whether or not they mix". The screen alone: no kernel change, no record.

The stage was first built (to d7763d4462) as a flat drawing over the picture from fitted shapes at twice their size; it
was held, 3 of its 4 tests failing, read as a thin spike. This is its rebuild on Stage 1190's one-body drop.

## 1. The law (`drops::splash`, `data/splash.json`)

One law for any drop and liquid, by the drop's diameter D, its speed U = sqrt(2 g h) and the liquid's capillary length
a = sqrt(sigma / rho g) (the drop's own: drop and pool taken of one density). How far each source was read, and each
number, in docs/DATA_SOURCES.md "A drop's splash".

- **The crater** (Lherm, Deguen, Alboussière and Landeau 2022, J. Fluid Mech. 937, A20; arXiv 2012.10273, its text
  read): a hemisphere of radius R by the energy balance (their eq. 13, per unit density)
  `1/4 g R^4 + g a^2 R^2 + xi R^3 R'^2 = 2/3 phi Ri^3 U^2`, `phi = Fr^-0.156` on the drop's radius (eq. 19),
  `xi = 0.34`. Solved, not fitted: R_max from the quadratic in R^2, the time to any radius by the integral of
  `dt = sqrt(xi R^3 / (E - 1/4 g R^4 - g a^2 R^2)) dR` (Simpson's, 48 parts, with `R = R_max (1 - w^2)` to take the
  end's square-root singularity), and a radius at a time by bisection on it. The model test holds it to their eqs. 20,
  23, 25 and 27 (the time to the deepest is eq. 23's scale times 5/8 B(1/2, 5/8) = 1.687, which I integrated to check).
- **Declared about the crater**: its front no faster than U / 2 (the balance alone opens at an infinite rate, as
  t^(2/5)); closing in twice the time it took to open, its depth `R_max (1 - s)^2` at a share `s` of that time, slowing
  evenly to rest at the level (no measured closing found). This replaced a closing back along the way it opened, in the
  same time, after the 1/120 s frames (§4.1): that one ended at half the drop's speed, so a frame of 1/120 s could
  hold half its deepest and the next none; and it had Worthington's hollow gone at 39.2 ms, where his text has it
  there, flattened (now 16 % of its deepest).
- **The jet** (Iqbal et al. 2026, arXiv 2603.15896, its text read, its Fig. 4a read by eye by the stage's first build,
  not read again by me): its greatest height H/D against Fr = U^2 / g D on clean water, eight points from Fr 75 (0.8) to
  478 (7.2). **Declared**: taken at the drop's Weber number We = U^2 D / (g a^2), each point at its own We (We = Bo Fr,
  their Bo 0.884), because the collapse that throws it is capillary (Michon, Josserand and Séon 2017, their text read:
  "stay capillary driven") and Worthington's 5.1 mm drop from 8.1 cm (Fr 31, We 112) threw a column, which by Froude it
  could not. No jet under We 60 (Michon et al.'s onset, where for their 2.7 mm water drop We and Fr are alike); between
  We 60 and the first point, straight; past the last, the last.
- **Declared about the jet**: from the crater's closing, up to its height and back in the time a stone thrown that
  high takes (`up = sqrt(2 g H)`, lasting `T = 2 up / g`), its height `H sin^2(pi t / T)`, from rest to rest (it was
  thrown as the stone is until §4.1: that one ends at its speed thrown, a third of its height in a frame of 1/120 s); half as wide as the drop; of the drop's own liquid (Worthington: "the
  rebounding column ... consist[s] almost entirely of milk").
- **Not drawn**: the crown (We over about 193 for clean water, Iqbal et al.), a rim, the ring wave, the trapped bubble
  and its thin fast jet, droplets thrown, the column's break-up.

A burette's 4.6 mm water drop:

| fall | We | crater R | its deepest at | closed by | jet height | jet's top at | over by |
|---|---|---|---|---|---|---|---|
| 2 cm | 25 | 4.2 mm | 13.4 ms | 40.3 ms | none | | 40 ms |
| 5 cm | 63 | 5.5 mm | 14.7 ms | 44.4 ms | 1.5 mm | 62 ms | 80 ms |
| 10 cm | 126 | 6.6 mm | 17.2 ms | 51.8 ms | 13.1 mm | 103 ms | 155 ms |
| 20 cm | 252 | 7.9 mm | 19.7 ms | 59.3 ms | 27.1 mm | 134 ms | 208 ms |

Against Worthington's Series II (5.1 mm, 8.1 cm), which the model test holds: a hollow at 9.7 ms (more than half its
deepest), "the hollow flattens out" by 39.2 ms (under a quarter), a column at 97.9 and 109.5 ms (over 2.5 mm, no
hollow), all gone by 167 ms. My first reading had a column standing at 39 ms; the text has it rising after that frame,
so the check was written again to what the text says, not loosened.

## 2. The screen

- **The crater is a surface of the liquid**, the pass's tenth (`inside_crossing`, `inside_normal`, `inside_medium`, in
  the per-pixel source and in the truth alike), beside the vortex's cone: an ellipsoid of air (here a hemisphere: half
  width, depth, x across, depth under the level) taken out of the vessel's liquid. Its light is the pass's own: it bends,
  turns back and is coloured as any surface of the liquid is, a clear liquid's as a coloured one's. It rides in the
  vessel's shapes: `SHAPE_BLOCK` 21, `CRATER_LIE` 80 (the block was full at 80); a vessel with no crater has zeros there,
  and its picture is the same to the bit (`in_crater` is false where the half width is 0).
- **The jet is a body**, a blob (as the falling drop is, Stage 1190) of the drop's own liquid, upright on the crater's
  place, a layer nearer the eye than the vessel.
- **Where and when**: compose keeps a `SplashDue` for each drop in the air (its from, into, when it left and how long it
  falls, its across and speed, the drop's capillary length, where across the vessel it falls, and its liquid); its age
  from the lab's time the drop met the surface, so a frame between two ticks shows the splash's own state then (SM1). It
  is placed at `lands_at` (a stirred liquid's cone there), its depth no more than 0.9 of the liquid under it, its width
  no more than the vessel's. None in a vessel turned or flipped, and none where the supply's picture is drawn alone.
  The plume under it is Stage 1190's, from the same frame: the two are drawn together.
- **The drop's liquid lines its crater** (Worthington: the hollow lined with milk; Yan and Tang 2023, a dyed water drop
  stretched by the growing cavity into a continuous thin layer). At the landing it is the drop that fell; as the crater
  opens a share of it, the share the crater's area is of its area at its deepest (declared), is a film over the
  crater's wall (between the crater's hemisphere and the one outside it that holds that share more,
  `R_out^3 = R^3 + 2 s a^3`), drawn as the plumes are (band 0 of the plume's grid, each cell the mean of 36 lines of
  sight: the film is thinner than a cell). The rest is the drop flattened on the crater's floor, as wide as it is and
  as much thinner as it has given to the film: a body of its liquid (`<from>~landed`), drawn as it fell, a layer nearer
  the eye. As the crater closes the share given back shrinks with it, so at its close the drop is the ball just under
  the surface, and the plume (Stage 1190, `Flowing::Plume::from_s`) goes on from there, from its first frame. Tried
  before, each failing 1190's hand-over over stirred water: no lining (the crater's air took the dye away: colour step
  0.18), a lens of the drop under the floor (0.153), an even film of all of it from the landing (0.32 at 1/120 s: by
  4.5 ms the crater is 5.6 mm wide against a 4.1 mm drop), and the drop as a ball on the plume's grid (0.118, and into
  still water 9 px wide against 13: a 4 mm ball is three of the grid's cells across, and its edges, averaged over a
  cell, fall under the darkness the bench finds a body by).
- **A drop the lab has taken in a step the frame is in** (SM1 at 1/120 s): the lab takes a drop at the end of the whole
  1/60 s step its fall ends in, and a frame of 1/120 s can come before that end. Compose draws it on, from its
  `SplashDue`, till its fall's end by the frame's own time; the plume and its lining wait for that end. Without it, the
  frame showed neither drop nor splash (the hand-overs' `unseen`). A first version drew every drop in the air twice (the
  test's new check, the drop noted once and moving at every frame, caught it).
- **The speed it lands at** is the drop's own fall as drawn, from hanging at the tip to touching the surface where it
  lands (a stirred liquid's cone there): `sqrt(2 g h)`. The lab's own fall time, which 1190 draws the drop to keep,
  stands for one height for all three benches (some 4.5 cm, 0.94 m/s). Over stirred water the drop is drawn falling
  7.6 cm, to the foot of the cone.
- `Ui::splashes()` tells each one (`DropSplash`: where, the crater's depth and half width, the jet's height and half
  width, its age), for the tests.

## 3. Tests

`test_drop_splash_model.cpp` (the law, no screen; limits set before reading):

- Lherm et al.'s R_max within 0.5 % (eq. 20; eq. 25 with tension), its time within 1 % (eq. 23 times 1.687).
- Iqbal et al.'s points at their Weber numbers; none under Michon et al.'s onset (2.7 mm from 7.5 cm); a burette's drop
  none from 2 cm and 2.9 D ± 10 % from 10 cm; ethanol (its capillary length smaller) more than 4 times water's from 5 cm.
- Worthington's Series II, as above.
- SM1 in the law: every 0.1 ms over falls of 1 to 40 cm, water and ethanol, nothing changes by more than 5 % of its most
  in a step; it starts at 0 and is 0 once over.

`test_drop_splash.cpp` (person-paced, the screen's own pass, a drop let fall and watched frame by frame at 60 Hz; the
bench of `drop_bench.hpp`, shared with Stage 1190's `test_drop_body.cpp`): a copper sulfate drop into still water,
one over stirred water, a clear ethanol drop. Each frame: the splash told, the crater in the vessel's shapes, the jet's
body, and the pixels the crater changes (against the same scene with its crater taken out) and the jet changes. Held:

- the frame it lands, the splash is there, its age under a frame, at the drop's column and the surface within 1 px;
- what is told is what is drawn (within 0.5 px); a jet body exactly when the law has a jet;
- its deepest within 20 % of the law (or 1 px); a jet within 60 to 120 % of the law where it is 2 px or more;
- no crater opening again once closed, no jet while it is open; its last frame small, then none;
- the crater displaces a third of its pixels at its deepest (by its rays, the user's q1409: §5.1), the jet changes half of
  its (a third, clear);
- and all of Stage 1190's: the drop's hand-over into its plume, the plume's colour, and over stirred water the cone met.

On the tip without the drawing (23941261c1) all three fail at the frame of landing ("no splash"); with it, see §4.

## 4. Measured

The three benches, by their own numbers (the law's Weber number `rho U^2 D / sigma = U^2 D / (g a^2)` and Froude number
`U^2 / g D`):

| bench | D | fall | U | We | Fr | the law |
|---|---|---|---|---|---|---|
| 0.2 M copper sulfate into still water | 4.31 mm | 3.83 cm | 0.87 m/s | 45 | 18 | crater 4.8 mm deep, **no jet** (We under 60) |
| 1 M copper sulfate into stirred water, to the cone's foot | 4.14 mm | 7.60 cm | 1.22 m/s | 86 | 37 | crater 5.6 mm, jet 7.8 mm |
| ethanol into water | 3.10 mm | 3.95 cm | 0.88 m/s | 86 | 25 | crater 4.0 mm, jet 4.5 mm |

Into still water, then, a crater with no column is the law: Michon et al. saw no jet under We 60. Over stirred water
the law throws a jet. None was drawn there at first because the splash took the lab's fall speed, 0.94 m/s (We 51);
that was a bug, fixed by taking the drawn fall (§2).

A 30 ms crater lasts two frames at 60 Hz (§1's table: deepest at 14 ms, closed by 29 ms for a 4 cm fall). One frame
falls on its opening and the next on its closing, so a 60 Hz frame does not catch its deepest point, and its last frame
cannot be small. The person-paced tests' limits of the deepest frame within a fifth of the law and the last frame under
a fifth of the most were set without counting that. Which frames to hold them at has been asked of the inbox (watch at
1/120 s or finer with the limits unchanged; at 60 Hz, known wrong; or the crater held a frame). Until it answers, the
tests stand as written and fail on those two checks.

Fixed on the way, each found by the runners: compose multiplied gravity by 100 a second time (it is in cm/s^2 already),
which made a 4 cm crater; the balance's integral could give a NaN where `from + h N` rounded past 1, depending on the
machine's rounding (its last point is now 1 itself, and its integrand takes no difference of near numbers); the test read
the drop's size before any drop hung.

No record moves: the change is to the screen alone. SM1 walks of titration, standardise and titration_curve on the
runners gave exactly the rows main's own failed walk at 73c9e55f7 gives (the screen's own text, 131.6 by 78 tiles;
none of the splash's). The passes' budget: some 430 instructions a pass more (0.7 %).

## 5. Evidence

The screen's own pass (DROP_SHOTS_PASS), each 60 Hz frame from the drop at the tip to its plume, on the runners (run
de43baf46, at 4x zoom). Judged against what each bench's law says (§4), not against a high-We splash:

- **Over stirred water** (We 86, a jet by the law): the drop falls to the cone's foot. In the next frame a round
  hollow opens there, seen as the ring its surface bends light into, with the drop's liquid as a lens under its floor.
  The frame after, the hollow is twice as wide and the lens a thin bar under it. Then the hollow is gone, a column of
  the drop's blue liquid stands out of the foot of the cone, rises for two frames, falls back, and is gone, while the
  plume sinks under it. This matches Worthington's description in order (hollow, the hollow flattening, a column of
  the drop's own liquid, gone). It falls short of it in look: the hollow reads as an outline more than as a
  hollow, and the lining is a flat bar under the hollow, not a film on its wall.
- **Into still water** (We 45: no column by the law): a hollow for two frames, the lining under it, then the plume. No
  column, as Michon et al. saw under We 60.
- **Ethanol into water** (We 86): its crater is some 4 px across at this zoom. It changes few pixels where little lies
  behind it; its jet is 3 to 5 px.

Hand-overs (1190's limits, unchanged): into still water the colour step from the drop to what is under the surface is
0.035, and the shut-burette case passes too. Over stirred water it is 0.153, with the width 5 px off (limit 3.5): by the
first frame (4.5 ms) the crater, its front at half the drop's speed, is already 5.6 mm wide against a 4.1 mm drop, so
a lining of it is wider than the drop, and seen across its width, darker. Without the lining the step was 0.18.

### 5.1 At 1/120 s (the inbox's answer to q1312: A, and clear drops held to the refraction checks)

Run 4c76219d0, every check of 1/120 s frames, the limits as written. Passing: the drop bodies (still, shut, stirred,
specks), the splash's hand-overs into still and stirred water, the clear drop's hanging and jet checks and its falling
share. Hand-overs: into still water the drop's last frame 13 px wide, 0.143 dark, the first under the surface 15 px,
0.143 (colour step 0.010); over stirred water 14 px and 14 px, colour step 0.051 (limit 0.1, was 0.118 with the drop as
a ball on the plume's grid and 0.32 with an even film from the landing). The drop is noted once a frame and moves at
every frame. Failing, as written, awaiting the user (q1409): the crater changing a third of its pixels (still 29 %,
stirred 21 %) and the clear crater turning a quarter of its pixels wholly back (19 %).

**The user's decision (q1409, 2026-12-25).** On the first: "count the crater's pixels by displacement as the truth's ray
tracer gives it": a pixel counts if its ray lands at least 1 px from where it would without the crater (the backdrop is
plain, so a displaced pixel kept its colour and was not counted). The third is kept. On the second: "keep the 1/4,
measured at its source's own conditions": a bare crater in a very wide water cylinder, seen horizontally and straight at
it; the reading through the beaker's wall is told beside it, not held. §7 has how each is measured.

Run 51830530706 (the tip after main's merge, 0495228975), every check passing, the limits as written:

- **The crater, by displacement**, at its deepest frame: into still water 385 of its 412 pixels (93 %), over stirred
  water 534 of 558 (96 %); ethanol's 263 of 282 (93 %, told). Limit: a third.
- **The clear crater's total internal reflection at its source's conditions**: 92 of 250 rays turned back (37 %). Limit:
  a quarter. Through the beaker's front wall, told: 31 of 254 (12 %). It read 48 of 254 (19 %) up to 447acc24d7, and 31
  from a15f42ab77 on (run 4c76219d0, before main's merge): that commit draws the drop flattened on the crater's floor as a
  body of its liquid a layer nearer the eye, in front of the crater, and the rays bent through it meet the crater's wall
  less steeply, so fewer are turned back. Not the merge. The bare crater has no such body.

Frames (strips in the run's shots), judged against Worthington: over stirred water the drop lands at the cone's foot,
a hollow opens with the drop on its floor, the hollow lined and closing, the drop gathered as a ball under the surface,
then a thin column of the drop's blue rising out of it and falling back, and the plume going on: his order, hollow,
lining, column, gone. Into still water (We 45) the same without a column. Ethanol: an outlined crater, then a column of
a few pixels.

## 6. Not done

- The crown, a rim, the ring wave, the bubble, thrown droplets (§1).
- A measured closing of the crater; a measured jet width and its time course (Michon et al. give the jet's speed, not a
  width).
- Drops and pools of unlike density (Lherm et al.'s balance has both; ours takes one).

### 5.1 After the film (run f5e0c7c81)

- The film keeps all of the drop's liquid, but over stirred water by the first frame it is spread over a crater 5.6 mm
  wide. It is lighter than the drop seen whole: darkness 0.20 against the drop's 0.51, a colour step of 0.31 (the lens
  gave 0.153, darker; the 1190 limit is 0.1). Into still water and with the burette shut the hand-overs pass. The
  colour step and the width step (8 px against 3.5) come from the same thing, the crater being wider than the drop by
  the first 60 Hz frame. Both are part of the user's pending question (inbox 1312).
- The stirred landing: the splash sits on the cone at the drop's own column. The test had read the surface 0.7 px
  aside, where the cone's slope at its foot makes 1.36 px; it now reads it at the splash's column, and the check passes.
- Ethanol: the bench's 4x zoom was refused because the burette's details, opened by pressing it, lay over the ethanol's
  beaker. The bench now zooms before the press (34 px/cm, as the others). A clear drop against the plain wall is then
  seen only by its edge, 1 px by 3 at the tip (darkness 0.12), and in its first falling frame not at all: the 1190
  bench's hand-over checks find a drop by its darkness and were built for coloured drops. Its crater changes 13 of 89
  pixels at its deepest and its jet 8 of 59: a clear hollow and column bend a plain background little.


## 7. Clear drops, refraction checks (limits set before reading, awaiting q1312)

Written 2026-12-25 before any run has measured these, at the inbox's request; used only if the user chooses (b) in
q1312. A clear body is seen by what it does to what lies behind it, not by its darkness.

**The measure, the same for each body.** For each pixel of the body's footprint (the pixels its drawn outline covers
wholly), the point of the backdrop that pixel's ray meets, by the reference tracer (`optics_area_truth`; its ray's end
on the first surface behind the body, exposed for the test if it is not already), against the point the straight line
from the eye meets. Its displacement is the distance between the two in screen pixels. A ray turned back (total
internal reflection) counts as displaced. Two numbers per body per frame: the **share** of the footprint displaced by
at least 1 px, and the **mean** displacement over the footprint (px). Being a ray's end, not a colour, this is the same
whether what lies behind is plain or patterned.

**Whence the limits.** A sphere (or a cylinder across its axis) of radius R and relative index n bends a ray at height
h from its axis by about h / f, with f = n R / (2 (n - 1)) from its middle (paraxial). On a backdrop a distance L
behind, the ray's point moves by about h (L / f - 1). So every pixel farther from the axis than h1 = f p / L moves by
1 px or more, where p is a pixel's size (cm). Over a disc the mean |h| is 2R/3, so the mean displacement is about
(2R/3)(L/f - 1). The limits below take those, then leave a factor of about two for the paraxial approximation, the
partly covered pixels at the edge, and where L is uncertain. Numbers are for the bench as it is: ethanol (n 1.361 in
air), its drop D 3.1 mm (R 1.55 mm), water's n 1.333, the bench zoomed to about 34 px a cm (p 0.029 cm). L is taken no
larger than these, each its least (the backdrop could only be farther): 10 cm behind the hanging drop (the room's
wall), 2 cm behind the falling drop and the jet (the beaker's far wall), the beaker's inner radius (2 cm) behind the
crater.

| body | its optics | expected | share limit (displaced at least 1 px) | mean limit |
|---|---|---|---|---|
| The hanging drop at the tip | a ball, n 1.361, R 1.55 mm: f 2.9 mm; L at least 10 cm | h1 0.009 mm: all but its middle pixel; mean about 35 R | at least 3/4 | at least R/2 in px (2.6 px) |
| The falling drop (1190's streak, as wide as the drop, drawn length l) | its bending 1 + (n - 1) 2R / l (Stage 1190's blend), l = D + U / 60 s, the drop's fall from a burette's tip no more than 10 cm (U at most 1.4 m/s): l at most 2.6 cm, so n_eff - 1 at least 0.042, so f_eff at most 19 mm across its width; L at least 2 cm | h1 about 0.3 mm (1 px): all but its middle column; mean about 2R/3 (3.5 px) | at least 1/2 | at least 1 px |
| The crater: a hemisphere of air in water, R_c as drawn (the law's 4 mm) | relative index 0.75 (diverging, f = -1.5 R_c); total internal reflection beyond h = 0.75 R_c (44 % of the disc's area); L at least 2 cm | all but its middle pixel displaced or turned back | at least 3/4 of the half disc under the surface; and at least 1/4 of it turned back (TIR) | (none: a ray turned back has no displacement to average) |
| The jet: an upright spheroid of ethanol, half width 0.25 D (0.78 mm, 2.6 px) | a cylinder across, n 1.361: f 1.5 mm; L at least 2 cm | h1 0.02 mm: all of it; mean about 9 R_j | at least 1/2 (its edges are mostly partly covered pixels), in frames where it is at least 3 px wide | at least 1 px |

These limits stand as written, whatever a run later reads. If one fails, it is reported as failing, and the cause is
found in the drawing or the measure, never by changing the number.

**The crater's turned-back quarter, where it is measured** (the user, q1409, 2026-12-25). Through the beaker the crater
turned back 19 % (48 of 254): the beaker's front wall bends the rays before they meet it, and the 1/4 came from a bare
hemisphere seen straight on. The user: "keep the 1/4, measured at its source's own conditions". The test
(`bare_crater`) takes the crater as drawn at its deepest frame (the Inside's public fields `crater_half`,
`crater_depth`, `crater_x`, `crater_under`, under a liquid level) bare in a water cylinder 50 cm in radius whose 2 mm wall
is of water's index (1.333 at 550 nm), and sends one ray along the line of sight through each pixel of its half disc
under the level (those its outline wholly covers, at the bench's pixels a cm), horizontally and straight at the crater,
through `trace::trace`; each ray's turns at the crater are counted by the tracer's hook (`trace::turned_whole(10)`). The
cylinder's axis is 49.5 cm behind the crater, so its front wall is 5 mm in front of it (nearly flat there: a ray 1 mm
off the middle is moved under a micrometre) and the rays meet its far side at normal incidence. Held: a quarter turned
back. Read: 92 of 250 (37 %; a hemisphere's 1 - 0.75^2 = 44 % less its edge pixels). The reading through the beaker's
wall is told (a MESSAGE), not held: 31 of 254 (12 %), with the flattened drop in front of the crater (a15f42ab77; §5.1).

**The crater's third, by displacement** (the user, q1409, 2026-12-25). The coloured drops' crater check counted a pixel
when its colour changed by 3 %; against a plain backdrop a displaced pixel keeps its colour (29 % still, 21 % stirred).
The user: count by displacement, as this section's measure does (a pixel whose ray lands at least 1 px from where it would
without the crater, or meets another surface), over every pixel of the crater's outline; the third is kept. Read: 93 %
still, 96 % stirred.

## The user's answer on a too-faint plume (q1557, 2026-12-25 ~23:40 UTC: "Drops smoothness: Recommendations approved")

(a), with the Inbox's condition, which the approval included. A frame in which no pixel of the plume is dark enough to
measure a width is held by its colour step alone (under 0.1); every limit unchanged. The check must still fail when
the plume flickers between measurable and not: a fail-first self-test feeds a corrupted trace that toggles
measurable/unmeasurable from frame to frame and shows the check fires.

## 8. The drop's liquid into its plume, smooth (SM1 at 1/120 s)

The check (75c485c4b3, on 62e81dc2a2's drawing): from the landing to 150 ms, frame by frame, the drop's liquid under the
surface (found by darkness as the hand-overs find it) steps in colour under 0.1 and in width at most a quarter of it or
2 px. Limits set before any reading, never widened. Four drawings were tried blind and each failed somewhere new:

| drawing | still water | stirred water |
|---|---|---|
| baseline (62e81dc2a2) | width 5 and 6 px at 42 to 50 ms | colour 0.32 and 0.19 at 50 to 58 ms |
| 1: the ball shrinks in place | width 13 to 5 px at 75 ms | colour 0.12, 0.13 |
| 2: the ball follows the plume's middle | width 12 to 5 px at 117 ms | the plume sank below the rows read |
| 3: rows read to the floor | width 4 px | colour 0.15, width 19 px at the floor, 100 to 141 ms |
| 4: the ball keeps its size, thins, follows the run's darkest row (5dca948447) | width 6 and 5 px at 75 to 83 ms; a 2 to 3 px near-black spot at 117 to 141 ms | colour 0.13 to 0.15, width 6 to 20 px at the floor |

### 8.1 What the ball and the plume are

- **The plume is the drop.** Its run (Stage 716, `drop_plume::solve`) starts from the drop itself: a ball of the drop's
  liquid of its radius, its middle 1.05 radii under the surface, with the ring its landing makes; the solved flow carries
  it, and what it holds of the drop's liquid is kept (`Frames::held`). Its band 0 is the drop's liquid diluted by under a
  quarter. Read from the built runs (a probe of every run, its band 0's volume and moments; the benches take Re 25 to
  60, ring 3, floors 8 and 16): band 0 holds 0.96 of the drop's volume at the landing and still 0.93 at one time unit,
  0.89 at two, 0.86 at three. Its middle sinks from 1.05 radii to 2.3 by half a unit, 3.3 by one, 4.9 by two; its spreads
  stay a ball's (0.45 to 0.57 radii across and down, a ball's own 0.45) until it meets the floor, where it widens
  (2.3 radii across by five units on a floor of 8) and thins. So over the 150 ms watched (under two time units still,
  some four stirred) the run does not dilute the drop: it carries it down, a ball, to the floor.
- **The ball is the drop drawn a second time.** The crater's gathered ball (`~landed`) is a sharp body of the drop's
  liquid, refracting, a layer nearer the eye. At the crater's close the drawing switched (baseline), or cross-faded
  (tries 1 to 4), from that body to the run's band 0 on the vessel's plume grid: 48 cells across the whole vessel
  (3 to 4 px each at this zoom, a 13 px drop three or four cells), read between cells, and drawn by colour alone. The
  same liquid at two resolutions and by two kinds of light: §2 read the drop as a ball on the plume's grid at 9 px wide
  against the body's 13, its colour 0.118 off over stirred water, its edges averaged over a cell under the darkness a
  body is found by. No matter passes between them: the hand-over was a switch (baseline) or
  a fade at a declared time (tries 1 to 4), not a transfer at any rate the physics has. Each try moved where the two
  drawings disagreed: a fading ball over a lighter grid ball gives a width that falls by the grid's edge once the ball
  is under the darkness found (tries 1, 2, 4); the plume sinking under the rows read lost it (2).
- **At the floor** (stirred: the cone's foot 7 radii over it) the run's band 0 meets the floor by 100 ms and spreads.
  On the grid that is a lens a pixel or two thick and wide, its darkness near the finding's, so the width found jumps
  between its middle and its whole spread (6 to 20 px) as its rows cross the darkness found.

### 8.2 The design: the drop's undiluted liquid is one body, the rest the grid (GAME_SPEC §20 `drop_core`)

Written before any reading of it. One law for every drop's plume, splash or none:

- The drop's liquid the run has not yet diluted (band 0) is drawn as one body of the drop's liquid, as the crater's
  gathered ball is, from the run's first frame for as long as its plume is drawn. Its volume is the share of band 0
  the run has left (its volume at that age over its volume at the landing): the rate the drop's liquid passes into
  the plume is the run's own mixing, solved (Stage 716's flow; a few per cent a time unit here), not a declared time.
  Its shape is the ellipsoid of band 0's moments (a uniform ellipsoid's half widths, sqrt(5) times its spreads), scaled
  to that volume at the drop's own size; its middle goes down as band 0's does, from just under the surface (the
  gathered ball's place) at the run's depth scale, no lower than the floor. At the landing that is the drop's ball
  itself (its moments are a ball's of the drop's radius), so the gathered ball goes on as it was: nothing switches at
  the crater's close.
- The run's grid draws its other bands (the drop's liquid diluted past a quarter): the plume grows out of the ball at
  the rate the run dilutes it. All of the drop's liquid is drawn once, at every frame.
- **The floor by the same law**: where band 0 meets the floor its moments flatten and widen; the body is that ellipsoid,
  so the ball becomes a lens there as the run's liquid does, with no rule of its own.
- It fades with its plume (its colour and the edge it bends by, as the plume's `kept`).
- Its cost: one body a plume (a few in a titration), reserved with the others.

Tests (§3's SM1 check, the user's q1557): a frame where no pixel of the liquid is dark enough to have a width is held by
its colour step alone, from or to the plain picture; and it may not flicker: once found and then lost, it is not found
again within the 150 ms. Its self-test (fail-first) feeds a corrupted trace, a faint body (darkness 0.09: each colour
step to and from the plain picture under 0.1) found and lost frame by frame, and shows the check fires; a trace fading
once to none passes.

### 8.3 Where it stands (2026-12-26, 05:40 UTC: stopped for the day's usage)

- **The strips are not looked at yet.** Rendered on the runners (run/stage-1186/53cd062bc, Actions run 51884829637:
  try 4 and the baseline, still and stirred, every 1/120 s frame, every pixel, DROP_TRACE on), they were still running
  after three hours. Why the case is so slow: each frame reads the truth's tracer (`optics_area_truth`) per pixel, for
  the crater's displacement, every body down the column to the floor (Stage 1186 try 3's rows), and the strip; the
  still case alone took 735 s on a runner, and a strip of every pixel down to the floor at every frame took over two
  hours. A look needs a short window (the strip from 30 to 150 ms, every other pixel, the column's rows only), not the
  whole case. A local run of it was stopped at 18 minutes (two of the Mac's slots).
- **Read from try 4's run log instead** (run ea447a3a9): into still water the width steps 14, 8, 13 px at 66, 75, 83 ms,
  a one-frame dip at the row its middle is read at, not a trend; at 117 and 133 ms a single row (934, 937), 2 to 3 px
  wide, darkness 0.98 and blue-saturated (red let through 0.02, green 0.5): a path far longer than the drop's through its
  liquid, next to the thinned ball (a ray turned inside the ball's lens, which is a ball of liquid in air at index 1.34
  where under water it would be 1.005: to be seen in the strips). Over stirred water the liquid reaches row 1079, the last
  row read (the floor 2 px under it), by 100 ms, and its width found steps 18, 2, 8, 28, 17 px as the lens's rows cross
  the darkness found; then none.
- **Built, not run**: §8.2's drawing, compiled, on a local commit (not pushed); the q1557 check and its self-test,
  pushed: the self-test failed first against the check without its flicker rule (its corrupted trace: 0 flickers found),
  and passes with it.
- **Next**: look at the strips (or render the short window), confirm or correct §8.1 by them, then run §8.2's drawing:
  two runs of the drop checks at most, then four strips and one remote-check of the pushed tip. The temporary probe of
  the runs' band 0 (`test_zz_probe1186.cpp`) and the baseline patch for the strips are kept outside the tree
  (/tmp/splash1186/kept).

### 8.4 §8.2's drawing on the runners (run 51967259210, tip 42be0f569b): two cases failing, and why

- **Over stirred water** the core went "gone in a frame" at 141.7 ms (colour step 0.388). It was not gone: at 4x about
  the beaker's top two fifths the screen ends at row 1079 and the beaker's floor lies some 16 px under it (200 mL in the
  250 mL beaker, 33.98 px a cm), so the body, still above the floor and sinking at its run's rate (3 to 4 px a frame),
  went off the screen. The rows past it read blank (`reach` to the box's foot, off the screen). Mend (5ebd58fdd0): the
  splash's bench zooms about a point low enough that the beaker's foot is 4 px over the screen's last row; the measure
  and every limit unchanged; Stage 1190's benches zoom as before. **The bench's framing: for the user's word.**
- **Into still water** the width read at the middle row dipped 4 px for single frames (14, 10, 14 at 42 to 50 ms; 15,
  11, 15 at 92 to 100 ms; limit 3.5). Read from the code, not yet from pixels: the gathered ball and the core, a layer
  nearer the eye, took their liquid's whole refraction as a ball in air (index 1.34), so they showed an inverted,
  magnified picture of what lay behind them (the surface, the plume's wake), which swept through them as they sank and
  moved the darkness-weighted middle row. Under water a drop of nearly the water's index bends next to nothing. Mend
  (a30cb0bcf8): such a body bends by its index relative to the liquid around it (`bends_in`, from
  `optics_liquid_index`, the scene's own index of a liquid), the same rule for the ball and the core.
- Run of both, with Stage 1190's `test_drop_body.cpp` (the ball's refraction moves its hand-over): run/stage-1186/793325e85
  (Actions 52079636231), 7 of 8 cases passing: all four of 1190's, stirred (the core on the screen to 150 ms, sinking to
  row 1062, widths 13 to 16, colour steps under 0.1) and the clear drop. Into still water the dip at 42 ms is gone (widths
  12 to 14 there); one frame still dips, 91.7 ms: width 13, 7, 13 and darkness 0.164, 0.127, **0.094**, 0.151 (two bodies
  found, 886..895 and 897..898): the whole core lighter for one frame, not its width alone. Not yet found: what lightens it
  for one frame at about 0.6 of the plume's time units (a run frame's band 0 read, `kept`, or the plume's mixes taken
  again). Next: read band 0's sums and `kept` at those ages (a MESSAGE, or the run's frames), mend at the cause, one run.
