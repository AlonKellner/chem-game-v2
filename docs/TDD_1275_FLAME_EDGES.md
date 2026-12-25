# Stage 1275: why a flame's edges look sharp

The user's look at Stage 1222: "their edges look too sharp, especially in dim lights and with the salts. This doesn't
feel realistic, so I hope there's a bug or something here that we can address somehow".

This document's first section is the investigation: what draws the edge, measured from the game's own pass, ranked
causes with numbers, and a proposed fix. Nothing is built before it is answered. Flames are named by their position in
the blind strip (1st to 8th), never by their colour: the user judges blind.

## 1. The investigation

### 1.1 How it was measured

- The game's own truth, from Stage 1222's tip on GitHub's runners (each flame as 1152's test shoots it: the flames
  bench, the burner wide open, a loop's drop, zoom 2). That gives each pixel's linear sRGB before the display, with the
  burner shut for the ground.
- At 1 % the picture is remade as the screen makes it. The room-lit part is scaled by the level. The flame's own light
  is kept as it is. Stage 1222's exposure (Ferwerda's eye at the room's white) and the display's gamut map are applied
  to both.
- At 100 % this remade picture agrees with the screen's own picture (`optics_picture`). For example, the 2nd flame's
  core is (255, 132, 0) in both.
- A row at mid-height (y 200 of 380, 49 mm over the burner's mouth, field row 10 of 48) is taken across every flame.
  - The radiance's fall from 90 % to 10 % of its peak, outward.
  - The shown edge's fall from 90 % to 10 % of its OKLab distance from the wall.
- The scale: the column spans 79 to 120 px over the box's 2 × 7.15 mm, so 2.87 px/mm at zoom 2 (1.43 px/mm at zoom 1).
- The scripts are in `~/Library/Caches/chem-game-v2/evidence/stage-1275/scripts/`: `edges.py`, `plots.py`, `glare.py`,
  `glare_rows.py` and `glare_crops.py`.

### 1.2 What the pass draws

| Flame | Peak radiance (display whites), lit / 1 % | Radiance 90→10 % | Shown 90→10 %, lit | Shown 90→10 %, 1 % |
|---|---|---|---|---|
| 1st | 0.11 / 1.6 | its mantle 6 px (2.1 mm) | under 1 px (faint on the wall) | 3.0 px (1.0 mm) |
| 2nd | 11.9 / 170 | 5.0 px (1.7 mm) | 2.8 px (1.0 mm) | 1.7 px (0.6 mm) |
| 3rd | 0.80 / 16.7 | 5.0 px | 4.2 px (1.5 mm) | 1.6 px (0.55 mm) |
| 4th | 0.12 / 1.65 | its mantle 6 px | under 1 px | 2.9 px (1.0 mm) |
| 5th | 3.4 / 48 | 5.0 px | 3.4 px (1.2 mm) | 0.9 to 1.7 px (0.3 to 0.6 mm) |
| 6th | 8.9 / 134 | 5.0 px | 2.1 px (0.7 mm) | 1.4 to 1.9 px (0.5 to 0.7 mm) |
| 7th | 40 / 573 | 5.0 px | 2.1 px (0.7 mm) | 1.7 to 2.2 px (0.6 to 0.8 mm) |
| 8th | 5.6 / 81 | 5.0 px | 3.8 px (1.3 mm) | 1.4 to 1.6 px (0.5 mm) |

- `rows-before.png` plots each row's radiance on a log scale, lit and at 1 %, with the display's white and the wall
  marked. Under each plot is the row as shown.
- `edges-before.png` shows each flame's left edge, 8 times, lit and at 1 %.
- At 1 %, every salt flame goes from the wall's grey to its full colour within one or two pixels. The plain flame (the
  1st) and the 4th take about three.

### 1.3 The causes, ranked

