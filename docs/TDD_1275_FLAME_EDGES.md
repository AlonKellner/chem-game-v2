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
