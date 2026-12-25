# Stage 1332: the eye's glare

Stage 1275 built a reference of the eye's glare (CIE 135/1999's total glare equation as Gaussians on a pyramid,
`lab::optics_glare_veil`), held within a tenth of the equation, and left it undrawn (`data/simplifications.json`
`display_glare`). This stage draws it on the GPU: one rule for any light past the display's white (a flame, a lamp, a
glint), none where nothing is past it.

## 1. Limits (written before any of the pass's numbers were read)

- **The pass against the reference**: the veil the pass draws (its own text, compiled as C++, `lab::optics_glare_drawn`)
  within a tenth of the reference's at 0.1 to 2 degrees from a light past the display's white: a 3 x 3 light of 300
  display whites at the zoomed view's pixel (0.04 degrees) and at the bench's first view's (0.195, from a pixel out);
  and beside a salt's flame at 1 % of the room's lights, at 0.1, 0.3 and 0.6 degrees (`test_glare_drawn.cpp`).
- **On the GPU**: the veil the GPU draws, read back, within a tenth of the reference's made from the GPU's own light
  past the white, at the same angles beside the flame (`tools/glare_check.py`, a play on this Mac's GPU).
- **Nothing past white, nothing changed**: the lit bench (its walls, its glass, the plain flame) shown to the byte as
  before: on the CPU (`test_glare_drawn.cpp`) and on the GPU (the play's lit mark: the picture with the glare and
  without it the same bytes).
- **Smooth (SM1)**: the lights dragged at a person's pace (2 px a frame) over a lit sodium flame, frame by frame: the
  veil 0.3 degrees beside it moves by less than a quarter (in its logarithm) a frame.
- **Cost**: the frame's milliseconds with and without the glare on this Mac's GPU, at 1x and at the bench's heaviest
  experiment; past about 1 ms at 120 Hz, said before it lands.

## 2. Design

- **One rule, any light**: each pixel's own light at the exposure it is shown at, past its brightest channel's 1 (the
  colour scaled to 1 is what the passes show; the rest is its excess). Written by the meter's pass at rest, from what
  it reads (the wall's none); while the view moves, by the glare's own first step from the anchor's state where the
  resample carries it from; after a panel opens or closes, by that step over the whole screen.
- **A pyramid fitted to the reference**: each level half the one under it, taken by 1, 3, 3 and 1 eighths each way (the
  bilinear taking up's reverse); each level blurred across and down by a Gaussian of 1.2 of its pixels (the finest by
  one of 0.5 too) and taken up again bilinearly, the levels' weights fitted by least squares to Stage 1275's sum of
  Gaussians (`lab::optics_glare_fit`). Levels to the screen's diagonal or 30 degrees, the nearer (9 at 1x). Kept in a
  storage buffer as half floats.
- **Composite**: a pixel's light (its excess restored where it is past white, else what the passes showed, decoded)
  plus its veil, through the display's rules; where the veil is none, the passes' bytes.
- **Nothing past white**: the meter raises a flag; a one-invocation step writes each level's groups, none if no flag;
  the steps are dispatched indirectly from them, and the picture is copied as the passes showed it.
- The CPU runs the same text in the host's order (`lab::optics_glare_drawn`, `optics_glare_shown`).

A first build took each level as the mean of the two by two under it. A light's place inside a coarse pixel was then
lost: the small light's veil at 2 degrees was half the reference's at one alignment (a pure-Python model of the chain,
over every alignment, before the C++ was changed), and the test failed at 0.04 degrees a pixel (+12 % at 0.5 degrees,
+15 % at 2). The 1, 3, 3, 1 taking keeps the place: the model's worst over every alignment fell to 5.7 %.

## 3. Results (limits of §1, unchanged)

| Check | Limit | Reading |
|---|---|---|
| small light, 0.04 deg/px, 0.1 / 0.2 / 0.5 / 1 / 2 deg | a tenth | 4.93/5.07, 1.610/1.512, 0.1284/0.1305, 0.02340/0.02369, 0.003596/0.003919 (worst −8.2 %) |
| small light, 0.195 deg/px, 0.5 / 1 / 2 deg | a tenth | 1.364/1.391, 0.4271/0.4073, 0.07765/0.07617 (worst +4.9 %) |
| barium at 1 %, 0.1 / 0.3 / 0.6 deg left | a tenth | 3.295/3.319, 1.638/1.646, 0.8516/0.8656 |
| lit bench, burner out: same to the byte (CPU) | exact | brightest 0.730; veil 0; every byte the same |
| plain flame lit (measured, no limit) | — | brightest channel 1.476 display whites (its inner cone): veil at most 0.136; 656 of 76,800 pixels move, by 7 codes at most |
| SM1: the lights dragged over a lit sodium flame | under 0.25 a frame (log) | 0.042; the veil 0.3 deg out 0.106 lit, 0.922 at 1 % |
| GPU (`make glare-check`), sodium at 1 %, 0.0488 deg/px | a tenth | worst 0.43 %; under `salt` (lit) 0.45 %; the plain flame 5.7 % (a veil of 0.01 whites) |
| GPU, barium at 1 % (`green`: a light whose red is none) | a tenth | worst 0.57 % over 5 probes |
| GPU, lit bench with the burner out | 0 pixels apart | 0 of every probe (7) |

The plain flame lit is past the display's white (its inner cone, 1.48 whites), which the first identity test assumed it
was not: the test now holds the bench with its burner out to the byte, and the plain flame's small veil is measured.

The GPU's evidence shots found barium at 1 % drawn with no glare at all. The meter set its "something is past white"
flag from the red channel only, and barium's green has no red over white. The flag now looks at every channel, and
`make glare-check` holds barium at 1 % too (its `green` mark).

## 4. Cost (this Mac's GPU, M3 Pro; no game window open: `make pass-cost`'s windowed run, vsync off, `--audio-driver Dummy`, slots gpu)

The frame's milliseconds (the median a frame; `LAB_GLARE=0` the same build without the glare):

| Play, mark | Without | With | |
|---|---|---|---|
| `cost.json` (the heaviest experiment's marks: settled, carry, pour, rest, stir, fast) | 1.86, 3.40, 5.63, 5.67, 3.69, 3.67 | 2.07, 3.59, 5.76, 5.85, 3.85, 3.85 | +0.13 to +0.21: nothing past white (the indirect steps have no groups; a copy) |
| `glare.json` (the view at about 2x), the lit bench, burner out | 1.68 | 1.90 | +0.22 |
| the plain flame lit | 2.49 | 4.51 | +2.0 |
| a sodium flame lit | 2.58 | 4.49 | +1.9 |
| the sodium flame at 1 % | 4.29 | 6.04 | +1.75 |

With a light past the white the glare costs about 2 ms a frame, a quarter of a 120 Hz frame (8.3 ms): **more than the
brief's 1 ms; said before it lands** (a setting may be wanted). Its own time, each step waited for (`LAB_PASS_TIMES=1`):
0.4 to 0.6 ms with nothing past white, 2.6 ms median with a flame (9 levels, some 30 dispatches with their barriers;
the finest level's blur and the composite most of it). Without a light past the white it costs about 0.2 ms.

## 5. Do real flames have such crisp edges? (the user's question at the look)

The evidence is in `~/Library/Caches/chem-game-v2/evidence/stage-1332/` (cited photographs in `photos/`, with
`ATTRIBUTION.md`). `gpu-dim.png` and `gpu-lit.png` show the GPU's own shots, the 8 flames by position (the 1st is the
plain flame), with the glare off over the glare on, beside four photographs. `gpu-edges.png` shows the flames' left
edges at 6x (lit off, lit on, 1 % off, 1 % on).

Three causes could soften the edge. Each is measured here at the bench's view (2x, 2.87 px a mm, about 0.5 m away):

- **(a) The flame's own light profile.**
  - In the game, a salt flame's light falls 1.45 decades a mm at its side: 90 % to 10 % in 1.7 mm, about 5 px. The
    plain flame and potassium fall 0.38 decades a mm.
  - Photographs: Skyr's Na and Li (CC BY 4.0). Their EXIF: Canon EOS 6D, 50 mm, f/3.2, 1/50 s, ISO 200; 6.58 µm
    pixels; each file a 1097 x 1755 crop.
    - Measured on linear luminance (sRGB decoded, background taken off), as the log10's slope where the light
      stands between 3 % and 60 % of the row's peak. Any pixel with a channel at 250 or more is left out.
    - Sodium, beside the rod (rows 650-900): 0.087 decades a px (0.080 to 0.107 with the low end at 3, 10 or 20 %).
      Its upper half: 0.067. Lithium's red: 0.058 to 0.085.
    - Scale: the burner's mesh head is 263 px and the rod about 18 px. A head of 22 to 44 mm and a rod of 1.5 to
      3 mm give 6 to 12 px a mm. The EXIF has no distance, so this is the main uncertainty.
    - So the flame's own fall is **0.5 to 1.3 decades a mm, about 0.8 at 9 px a mm**.
  - What the camera could add, with numbers:
    - **Focus and depth of field.** The rod in the flame's plane shows the camera's own spread: its edge rises
      1.9 decades in about 5 px, at least 0.4 decades a px, which is five times the flame's. Taken off in
      quadrature, it changes the flame's 0.087 by 2 %. An exponential fall keeps its rate under any blur; only
      its shoulder rounds.
    - **A flame 1 to 2 cm thick.** A side edge is seen where the line of sight is tangent to the flame, at the
      axis's own depth, which is in focus. Light from ±10 mm off that plane blurs by A·Δ/u: 15.6 mm × 10 mm over
      0.8 to 1.3 m is 0.12 to 0.2 mm, 1 to 2 px. This is part of the rod's spread above.
    - **Exposure against flicker.** 20 ms is a quarter of a 12 Hz period. Beside the rod the fall is 0.087; in the
      upper half it is 0.067. If the lower part is still, flicker spreads the upper edge by about 1 mm (in
      quadrature), as estimated in (b).
    - **Saturation and bloom.** Clipped pixels are left out of the fit. The 6D's CMOS has anti-blooming, and no
      column streaks show. Lens veiling glare from the clipped core would flatten the lowest points; the fit from
      10 % rather than 3 % is steeper by a fifth (0.107), so veiling glare could account for at most that much.
    - **The tone curve.** Canon's picture style is not exactly sRGB's curve. That puts about ±20 % on the slope.
  - So the camera accounts for at most about a quarter of what is measured. The flame's own fall is about
    0.8 decades a mm (0.5 to 1.3). That is 1.1 to 3 times softer than the game's 1.45, not 5 times.
  - My first figure, 0.3, came from 10-90 % widths on gamma-encoded, clipped profiles. Those widths are not a
    fall rate, and the figure was wrong.
- **(b) Flicker averaged over the eye's time.**
  - A laminar burner flame flickers at 10 to 15 Hz: f ≈ 1.5/√D (Cetegen & Ahmed 1993); 11.7 Hz measured (Shepherd,
    Cheng & Day, LBNL-59249); about 10 Hz (Durox et al. 1995).
  - The tip moves by about ±10 % of the flame's height, about 2 mm peak to peak on a 20 mm cone. The base and sides
    move far less; no measurement was found for them.
  - The eye sums light over 20 to 30 ms in daylight (Bloch's law; Webvision; Gorea 2015), and up to 0.1 s in the dark.
    That smears the edge by at most about 1.6 mm at the tip (about 2 mm with 0.1 s) and almost nothing lower down.
  - So (b) is small and only at the tip. It is not proposed as its own stage.
- **(c) Glare** (CIE 135, this stage).
  - At 1 % of the room's lights, a halo of 3.3, 1.6 and 0.85 display whites stands 0.1, 0.3 and 0.6 degrees out
    (0.9, 2.6 and 5.2 mm). That is a wide halo, but the flame's boundary itself stays crisp.
  - Lit, the halo at 0.3 degrees is only 0.1 white.
  - This matches the user's view: the glare adds a halo, not a soft edge.

The flame's own profile (a) is the larger part. 1293 declared a fall of about 1 decade a mm for want of a measured
profile, and that declaration sits inside the measured 0.5 to 1.3. Reviving 1293's law with the measured 0.8 decades a
mm (with its range as the limit) would soften the salt flames' sides by about 1.8 times: at the bench's 2.87 px a mm,
a decade would take 3.6 px instead of 2. That is a real but modest change. The halo the user sees in a dim room is
this stage's glare (c). (b) would only add 1 to 2 mm at the tip.

## 6. The glare's cost: a setting for the user

With a light past the white the glare costs about 2 ms a frame (§4): a quarter of a 120 Hz frame. With nothing past
white it costs about 0.2 ms. Two choices for the user:

- **On by default**, with a setting to turn it off. Every room shows the halo: lit, a sodium flame's is 0.1 white at
  0.3 degrees, faint but visible against the bench (`gpu-edges.png`, the 2nd band).
- **Only in a dim room** (the lights at 10 % or less, say). This saves the 2 ms where the glare shows least. A lit
  flame would have no halo.

The 2 ms comes from the finest level's blur and the composite. Halving the finest level would cut most of it, but
that is not tried here.