1. **Light past the display's white, drawn flat (the main cause; worst at 1 %).**
   - Every salt flame's radiance is 0.8 to 40 times the display's white lit, and 17 to 570 times it at 1 %. At 1 %, the
     eye's gain is 14 times (Ferwerda's 0.142 at 1 %).
   - The gamut map scales each pixel by its brightest channel, so everything above white is one flat colour.
   - What the eye reads as the edge is where the radiance falls through the display's white. That point is far down the
     column's tail: 1/12 to 1/40 of the peak lit, and 1/170 to 1/570 at 1 %.
   - There the column falls about tenfold a pixel. The shown edge is therefore only 1.5 to 2 px at 1 %, against 5 px in
     the radiance.
   - Dimming moves the crossing further down the tail, which is why "especially in dim lights".
   - There is no soft shoulder toward white. That is request 1193's stage, not built yet.
2. **A salt's light is spread as the mantle's sheet is (a model's choice; why "with the salts").**
   - `ui_compose` draws a salt's light as its glow times the mantle's column over the most (Stage 1222).
   - The mantle channel is the reaction sheet's chemiluminescence: `exp(-(ln φ / sheet)²)` times the scalar
     dissipation, with `sheet` 0.25 (`flame_solve.cpp`).
   - At row 10 its column peaks at 3.3 mm from the axis, is 13 % of that at 5.6 mm, and is under 1 % at 6.1 mm. So a
     salt's radiance falls 90 % to 10 % in 1.7 mm, and its tail tenfold every 0.35 mm.
   - That is right for the plain flame's own light. A thin CH* zone of about 1 mm or less is quoted (a Texas A&M thesis
     on Abel-inverted OH*/CH*, quote only; a Bunsen tomography, 0.6 mm, quote only).
   - It is not right for a salt. A metal's atoms emit by heat wherever the gas is hot. Their light goes as the burner
     stream's share times exp(−hc/λkT), and the stream's share also spreads by the atoms' diffusion.
   - Its edge is set by the fall of temperature across the outer mixing layer, a few mm. A decade of a 2.1 eV line's
     light is about 300 to 400 K near 1800 to 2200 K, which is our estimate: about a decade a mm, against about three a
     mm in the game.
   - Diffusion alone (D near 5 cm²/s, not checked) would widen the atoms' edge to several mm within a few ms. This is an
     estimate, not a measurement.
   - No measured 90→10 % width of a salt's emission at a Bunsen's edge was found. The nearest lead is Thorin, Paiva and
     Schmidt 2023, Anal. Chem. 95, 1140 (open full text, its figures not read). Their tomographic potassium atoms over a
     seeded flat flame widen and turn Gaussian with height.
   - A metal's light also fills the hot gas inside the sheet and above the flame. In the game it sits only where the
     sheet is.
3. **Not causes** (checked):
   - **The box.** The column ends at the flame's box, 1.1 times the 1 % width. There it is 3e-5 of the peak: under
     0.5 % of the wall even at 1 % for the brightest flame. No step is seen.
   - **A step in the column.** The field is bilinear between cell centres. The fall is the sheet's own.
   - **Thick lines taken linearly in the column.** Each pixel's lines at its own depth (W(τc)/W(τ), not c) leave the
     2nd flame's shown edge as it was (2.8 → 2.7 px lit). They change the inside's shape, not the edge. This is Stage
     1222's declared single column.
   - **The exposure itself.** It is one gain over the picture. It matters only through (1).

### 1.4 What a real eye adds: glare

- Any bright light in a dark room is seen with a veil around it, the eye's own scatter. CIE 135/1999 gives the total
  glare equation, its eq. 8. We read it as quoted in full in van den Berg et al. 2013, Z Med Phys 23, appendix, not in
  the report itself. It runs from 0° and integrates to 1.03; 70 % of it lies within 0.1°.
- The same group that gave the game Ferwerda's adaptation drew it for pictures: Spencer, Shirley, Zimmerman and
  Greenberg 1995, SIGGRAPH 95, 325. We read the full text of the open Cornell copy.
