# TDD 1429: a balloon's shapes, simulated

GAME_SPEC §13 "A balloon's shape", §12.3 "A balloon is its rubber's shape". The user, walkthrough 20 (approved in the inbox,
q1480, 2026-12-25): "We need a good ballon visualization to sell this, something which will look convincing enough, more
than just a sphere. Perhaps we can model a balloon and create geometries in advance with a simulation? Calculate the
gemoetries for difference volumes, then use those in runtime. ... we want the balloon transparency and optical properties
to be just like any other beaker, and also change according to the stretch of the balloon (more volume stretches it
thinner and it becomes less absorbing)."

Not this stage: the burst (Stage 1430), and the rubber's pressure on the gas (Chem's later stage: the kernel's bag stays a
slack cell at the room's pressure; the curve the simulation gives is below, for Chem).

## The rubber

An axisymmetric thin membrane of incompressible rubber, the Gent-Gent law of Mangan and Destrade 2015 [@mangan2015gent]
(eq. 3.2) with their Table 1's constants fitted to Merritt and Weinhaus 1978's balloon [@merritt1978balloon]: c1 =
27.65 kPa, c2 = 3851 Pa, Jm = 53.33. Its rest shape: a sphere of Merritt and Weinhaus's 1.9173 cm with an opening at its
foot of the neck's radius, 5 mm (declared: `balloon_neck_rest`); its rim held at the mouth's outside radius.

**The solver** (`lab/balloon_solve.hpp`, `settle`): the meridian as 96 frusta of equal rest length; the strain energy the
law's over each frustum's rest volume, its stretches the frustum's length over its rest length (`l1`) and its middle radius
over its rest one (`l2`); the balance the least of that energy at the volume held, the pressure its Lagrange multiplier.
Newton's method on the Lagrangian (the gradient exact, its Hessian by differences of the gradient three nodes apart at once,
a step halved till the imbalance lessens), to 1e-11 of the rest's forces. A first try, shooting Yang and Feng's equations
along the meridian from the top to the rim (and from both ends to the middle), did not converge: the top's stretch
decides the far end too sharply for Newton's differences. The weak form has no such trouble and gives the same balance.

**The family on a mouth** (`chem_balloongen`, `data/balloon.json`): inflated on its own neck to 45 mL, its rim walked out to
the mouth there in 20 steps, then down by 2 % steps while its pressure stays over 400 Pa (its least taut volume, some
32 mL) and up while Newton's meets it (to some 3 L, where the law's limit nears: a meridian stretch of 6.6 at the neck).
Each of the 48 stored volumes (1 to 4000 mL, geometric) is then solved from the walked shape under it. Under the least
taut volume the rubber is a limp sleeve (declared: `balloon_limp_sleeve`): the least taut profile's heights times k, its
radii k of its own and 1 - k of a flat disc's on the mouth, k found so it holds the volume. Past the most the law reaches,
its last shape drawn out (it bursts by then: Stage 1430). Five mouths: 0.5, 1.0, 1.5, 2.0 and 2.5 cm (the lab's flasks'
and tubes' outsides; the 250 mL conical flask's 1.7 cm). Some 12 s at build.

## The few numbers

Each shape is kept as 18 numbers (GAME_SPEC §6, cells and profiles: never a grid of points): its meridian's length, its
angle from across along its length a Chebyshev series of 12 terms, its thinning `1 / (l1 l2)` a series of 5. The profile is
that angle integrated from its top, its rim moved onto the mouth (the miss shared by the square of the length's share). At
runtime (`balloon::profile`) the numbers are interpolated straight between the mouths and between the volumes by the
volume's logarithm, drawn at 16 corners, each rounded by the arc that reaches halfway along its shorter piece (a curve whose
direction turns smoothly); the heights are drawn out till the drawn inside holds the gas (twice: `balloon::vessel`). Its
rubber's outside lies its thickness out along the normal, `h0 / (l1 l2)` there, `h0` the rubber's mass over its rest area
at latex's 0.92 g/cm3 (0.47 mm for the palette's 2 g).

**The fit's error** (limit written first: half a pixel, 0.043 cm): at worst 0.0145 cm (0.17 px), a limp sleeve's on the
1 cm mouth; at worst 0.11 px of a simulated one.

## The optics

The balloon is drawn as a vessel's glass upside down (`OpticsBody::shaped`, `body.flipped`): its base its top, its brim its
neck, traced by `trace::revolved` as any vessel's wall. Its rubber refracts with latex's index, Wood and Tilton 1949's
pale crepe rubber at 25 C [@wood1949rubber] (n_D 1.519; `data/optics/media.json` "indices"), and reflects by Fresnel's law
at each face as glass does. It absorbs by the latex curve (the calibrated colour of the medium "latex") over its own
thickness: the curve is the rubber's at `curve_mm`, 0.47 mm, its rest thickness, so the wall's row per cm is the curve's
optical depth over 0.047 cm. It replaces the ball's `(30 / radius_px)^2` screen-size thinning: a 3 L balloon's top is 0.047
of its rest thickness, and passes the curve's transmittance to the power 0.047. The flat picture (no GPU) draws its outline.
The screen's box for it is its profile's (`size_of`), on its mouth (`rect`).