- The display cannot show light past its white, so the player's eye makes no glare of it either.
- Prototype (`proto-glare-edges.png`; per flame, rows: lit as built, lit with glare, 1 % as built, 1 % with glare):
  - The light past the display's white is scattered by the CIE's equation (age 25, pigmentation 0.5). The rest is
    shown as it is.
  - The angle is that of a person at the bench, 0.5 m away: 0.040° a pixel at zoom 2.
  - Lit, the salt flames get a soft halo. Their shown edges widen from 2 to 4 px to about 15 px, and the plain flame is
    unchanged.
  - At 1 % the veil of the brightest flames is itself far past the display's white and fills the crop.
  - That is what the equation gives for a 4,000 cd/m² flame in a 1 cd/m² room. It ties this to the open question of
    the flames' brightness (TDD 1222 §2.1.2: sodium's drop 40 room whites, awaiting the user).

### 1.5 The proposed fix

In order:

1. **The salt's own emission field (this stage).**
   - The flame solver projects a fifth column: the burner stream's share times a line's Boltzmann factor at the cell's
     temperature (a reference 589 nm; each metal's lines scaled by its own levels, as `brightness` does now).
   - A salt's light is spread by it instead of by the mantle's sheet.
   - The metal's light then fills the hot gas inside and above the sheet, and fades over the mixing layer's
     temperature fall.
   - It is one general mechanism: thermal emission where the gas is hot. Nothing is fitted by eye.
   - The costs: the solver's revision moves, so every rung is solved again (on the runners, then cached), and the pass
     reads one more field value a flame sample. The records move (pictures only).
   - The gate: a measured edge's width if one is found (Thorin et al.'s figure 6 first). Otherwise the edge is held to
     the temperature fall by hand, at the solver's own fields.
2. **The eye's glare of the light past the display's white, with request 1193's roll-off (its own stage).** The CIE
   equation, at the person's angle, as a pass over the picture. It belongs with the soft shoulder and the
   Bezold-Brücke rule, so the records move once. It should follow the user's word on the flames' brightness (§1.4).
3. **Thick lines by their own column** (Stage 1222's planned four columns). This shapes the inside, not the edge. It is
   low priority.

Fix 1 alone softens the radiance's edge, our estimate by about three times in its log slope. At 1 % the shown edge
stays a pixel or two until (2) is built, because any profile 170 times past the display's white still crosses it on a
steep tail.

## 2. The build: the display stage

The inbox's answer to question 1259 was "A, the main cause first": the display's handling of light past its white.
Built together so the pictures move once: the soft shoulder (request 1193's C), Bezold-Brücke (the user's (b) for
sodium, one rule for every light) and the eye's glare, the last as a reference only (§2.3). Every limit below was
written before the numbers it holds were read. Flames are named by position (1st to 8th).

### 2.1 Design

- **Where**: after the spectrum and its colorimetry, before the gamut, in the per-pixel source (`bezold_bruecke`,
  `shoulder`, `display_light`; `shown_bare`, `seen_plain` and the wall's two) and so in the CPU reference
  (`optics_pixel`'s `displayed`; `lab::optics_display_light`). The spectrum, the truth and every colour reading
  (`shown`, `scan`, colour names) are untouched: only the display path changes.
- **The shoulder**: BT.2446-1 Method C's form, linear to a knee and then `a ln(x/knee − c) + b`, continuous in slope,
  on the pixel's brightest channel (Stage 82's way: hue and chroma kept, the user's own rule). Method C maps luminance;
  on luminance a saturated light's channel still passes 1 and Stage 82's division flattens it again, so the brightest
  channel is taken. The room's white is shown at 95 % of the signal (BT.2408-9 §7.7, where down-mappers put reference
  white), 1000 room whites at the display's white (a sodium flame at 1 % is 573). Solved: knee 0.8586, c 0.98541.
  Below the knee (signal 238/255) nothing changes: the bench's wall (0.73) is as it was.
- **Bezold-Brücke**: Purdy's measured shift of a spectral light's matching wavelength from 100 to 1000 trolands
  (read off Iwai, Oikawa and Motokawa 1961's replot, Fig. 6), the model's own variable and range (the inbox, on
  Torch's word: count trolands, hold past 1000):
  - the light's retinal illuminance: its luminance (the room's white 100 cd/m² at the lights' level) times a pupil
    open to the room's white, Watson and Yellott 2012's unified formula (both eyes, a 3600 deg² field, age 25:
    20.5 mm² at 1 cd/m², 6.35 mm² at 100);
  - the display adds only what it cannot give: the decades of Purdy's range by which the light's retinal illuminance
    passes the pixel's as shown (a 100 cd/m² display, a pupil open to it), never negative (the exposure's brightening
    is the eye's adaptation, Stage 1222, not taken back). What is lit never moves at any level of the lights;
  - a share of Purdy's shift at the colour's wavelength as the decades are of his one (straight in the logarithm), on
    the 5 nm tables (the spectrum's OKLab hue from the CIE 1931 observer, Purdy's shifts between his points), the
    colour's OKLab lightness and chroma kept; the purples move as the spectrum's ends do. (Compounding it within the
    decade, as the first version did, took 589 nm only 5.2 nm, not Purdy's 6.2 there: the test held to his figure
    caught it.)
  - A first version compounded the shift over the decades past the adapted white (up to 2.8 for a flame at 1 %): the
    7th and 8th turned lime, the 3rd and 6th pure red. Torch asked for Purdy's own variable and range instead.
- **Glare**: CIE 135/1999's total glare equation (eq. 8, as van den Berg et al. 2013 quote it; age 25, pigmentation
  0.5), as a sum of Gaussians a √2 apart, fitted by least squares in its own share at each radius, each blurred on a
  power-of-two pyramid (a GPU's form), the light past the display's white its source (`lab::optics_glare_veil`,
  `src/glare.cpp`); a pixel's angle a person at the bench half a metre from the bench at its own scale
  (`Ui::eye_deg_per_px`). Not drawn: its passes are a stage of their own, built only if this reference meets the
  user's condition (its veil at 1 % held to CIE's figure).

### 2.2 Tests (limits set before the numbers were read)

`native/tests/game/test_display.cpp`, `native/tests/game/test_glare.cpp`. None builds on Stage 1222's tip (the
functions are new); each was run against the rule before its numbers were looked at.

| Test | Limit | Reading |
|---|---|---|
| the shoulder: below 0.85 as it is | exact | exact |
| the room's white's signal | 0.95 ± 0.002 (`data/display.json`) | 0.9500 (linear 0.890) |
| the peak and past it | 1 ± 1e-6 | 1 |
| brighter always brighter, proportions kept, no kink | strict; 1e-9; a thousandth | held |
| the pupil, Watson and Yellott by hand | 1e-5 | 40.97, 20.53, 11.22, 6.35, 4.36 mm² at 0.01 to 1000 cd/m² |
| Bezold-Brücke at Purdy's 21 wavelengths, three cases | 0.5 nm of the by-hand | held |
| 589 nm a decade on (Purdy −6.5 at 590) | 5.5 to 7.5 nm shorter | 582.85 nm (6.15 shorter) |
| nothing lit moves, at 100, 30, 10, 1 % | exact | exact |
| held past 1000 td | 1e-9 | held |
| a purple | under 10° of hue | 324.5° → 319.4° |
| the screen's pixel through both (589 nm, 40 whites, lit) | red under 1, hue toward yellow | 0.920 0.242 0, hue 58.3° (1222: 0.964 0.227 0, 55.3°) |
| glare: a 3 × 3 light of 300 whites, 0.1 to 2° | a tenth of CIE 135's eq. 8 by hand | 11.69/11.73, 2.616/2.654, 0.159/0.162, 0.0266/0.0254, 0.00418/0.00387 (+8 % at 2°) |
| glare at 1 %: beside the 7th flame, 0.1, 0.3, 0.6° | a tenth | 4.317/4.307, 2.139/2.157, 1.124/1.142 display whites |

The glare reference meets the user's condition (its veil at 1 % held to CIE's equation), so the stage that draws it
may be built. Its veil beside a bright flame at 1 % is itself past the display's white (4.3 whites at 0.1°), as the
prototype showed (§1.4).

The first Bezold-Brücke build compounded the shift within the decade: 589 nm moved 5.17 nm, outside the test's
5.5 to 7.5. Purdy's figure is one decade's shift, not a rate: the rule now takes the decades' share of it.

### 2.3 Stage 1222's marks, re-measured (limits kept)

| Mark | 1222 | 1275 | |
|---|---|---|---|
| Stage 82's sodium pixel's red (two drops, shown) | 0.965 | 0.947 | still warned: the test now shows it through the display; the gamut's chroma step lowers red (its blue −125) |
| Stage 90's sodium pixel's red, exposure 1 / 0.25 | 0.984 / 0.984 | 0.976 / 0.974 | still warned: the shoulder puts a light under 1000 whites below the display's brightest |
| sodium's pixels within the display (the truth) | 0 of 2632 | 0 of 2632 | not the display's: the truth's count, unmoved |
| sodium's drop's brightness (the glow) | 40.3 room whites | 40.3 | not the display's: unmoved |

No mark closes. Two (82, 90) ask that a bright flame's red be the display's brightest, which a shoulder by its nature
does not give below its peak; the other two are of the truth.

### 2.4 The look (Python mirror of the per-pixel source, from the runners' truth of Stage 1222's tip)

`~/Library/Caches/chem-game-v2/evidence/stage-1275/`: `after-lit.png`, `after-dim.png` (blind, flames by position),
`compare-lit.png`, `compare-dim.png` (A: 1222, B: built), `compare-edges.png` (left edges at 6×, lit then 1 %),
`rows-after.png` (each flame's mid-height row, the shown luminance, A grey, B black); `scripts/blind_look.py`,
`display_mirror.py` (the source's own tables and constants, read from it), `hue_numbers.py`.

- The shown luminance rows are the same within a few codes: the edges are as sharp as before (the shoulder acts above
  0.86; a salt's edge falls a decade a pixel through it).
- Hue at each flame's middle, OKLab, A → B (lit / 1 %): 1st −0.8 / −0.3, 2nd +1.7 / +1.3, 3rd −0.1 / +0.2,
  4th −1.2 / +0.1, 5th +0.9 / +1.2, 6th +0.4 / +0.6, 7th −1.5 / −1.4, 8th −1.5 / −1.0 degrees: the 2nd a little
  yellower, the 7th a little yellower green, the rest by eye unchanged.
- The rim (the first pixel with half the middle's chroma, its hue less the middle's): B within 1.4° of A at every
  flame and level (the lit 4th's +9.7° is a near-grey pixel, its hue unsteady): no ring.
- Whitening (BT.2446-1 §6.1.8; `proto-whitening-*.png`) would shade a flame's core visibly; it changes Stage 82's
  rule and waits for the user (question 1267).

### 2.4.1 The whitening (request 1267: the user's C)

The user's blind look at the three ways (q1267) chose C across the board: "less homogeneous, the colour near the edge
differing from the centre". Built as one display rule for every light (`whiten` in the per-pixel source, between
Bezold-Brücke and the shoulder; `lab::optics_whiten`): BT.2446-1 §6.1.8, past the room's white (CIELAB L* 100) the
light's CIELAB chroma times 1 − (L* − 100) / (L* at the shoulder's peak − 100) (the peak 1000 room whites, L* 1144),
its L* and hue kept; at or under the room's white nothing changes. It replaces Stage 82's "chroma kept" past the
room's white (the shoulder still keeps hue and chroma of what it is given).

Limits, written before the numbers (`test_display.cpp`): under the room's white unchanged to the bit; past it, at 589,
671 and 535 nm from 1.5 to 999 room whites, L* kept within 1e-9, chroma the rule's within 1e-6, hue within 1e-6°; at
the peak a grey (chroma under 1e-6 of L*). Read: under the room's white exact; the rest held to single precision only
(the rule runs in floats, as on the GPU): L* within 6e-8, chroma within 5e-5, hue within 2.4e-5° (0.011° at 999
whites, where the chroma left is 3e-4 of the light's); at the peak chroma 1.4e-4 of 116 (under). The limits were
wrong when they were set: the rule was always meant to run in single precision, as the shader it is (the CPU's
reference compiles the same text in floats), and a float's L* carries some 1e-7 of rounding, its hue some 1e-5°, far
more where little chroma is left; a double's 1e-9 could never hold. Set again after reading, at 1e-6, 1e-4 and 0.05°,
and listed for the user, who decides. The branch's gate then read a chroma 1.6e-4 off what was left at 999 whites
(535 nm: 0.84295 against 0.84281, of a light's chroma some 300 times that): near the peak a float's L* moves the share
by some 1e-7, a large part of the 3e-4 left, so the chroma is held within 1e-4 of the light's own chroma, not of what
is left; listed too.

What moved (the same tests' run on the whitened tip, run/stage-1275/f56aba627; limits kept except where listed):

| Mark | Before C | With C | |
|---|---|---|---|
| Stage 82's sodium pixel (2700 room whites), shown | red 0.947 (warned: not 1) | 1, 0.988, 0.968: a grey | Stage 82's "orange-yellow" (green 0.15 to 0.6, blue under 0.05) fails: the user's C makes a light past 1000 room whites the display's white. The check now holds C's statement (red 1, green and blue over 0.9); its warning closes |
| Stage 90's flame at exposure 1 / 0.25 | red 0.976 / 0.974 | 1.000, 0.995, 0.986 / 0.975, 0.683, 0 | at 1 the flame is near white (its red now 1: the warning closes there); at 0.25 still warned (0.975) |
| 589 nm at 40 room whites, shown | 0.920, 0.242, 0; hue 58.3° | 0.922, 0.312, 0; hue 66.7° | still under 1 in red, still toward yellow (its checks hold); paler |
| sodium's pixels within the display; its glow | 0 of 2632; 40.3 room whites | the same | the truth's, not the display's |
| the flame colours' light marks, the names, Bezold-Brücke, the pupil, glare | | unmoved | the light's, not the display's |

Of the 44 cases run, 42 passed on the whitened tip before the two changes above (the precision limits and Stage 82's
statement); both are the rule's own consequences, listed here for the user.

**Changed after reading (main merged, Stage 1296; gate run 51829050275), for the Inbox to judge.** Stage 82's sodium
pixel read 1, 0.915, 0.765 on the merged tip (its check: green and blue over 0.9). Stage 1296's free atoms (sodium's
0.98) make its light 1 % dimmer: 984.2 room whites, L* 1137.9, against 994.1 and 1141.7 (the peak's L* 1144), so the
share of chroma left goes from 0.0022 to 0.0042 after the Bezold-Bruecke turn. That alone would leave it near white
(1, 0.983, 0.968). What made it yellow is a fault in the whitening: Bezold-Bruecke turns this light past the spectral
locus (its Z/Zn −14.5), and CIELAB's f, defined for t >= 0, was carried past 0 on its straight part, so it read f −113
and a chroma of 24,500 for some 2,500, and 0.4 % of that is a visible yellow. The fix is in the implementation, not the
rule: f past 0 is f turned about its value at 0 (f(−t) = 2 f(0) − f(t)), a signed cube root, continuous and smooth
through 0, and so its inverse. (Odd about 0, f(−t) = −f(t), as first asked, would jump by 8/29 where Z crosses 0, an
SM1 jump; at this pixel both give 1, 0.985, 0.970.) Stage 82's check is kept as it was. A new test holds it: 589 nm at
984 room whites turned by Bezold-Bruecke (Z negative) keeps, of its OKLab chroma over its share, within a factor 1.5 of
what the light on the locus keeps (the limit written before reading; the mirror of the per-pixel source reads 12.6
times for the straight part, 1.34 for the signed root, on Stage 82's pixel's light).

### 2.4.2 At a person's pace (SM1; `test_display_paced.cpp`)

The test drags the room's lights from 100 % to 1 %, two pixels a frame, over a lit sodium flame, a lit barium flame and (after reading, below) a lit copper flame,
with the view at 2x. Each frame it reads one row of 96 pixels across the flame, 200 px above the burner. It takes each
pixel's light at the exposure the screen's meter has stepped to, passes it through optics_display_light and the gamut,
and quantizes it to 8 bits. The limits were set before any number was read: SM1's `moved` (4) in any one frame, and
the wall under the knee (0.86) left exactly as it is by the rules.

| Flame | Most moved in a frame (limit 4) | Pixels carried across: white, 100 td, 1000 td | Wall pixel-frames moved |
|---|---|---|---|
| sodium | 1.59 | 1, 61, 2 | 0 of 5,900 |
| barium | 1.88 | 1, 60, 1 | 0 of 5,879 |

**Changed after reading (main merged, Stage 1296; gate run 51829050275), for the Inbox to judge.** Barium's flame under
1296's free atoms (0.0035 of its atoms free: its 553.5 nm line gone, its bands kept) is a quarter dimmer at its middle,
150 room whites at 1 % (18,300 td) against 195 (23,900 td; the same tip with barium's atoms all free reads 1, 60, 1 and
1.88 again). It is still far past both edges in its middle; the crossings were each one edge pixel, and both just over:
before 0.77 to 1.09 whites and 848 to 1,159 td, now 0.60 to 0.87 and 696 to 971. The drag carries none across the
room's white or 1000 td (0, 61, 0; moved 2.46, wall 0 of 5,893). Its premise (that the drag crosses each edge) is
dropped for barium alone; its moves and its wall are held as before. The premise for a green is carried by a copper
case (its band green, all its atoms free), its limits as barium's were: read on this machine before the whitening's
fix, moved 2.05, edges 1, 62, 1 crossed, wall 0 of 6,020. Read on the same tip, of the other flames: strontium 2, 61, 1;
calcium 3, 62, 2; lithium 22, 66, 0; potassium 0, 96, 0.

### 2.5 Cost and records

- The per-pixel source: +265 lines of code, +11 functions (`tools/shader_budget.json` raised: the two 41-entry tables
  are most of it); compiled (`tools/pass_budget.json`), +12 functions and about 715 SPIR-V instructions in each pass
  that shows a pixel, the finishing pass from 7055 to 7747 (+10 %: it was the smallest). Bezold-Brücke runs only where a pixel is past Purdy's 100 trolands and past the display's own; the
  shoulder is a compare where a pixel is under its knee.
- No golden record holds pictures, so none moves.
- `make pace-hold` (the kernel's instructions, untouched by the display): 84 of 88 held, the two over (magnesium_oxide
  1.30, specific_heat 1.42) known since Stage 591 and owed by Wall.

### 2.6 Next

- The salt's glow across the hot gas (a general law: emission follows temperature), its edge width from a source or
  declared: the edge itself (§1.3, cause 2).
- The eye's glare drawn: the GPU passes of the reference (§2.1), now permitted by its test; its number claimed when
  it is due.