## Tests (`test_balloon.cpp`; every limit written before the number it holds was read)

| test | limit | read |
| --- | --- | --- |
| the solver on a hemisphere at the source's radius and thickness against eq. 2.14 | 0.1 % at each stretch, 1.02 to 4.6 | 4e-5 |
| its hump's top and trough | 0.03 of the stretch, 0.1 % of the pressure | top 1927.38 Pa at 1.40 (eq. 2.14: 1927.32 at 1.401), trough 1349.42 at 3.08 (1349.36 at 3.089) |
| latex's index | Wood and Tilton's five rows exactly | exact |
| the few numbers against each simulated shape, every node | half a pixel | 0.17 px |
| a shape solved in the test against the stored one, 300 mL on a 1 cm mouth | half a pixel | 8.148 / 8.143 cm tall, 4.160 / 4.161 cm in radius |
| the drawn inside's volume against the gas's, 4 mouths, 1 to 3000 mL | 1 % | within 0.05 % (its volume stepped by 0.05 %) |
| the drawn rubber's own volume, taut, against 2 g at 0.92 g/cm3 (2.174 cm3) | 10 % | 2.142 to 2.190 cm3 |
| its top thins as it fills, 40 to 3000 mL; 3 L's against its rest | falls each step; 0.03 to 0.08 | 0.047 |
| SM1: 1 % more gas, its height, width and top's thickness | 2 % | 1.11 % (past the law's reach, drawn out), 1.19 % on the 2.4 cm mouth |
| at a person's pace: the fizz fills it frame by frame at 60 Hz from slack past its rest volume (the demo's flask, its 1.7 cm mouth); its box and its top's thickness a frame | 2 px; 2 % | 0.2 to 60 mL in 298 frames: 1.38 px, 0.20 % |

## The pressure-volume curve, for Chem

The simulated shell's pressure over the room's (`balloon::stored`, `PRESSURE_PA`), the palette's 2 g balloon on a 1 cm mouth
(on a 1.5 cm one within 5 % from 70 mL up). Not fed to the kernel.

| mL | 34 | 41 | 49 | 58 | 69 | 82 | 98 | 140 | 199 | 283 | 403 | 574 | 817 | 1163 | 1655 | 1975 | 2356 | 2811 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Pa | 558 | 1096 | 1453 | 1664 | 1771 | 1808 | 1800 | 1718 | 1603 | 1493 | 1401 | 1339 | 1313 | 1345 | 1481 | 1628 | 1889 | 2405 |

Its hump, 1.81 kPa at 82 mL, and its trough, 1.31 kPa near 0.8 L, are the source's thin sphere's scaled by the thickness
(Merritt and Weinhaus's 0.5 mm gave 1.93 and 1.35 kPa) and moved by the neck. Feeding it to the kernel makes a balloon's gas
1 to 2 % denser than the room's (declared until then: `balloon_rubber_at_one_atmosphere`).

## What the source gives and what it does not

- Merritt and Weinhaus's measured points are behind a paywall and were not read. The source test holds the solver to the
  published fit (Mangan and Destrade's curve at their constants), not to the balloon.
- Mangan and Destrade's text gives the Gent-Gent shear modulus as "5.8 kPa"; their constants give `2 (c1 + c2 / 3)` =
  57.9 kPa, ten times that. It does not matter here: the shape depends on `Jm` and `c2 / c1` alone, the pressure on the
  thickness times `c1`, which the fit fixes together (`H mu` some 29 N/m: 0.5 mm at 58 kPa, or 0.08 mm at latex's
  350 kPa). Chem's reading of a factor of 2 (a `1/2` in W) is not the paper's: its W has none (eq. 3.2), and eq. 2.14 is
  `P = delta W'(l) / l^2`.
- **The rest pair** (declared: `balloon_rest_pair`): the rest radius is Merritt and Weinhaus's, the mass the palette's
  2 g; no source found gives one real party balloon's rest size and mass together. They are not one balloon: by the fit at
  some 350 kPa, Merritt and Weinhaus's sphere would weigh some 0.34 g. `h0` is one runtime number
  (`rest_thickness_cm(wall_g)`, the item's own wall mass), so a later pair moves only the absorbance and the pressure.
  Context only: makers list 9-inch balloons at 1.2 to 1.6 g, 10-inch at 1.5 to 2.2 g, 12-inch at 2.1 to 3.2 g (AIHUA,
  Borun; no flat size); Bustos et al. 2016 measured walls 0.115 to 0.184 mm [@bustos2016latex].

## Open questions (for Stage 1430, with Chem)

- **A** (taken): Merritt and Weinhaus's 1.9173 cm rest sphere, `h0` 0.47 mm from the palette's 2 g. It matches Mangan and
  Destrade's assumed 0.5 mm and changes no palette, but disagrees with the fit at latex's ~350 kPa (0.08 mm, 0.34 g).
- **B**: their sphere with `h0 = H mu / mu_latex`, some 0.08 mm. It needs a cited latex modulus, and the optics' thickness
  would then not follow the item's `wall_g`.
- **C**: Bustos et al.'s pair, a 31 by 14 mm ellipsoid with walls of 0.115 to 0.184 mm (another rubber). Its rest volume,
  some 3.2 mL, puts 3000 mL at a stretch of 9.8, past the Gent-Gent limit of 5.31: it needs a capacity of some 100 mL,
  and records move.
- **D** (for 1430): a 2 g balloon is a 10-inch one, some 8 L before it bursts, so the palette's 3000 mL is itself low.
  1430 settles the rest pair with Chem before its burst by stretch.

**Known gap** (the renderer): a later branch's light (Stage 133: what a surface beyond the first turns back, its few per cent)
is read without its glass's absorption: the path in the glass is carried for a ray's own records and a beam's, not for its
later branch's (`bpass`, `nabs`). A balloon's inner reflections show untinted, a few per cent of its light. Ordinary glass
takes nothing in the visible, so only an absorbing wall (latex) shows it.

## Cost

**CPU**: a shape is made in 0.06 ms (its volume stepped by 0.05 %, kept; no paths' table, which took some 100 ms of a
vessel's making), its profile for the screen's box in 0.05 ms.

**GPU** (`make pass-times PLAY=data/plays/balloon.json WITH='LAB_BALLOON_BALL=1'`, three turns about, the governor off, each
pass ended and waited for; the fizz experiment's balloon on its flask at twice the fit; the ball the stage replaces as the
other version, through a knob kept out of the commits). A mark's passes summed, ms:

| mark | the shape | the ball | apart |
| --- | --- | --- | --- |
| empty (on the flask, slack) | 5.47 | 5.53 | -0.06, overlap |
| small (the fizz at 1x: a new shape every frame) | 19.01 | 17.00 | +2.0 |
| filling (600x) | 17.04 | 7.42 | +9.6 |
| full (still, some 0.6 L) | 7.45 | 7.07 | +0.38, overlap |

The plan's limit was 0.5 ms at 120 Hz. Still, the shape is within the turns' spread of the ball; while it changes, 2 to
10 ms more, in the full and apart passes over two to three times the pixels listed (11,932 against 4,531 filling): the
balloon's rectangle meets the flask's, so the two bend as one complex (`bends_in`, Stage 114), and a new shape every frame
has the flask traced again with it. (At 16 times the fit, the flask filling the screen: +25 ms.)

**The look** (the pictures): the traced rubber is drawn dark grey, with the bench's grid bent across it, and red speckle
where it meets the flask's mouth, not the latex's colour; the ball was red and clear. Both are explained under "A complex
of its own" below: the bent grid is the rubber's lens, and the grey a limit of the GPU's spectrum.

### Option 1 weighed: the rubber as a thin shell, unbent (Torch, 2026-12-25)

A ray through a slab of thickness `t` and index `n` leaves parallel to itself, moved sideways by
`d = t sin(theta) (1 - cos(theta) / sqrt(n^2 - sin^2(theta)))`, `theta` its incidence: 0.20 t at 30 degrees, 0.52 t at 60,
0.75 t at 75, 0.92 t at 85, t at grazing. The worst incidence the drawn shape has is at its outermost pixel, half a pixel
inside its silhouette: `cos(theta) = sqrt(1 - (1 - delta / R)^2)`, `delta` half a pixel. Latex's n_D 1.519; the layout's
11.75 px/cm a zoom (on a 1920 by 1080 window the screen's pixels are half the layout's: the flask's 14.5 cm is 85 px at 1x).

| balloon | t | R | 1x | 2x | 4x | 8x | 16x (the most, `VIEW_MOST`) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| slack, 30 mL | 0.44 mm | 1.9 cm | 0.35 mm, 0.41 px | 0.89 px | 1.87 px | 3.86 px | 0.42 mm, 7.88 px |
| 60 mL | 0.30 mm | 2.5 cm | 0.29 px | 0.62 px | 1.29 px | 2.65 px | 5.40 px |
| 300 mL | 0.09 mm | 4.2 cm | 0.09 px | 0.19 px | 0.40 px | 0.81 px | 1.64 px |
| 3 L | 0.022 mm | 8.9 cm | 0.02 px | 0.05 px | 0.10 px | 0.20 px | 0.40 px |

The shift passes a layout pixel from 2.2x (a slack balloon), 3.1x (60 mL) and 9.9x (300 mL); at 16x a slack balloon's
band past a pixel is 241 pixel rows wide (of its 360), a 300 mL one's 74. Where it is largest little comes through
(Fresnel's transmittance through both faces 0.45 at the outermost pixel at 1x, 0.07 at 16x), but over a wide band it is
not: **option 1 loses a visible shift of what is seen through a small balloon from about 2x up** (4.5x on a 1080p window).
Stopped again here, as Torch asked.

(Read again with (d) below: the table is one crossing's shift. A ray crosses the rubber twice, and the two shifts all but
cancel, so the unbent shell's loss is not that shift but the turn (d) finds.)

### Option (d) weighed: the parallel plate's shift at each crossing (Torch, 2026-12-25)

**The ratio.** The wall is 0.022 mm (3 L) to 0.47 mm (slack) against a radius of curvature of 19 mm (slack) to 89 mm (3 L):
`t / R` at most 0.5 / 19 = 0.026 (slack 0.023, 60 mL 0.012, 300 mL 0.0021, 3 L 0.00025).

**The shift cancels.** For a body of revolution seen across its axis the surface's normal at the far crossing is the near
one's mirrored in the screen's plane, so the far plate's shift is the near one's reversed: the net is the shift's change
over the shift itself, 0.0017 mm at `b/R` 0.6 and 0.020 mm at 0.95 (slack; one crossing's 0.11 and 0.31 mm).

**The error it allows is a turn, and it is not small.** The faces are concentric, not parallel: in the wall a ray goes
`t tan(theta_t)` sideways, over which the normal turns by that over `R`, so each crossing turns the ray by
`(t / R)(tan(theta) - tan(theta_t))` to first order, outward at both crossings, the two adding (a concentric meniscus is a
weak negative lens). The plate keeps the ray's direction and drops that turn, which the wall 37.5 cm behind the placed layer
(half a bench's 750 mm, Stage 319) turns into a shift. The exact tracer (a sphere's two concentric surfaces, four
refractions at n 1.519; first order 2(t/R)(tan - tan_t) beside it) on a slack balloon:

| `b / R` | 0.3 | 0.6 | 0.8 | 0.9 | 0.95 |
| --- | --- | --- | --- | --- | --- |
| turn, exact | 0.31 deg | 0.88 | 2.01 | 3.92 | 7.27 |
| turn, first order | 0.30 deg | 0.85 | 1.89 | 3.53 | 5.95 |

What the plate model then misses on the wall, by the half-rows of the balloon (pixel rows from its axis) past a layout
pixel, and the most:

| balloon (`t`, `R`) | 1x | 2x | 4x | 16x |
| --- | --- | --- | --- | --- |
| slack (0.44 mm, 1.9 cm) | 19 of 22, 76 px | 41 of 44, 245 px | 84 of 89, 365 px | 346 of 357, 2222 px |
| 60 mL (0.30 mm, 2.5 cm) | 22 of 29, 39 px | 50 of 58 | 108 of 117 | 456 of 470 |
| 300 mL (0.09 mm, 4.2 cm) | 13 of 49, 9 px | 44 of 98 | 130 of 197 | 712 of 789, 552 px |
| 3 L (0.022 mm, 8.9 cm) | 1 of 104, 1 px | 10 of 209 | 50 of 418 | 723 of 1673, 144 px |

So (d)'s premise does not hold: the ray's direction does change, by degrees near a small balloon's rim, and the test Torch
asked for (the drawn shift within a pixel of the truth's on a slack balloon at 16x) would fail on 346 of 357 half-rows,
and at 1x already on 19 of 22. The bent grid the traced shape showed ("Look") is this turn, not a fault. **Stopped here,
before building (d).** What would hold: the shell's turn drawn without a trace group (the backdrop read where the turned
ray meets the wall, from the local shape's two curvatures and the exact concentric-shell angles; first order is 10% short at
0.9, 1.5 px at 1x), what stands behind the balloon seen straight; or the traced shell kept, in a complex of its own where
it overlaps nothing that bends.

### A complex of its own (Torch, 2026-12-25)

**The lens.** The rubber is a concentric meniscus: its two faces curve together, `t` apart. A ray crossing it goes
`t tan(theta_t)` sideways in it, over which the normal turns by that over `R`, so it leaves turned outward by
`(t / R)(tan(theta) - tan(theta_t))`; it crosses twice, and the turns add. A weak negative lens strongest at the rim: on a
slack balloon (0.44 mm on 1.9 cm) the exact tracer turns a ray 3.9 degrees at 0.9 of the radius and 7.3 at 0.95, and the
bench's grid 37.5 cm behind is seen bent outward across it, as a real clear balloon shows. A 300 mL balloon (0.09 mm on
4.2 cm) turns rays a fifth as far; a 3 L one about a fiftieth.

**Its own complex.** A shaped balloon joins no other body's complex (`optics_compose`: a shaped body is skipped when
complexes are joined); it is traced by itself, and what its rays reach behind it they reach as any complex's do. Measured
as before (three turns, against the ball, ms a mark):

| mark | the shape, own complex | the ball | apart | where (shape less ball) |
| --- | --- | --- | --- | --- |
| empty | 5.57 | 5.43 | +0.14, overlap | |
| small (the fizz at 1x) | 17.94 | 17.01 | +0.93 | apart +1.45, corners +0.56, screen -0.11 |
| filling (600x) | 11.12 | 7.64 | +3.48 | apart +3.37, full +1.18, lean +0.27, screen -0.17 |
| full (still) | 7.12 | 7.13 | +0.01, overlap | |

Joined to the flask it cost +2.0 and +9.6 ms; by itself +0.9 and +3.5, still over the 0.5 ms limit while the balloon
changes. Where the time goes: the pixels listed for the full and apart passes, 8,470 against the ball's 4,530 filling
(45,686 jobs against 22,866): a new shape every frame retraces every pixel of the balloon (some 260 px across at 6.2x),
and its kept beams are of no use. Still it costs nothing more than the ball.

**The grey.** Not the tracer: the CPU's frames (four spectral nodes) and the truth give the latex's red at 60 mL (at the
balloon's middle, of the room's light behind: 0.05 at 450 nm, 0.07 at 550 and 0.85 at 650, in both). The GPU's default
limits (the user's of 2026-12-14, `LAB_NODES=1`) read a beam's surfaces at one spectral node. The rubber's absorption is in
its glass's absorption per cm, which the tracer folds into what the surfaces pass (Stage 46 had glass clear in the
visible, so a pass was all but flat across the spectrum), and one node makes it one number for every wavelength: grey.
With `LAB_NODES=4` the same play shows the balloon red-brown (`pass-times WITH='LAB_NODES=4'`; the full mark +5 ms,
every vessel's beams at four nodes). The fix is to read the rubber's absorption at each wavelength, as a liquid's is from
its chord: its path in the rubber carried with the beam (a new value in each record), or its absorbance as its layer's wall
(`l.wall`, read at each wavelength as the ball's was) from its local thickness and slant.

**The path carried** (Torch: the general mechanism). In the visible the tracers fold no glass's absorption into what its
surfaces pass; they carry the path in the glass (`Traced::glass`, per member `g_glass`; `BodyMet`, `RayMet::glass`, a beam's
`glass0`/`glass1` at its nodes, two vec4s more in its kept record: `KEPT_VECS` 71), and a ray's or a beam's reading takes
`exp(-alpha(nm) path)` of it at its own wavelength (`glass_kept`), as a liquid's absorption is read from its chord. In the
long-wave glass is all but opaque and its rays end in it: folded in as before. A later branch (Stage 133, a reflection's
few per cent) is read without its glass's absorption. With the GPU's default limits (`LAB_NODES=1`) the balloon is the
latex's red again (the pictures). What the extra value costs, the ball's version of the play (no balloon traced) against
the run before the change: empty +0.58, small +0.29, filling -0.39, full -0.39 ms, within two runs' spread.

**Held a quarter pixel.** A balloon's drawn shape (its box and what the optics traces) is held while no point of its
outline has moved by more than a quarter of the screen's pixel at the view (`Ui::Impl::balloon_shape`: its outside's radius
at 48 depths from its brim, and its top), so between re-traces the picture is within a quarter pixel of the shape it holds
(SM1). At a person's pace the fizz at 1x moves it 1.4 px a frame, held 3 of 298 frames; the drawn shape at most 1.5e-5 px
from the one it holds (`test_balloon.cpp`, limit 0.26 px).

| mark | shape, held | the ball | apart | where (shape less ball) |
| --- | --- | --- | --- | --- |
| empty | 5.43 | 6.01 | -0.58, overlap | |
| small (1x) | 17.69 | 17.30 | +0.39, overlap | apart +1.34, corners +0.54, screen -0.18 |
| filling (600x) | 10.69 | 7.25 | +3.44 | apart +3.31, full +0.99, lean +0.25, screen -0.22 |
| full (still) | 6.78 | 6.74 | +0.04, overlap | |

What re-draws them (Torch: find the input). On the CPU's frames over the balloon at 600x (the fizz bench, after 240 frames at
1x and 200 at 600x; the GPU's lean, idle, turn and rest rules on), each frame: nothing of the balloon's own scene (its
table's vec4s, its rows, its shape block) changes, nor any of its pixels' content keys (3,025 sampled), until its held
shape lets go; the scene's phase (bubbles) is not it (fixed, the same work). What was not held was its shape key (every
kept record not held said so, OPTICS_KEEP_HOOK 1): the gas shrinks there by 0.013 mL a frame (446 mL, dissolving), the
shape's volume steps by 0.05 % (0.22 mL), and the hold let go at almost every step. Its measure was wrong: the outline's
radius compared at one depth from the brim, which near the top, where the outline turns level, reads a top a hair lower
as the width of a chord. Now a point's distance to the other outline's nearest piece (`balloon_moved_cm`): at the test's
view it lets go about once in 40 frames (each time the box moves 0.03 px), and at a person's pace the fizz at 1x holds 55
of 298 frames, the drawn shape at most 0.12 px from the one it holds (limit 0.26).

That did not move the GPU's filling: 10.35 (10.26 to 11.28) against the ball's 7.18 (6.92 to 7.31), +3.17 ms; small
+0.52 (17.65 against 17.13), still +0.11, empty -0.02. The full pass still steps 8,471 pixels a frame (4,531 the ball's:
those are the scene's own, its fizzing flask's, not the ball's), apart +3.29 and full +1.05 ms. On the CPU the balloon's
pixels in a frozen scene settle (pixels stepped in full: 10,378, 5,122, 1,613, 530 at frames 20, 60, 100, 120); in the
live one, with no re-trace and no restart, they do not (9,897, 8,892, 8,041, 5,886), and a re-trace's restart takes some
120 frames of corrections to settle again. **Not found** what keeps them stepping while the scene runs; next to test: the
screen's squares they share with the flask, whose content changes every frame (a tile at rest is looked at again when its
squares change, Stage 550), and the frames' rays' budget shared with it.

**The cost, for the user's choice** (with the sign-off, as the glare's 2 ms was): against the ball, the fizz at 1x +0.52 ms,
the balloon still +0.11, filling at 600x +3.17 ms (`pass-times`, three turns, 6.2x). The shape's hold lets go about once in
40 frames while the gas shrinks at 600x (once a step before its measure was mended), 55 of 298 frames held while the fizz
fills it at 1x. Ruled out as the 600x driver: the balloon's own scene (table, rows, shape block), its pixels' content keys,
the bubbles' phase, and (since the mended hold) its re-traces. **Follow-up renderer stage**: what keeps a traced body's
pixels stepping in the full pass while the scene runs, first the screen's squares they share with the fizzing flask (a tile
at rest is looked at again when its squares change, Stage 550).

## The ghost at the jump: reshaped (Torch, 2026-12-26)

Torch, at the pictures: the small shot shows a smaller balloon inside the new one's outline, a jagged white arc and a dark
wedge at its neck; the ball's picture has none. Found:

- **Not two shapes, not the lens.** No carry was said in any frame of the fizz (the scene's carries read frame by frame), and
  the optics' box is the drawn one. The wedge is the stand's arm seen through the earlier balloon's rim (the wall 37.5 cm
  behind, turned by its lens), not the balloon's own image.
- **The turns.** At 600 times the balloon goes from some 19 px high to 125 in one frame (the demo's flask at 1x), and on to
  164 over some ten. A pixel it covered before keeps a record of its own whose rays moved (`record_waits` 2), so it waits
  its tile's turn (2 by 32 pixels, up to 8 frames apart: Stage 537) and shows the shape before; one it newly covers showed
  the wall, has no record, and is traced at once. So the new outline is drawn at once and the old balloon inside it, cut by
  the columns whose turn came (the arc's streaks). The ball bent no view: drawn at once, no ghost.

**The rule** (Torch's choice of two, 2026-12-26: Stage 583's fill rather than tracing them all at once, which would add to
the filling's cost; then Torch's, the same day: by how far behind each pixel is, not by the frame's step): a body that
bends the view, its size changed, as turned and of the same form, the view the same, has its rectangle kept over the last
8 scenes (`RESHAPE_KEPT` 9 with its own, `OpticsScene::outlines`), and the scene says, as a carry of no distance, marked
(the carry's `w` 1), the fewest scenes back its outline stood more than a pixel (`RESHAPED_PX`) from where it is (its
`y`). A pixel it bends last stepped that long ago or longer (`carry_behind`: the GPU by its stamp, the CPU's frames by the
frames it has waited) is behind, at whatever pace the body grows; one stepped since goes on as it is. A pixel behind is
marked as a pixel over another whose picture changed (`CARRIED_APART`, `carry_reshaped`), and takes those pixels' turns
(`urgent_stride`, `interleaved_turn`) and their fill (the GPU's resample pass's mode 4, the CPU's frames' `fill`) until it is
traced: the new shape, a pixel or two aside, where the old one showed. `carried_reshaped` (the per-pixel source) tells the
class at its turn. Both hosts; the CPU's frames with their carry (off by default, as every digest's).

| test (`test_balloon.cpp`, the pass's own frames, `lab::Tear`) | limit | before | after |
| --- | --- | --- | --- |
| the jump at 600 times: lagging pieces in any frame from it on, 24 frames; O50 | none (a `WARN`, known wrong); holds | 13,934 lagging (1,731 at the worst, the jump's first frame 149); O50 fails (32.8 %, frame 2) | by the frame's step: 2,500 (225 at the worst, the jump's frame 0); by how far behind each pixel is: 1,463 (149; frame 0: none); O50 holds |
| at a person's pace (1x), 60 frames of filling: O50; the most a frame jumps | holds; 5 % (a `WARN`, known wrong) | holds; 5.94 % | holds; 5.94 % (at 1x no pixel is behind: the history rule, below) |

Both limits were written before the numbers and are not met; neither is widened (Torch, 2026-12-26: kept as written).

**What is left, and why** (the torn places by `lab::tear_strip`, the CPU's frames' own counts):

- **At 1x nothing is behind.** The balloon grows 0.21 mL a frame there (8.13 to 8.34 mL at the pace test's worst frame,
  its box 0.54 px taller), and every pixel of it is stepped every frame: the carry marks none (`OpticsFrames::carried` 0),
  so the 5.94 % (24 of the 404 places a move changed, the pace test's 8th frame) is the same with the rule as without. The
  places are on the bench's grid seen through the lens and along the row on the flask's mouth. They are stepped each frame
  and still trail: **the drift rule** (Stage 316, 1241) keeps half a pixel's history where its rays moved and its estimate
  by under a quarter (`halved`), so what a pixel shows is part of where the grid stood a frame and more before, and catches
  up when its drift passes `DRIFT_MOST` (a jump). The growth is real; what jumps is the shown picture beyond the truth's
  own change, so it is the history, not the growth.
- **At the jump** lagging 43 to 149 a frame in the fast frames, where every pixel is behind and marked: first taken for the
  same rule, but a pixel behind starting its history again changed nothing (below). What is left there is likely the
  fill's own: a pixel shows a neighbour's picture a pixel or two aside, which `lab::Tear` finds nearer an earlier frame's
  truth (Stage 583 found the fill off by as much as a pixel that waits).

Both go with the history a reshaped body's pixel keeps when it is traced again, which is the renderer's rule for every
body (its digests are records): not changed here (Torch: method-level; found, documented, moved on).

Tried once (Torch): a pixel behind starts its history again when traced (its drift set past `DRIFT_MOST` as it is marked),
which touches no body but one reshaped. Test 1 read 1,463 lagging again, the same to the place, so the jump's residue is
not the history it keeps; reverted. Test 1's limit is a `WARN`, known wrong, as test 2's.

## A body's own size, not its motion (the gate, 2026-12-26)

The gate on the merged tip failed tear.3 (`a bottle carried across the bench ...`): 2920 pixels carried at rest against
none. A fault of the reshaped rule, not the ghost's: the bottle, lifted before it is carried across, grows on the screen
as it rises (45.0 by 92.1 px to 50.3 by 103.0 over 13 frames, its proportions the same), its edges moved more than a pixel
and its size differed, so it was taken as reshaped. Not its translation (the rule by size alone read 5,360); by its
proportions alone tear.3 held but the balloon at the jump, growing nearly in proportion, read 8,779 lagging and failed O50.
The rule now asks the body's own size, its made vessel's height and width (cm), to differ as well: a bottle's never does.
tear.3 reads 0; the balloon's readings are as they were (1,463 lagging at the jump; 5.94 % at 1x).

## The fill's neighbour (the user, 2026-12-26, q1628)

The user: fix the jump's lag here, the limit 0. Of the 1,463 lagging places, read pixel by pixel (the CPU's frames, each
lagging place's state that frame): in the fast frames all but some ten a frame were filled (Stage 583) and their sources
were none of them behind: every one was traced that frame. The fill's fault is not a stale source but its distance: a
neighbour a pixel or two aside shows its own place's truth, and through a lens that grows by a pixel or two a frame that
is what stood at the filled place a frame before. So a pixel behind its reshaped body is now traced at once (its stride
1), not in turns and filled: 610 lagging (51 at the worst), O50 holds; tear.3 none at rest; test 2 5.94 % as before.
What is left are pixels traced that frame whose fresh estimate stands nearer an earlier truth: a history started again
when traced changed none of them (610 with and without), so it is not the history rule; not found further. The cost: at
the jump every pixel of the balloon is traced for some ten frames (some 12,000 to 18,000 of the CPU sample's a frame);
not measured on the GPU here (the user's game was open: nothing on this Mac's GPU).

## Open, for a later attempt

- **The jump's last 610 lagging places** (test 1, its limit 0: a `WARN` until fixed; the user, q1628: fixed in this stage).
  Read pixel by pixel on the CPU's frames (2026-12-26; diagnostics env-gated, not kept), 110 lagging places of the first
  frames after the jump sampled with their state that frame. Every one was marked behind its reshaped body and stepped in
  full that frame: none waited its turn, idled, rested, was found done, was filled, or took the lean pass's step; its beam
  was not held (its record's rays moved, traced again). Yet what it shows after the step is what it showed before, to the
  third place (0.827 0.558 0.499 at four pixels some 25 px apart, the truth now 0.79 0.48 0.41, the truth before 0.83 0.57
  0.53), while a fresh pass of 5 by 5 pixels on the same scene comes to the truth in 12 frames. Ruled out by probes, each
  610 or 611 unchanged: the history kept (a behind pixel keeps nothing when traced); the per-pixel kept record (cleared
  for a behind pixel as it is marked). Not the fill, the turns, idling, resting or the lean pass (none applied to them).
  Not checked: where in the full step the estimate is read that stays the shape before (the relays; a part of the step
  that reads the state's own estimate and not the rays); Torch's lead, a stale copy of the shape read by the trace, is
  not ruled out for the pass's per-frame data either, though the scene and the truth's are one object. After merging
  main (Stage 779 moved the speed to the clock's menu, which the test now reaches as a person does) the readings are
  110,177 places changed and 611 lagging (44 at the worst). Test 2 on the merged tree reads 8.97 % (5.94 % before the
  merge; its frames are main's screen now, not looked into); tear.3 none carried at rest.

- **The history rule's lag on a reshaping body and on what is seen through a lens.** Measured (the CPU's frames, `lab::Tear`,
  the demo's flask at 1x): at 1x no pixel of the filling balloon is behind, every one is stepped each frame, and 24 of the
  404 places a growth of 0.21 mL (0.54 px) changed jump in the worst frame (5.94 %, the limit 5 %: `WARN`, known wrong), all
  on the bench's grid seen through the lens and on the row along the flask's mouth. The cause is `halved` in the step's
  drift rule (Stages 316, 1241): a pixel whose rays moved and whose estimate moved by under a quarter (settled) or a
  hundredth (young) keeps half its history, so what it shows trails a moving lens image and then catches up. Built and
  ruled out here: by the frame's step (2,500 lagging at the jump), by how far behind each pixel is (1,463), the rule held
  over 8 scenes for every pixel (2,350, and jumps up to 323 a frame where the fill's pixels are traced in turns); none
  costs the GPU beyond the fill (the filling mark +3.59 ms against the ball, +3.17 before); nor did a pixel behind
  starting its history again move the jump's count (1,463). Test 1's residue at the jump is open too: likely the fill's
  neighbour a pixel or two aside, which only tracing every pixel behind at once would remove (Torch's option 1, its cost
  on the filling mark). The likely fix for the 1x lag: a pixel whose
  rays moved because its own body's outline moved (not an index's slight move) starts its history again rather than
  halving it, as a pixel behind does here; its cost is a young pixel's noise for some frames. It would move the CPU's frames'
  digests of every play with a body that changes size or a lens image that moves (`pass_digest`, `make pass-ab`), the
  carry records (`bench/carry/`) and the screenshots, so it is a stage of its own, with the user's look.
- **The neck's speckle** (the small shot, the 600x jump): the pixels along the flask's mouth look through the balloon's
  sleeve and the flask's lip, and where the lip is the nearer body that bends the view they are no pixel of the reshaped
  body: not marked, they wait their tiles; where they are marked, the fill finds no neighbour traced that frame through the
  same bodies (the key's content part differs pixel to pixel at the lip) and keeps its own. The strips show them lagging
  and off along that row at 1x too. Not fixed: the fill's neighbour rule is Stage 583's.
- **The faint level stripes while filling** (`after_behind/balloon-filling-1.png`, `-2`): horizontal, some 5 screen pixels
  apart, absent at rest (`balloon-full.png`); not the tiles (2 by 32, columns) nor the interleaved turns (diagonal). Some
  100 across the balloon's height, near the 96 frusta its shape is solved on: the likely cause is the revolved profile's
  joints (its normal turns at each), which a young pixel's estimate shows and a settled one's average hides. Not found
  within the time given; the next step is a truth (`optics_pixel`) of a filling frame against a settled one.

## Pictures

`~/Library/Caches/chem-game-v2/evidence/stage-1429/`: `before_ball/` (the ball, through the knob kept out of the commits),
`after_shape/` (the reshaped rule by the frame's step), `after_behind/` (the final rule, by how far behind each pixel is: the
renderer as it lands), `ghost/` (the ghost, before either), the fizz experiment on its flask at 6.2x, at the play's shots
(`pass-times`). Of `after_behind/`: the small shot one balloon, no smaller one inside, its neck speckled; filling, the faint
level stripes (Open); full, smooth. Of the earlier sets:

- **empty** (slack on the mouth): the shape is a thin red cap on the flask's lip, the latex's tint where the rubber is
  thick; no grid seen through it at that size.
- **small** (the shot as 600x begins, some frames into the jump): one balloon, its grid bent outward, its rim darker; no
  smaller balloon inside it (the ghost, kept in `ghost/` as it was before the rule); a speckled band at its neck where
  pixels filled from a neighbour wait their turns.
- **filling** (some 450 mL, 600x): salmon red, paler than the small balloon's as its rubber is thinner, the grid's cells
  bent outward and shrunk at the rim (the meniscus lens), the rim a thin darker ring; faint level stripes across it, the
  rows of a growth under a pixel a frame catching up in their tiles.
- **full** (still): as filling, held; against the ball's flat disc with its uniform tint and dark painted rim, the shape
  shows the grid through it bent, and its rim darkens by the path, not by a drawn ring.

Costs again on main's merge (`make pass-times PLAY=data/plays/balloon.json WITH='LAB_BALLOON_BALL=1'`, 3 turns, the shape
against the ball, a mark's passes summed): empty +0.13 ms, small (the fizz at 1x) -1.05 (overlapping), filling at 600x
+3.59 (12.00 against 8.41; before the rule +3.17, 10.35 against 7.18, on the older main), full (still) +0.21.

## Records

No record is moved by this stage but the pictures a balloon is in (the fizz experiment's screenshots and walks, made on
main after the land); `KEPT_VECS` 69 to 71 is a record's layout, not what it shows (the gate holds the digests).
