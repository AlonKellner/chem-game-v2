# TDD 498: A flame's light from measured spectra (Stage 498; T-BURN-2)

## 1. The request

`docs/roadmap/BURNERS.md` T-BURN-2 (R-BURN-1; approved 2026-12-14, taken 2026-12-15: "proceed to the next stage"). The
inner cone's and the mantle's light were Gaussians placed by eye (`data/optics/media.json`, `flame_blue`,
`flame_mantle`): one blue at every valve. They become measured emitters: CH*, C2* (Swan) and CO2*'s continuum, C2* to
CH* by the equivalence ratio. Also named there: the hue where soot and mantle puff unlike each other, potassium's lilac,
copper chloride's blue. The picture alone: no instrument's reading moves.

## 2. What was read (2026-12-15)

| What | Source | Read as |
|---|---|---|
| CO2*'s continuum, 246 to 696 nm: each wavelength's rate as an Arrhenius fit | Raposo et al., "Flame Bands: CO + O chemiluminescence as a measure of gas temperature" (2021; DIFFER's open copy), Table S.1 | the table |
| C2's Swan bands: term values, rotational constants, Einstein coefficients | Brooke, Bernath, Schmidt and Bacskay, JQSRT 124, 11 (2013; arXiv 1212.2102), Tables 2, 3, 7 | the tables |
| CH A-X: constants | Huber and Herzberg, NIST WebBook | the table |
| CH*'s vibrational temperature, 4600 K | Carinhana et al., J. Braz. Chem. Soc. 19, 1326 (2008) | the text |
| C2*'s vibrational and rotational temperatures by equivalence ratio, a methane-air Bunsen flame | Chandra Sekharan, master's thesis, TU Delft, Fig. 50, Table 1 | the figure's points, the table |
| C2*/CH* by equivalence ratio, methane-air, 0.9 to 1.5 | Kojima et al., Combust. Flame 140, 34 (2005), as that thesis reprints it (Fig. 61): the original not read | the figure's points |
| A premixed methane flame's spectrum at 1.22, its detector's response | Nori, PhD thesis, Georgia Tech (2008), Figs. 3.5, B.1 | the figures' vector curves |
| A methane diffusion flame's spectrum | Giassi et al., NASA NTRS 20160010264 (2016), slide 5 | the figure's vector curve |

CORE, Spiral and PubMed Central refuse an automated reader: nothing of theirs was read.

## 3. What was found

- **The constants give the measured spectrum.** The three emitters, each from its constants and temperatures and each
  with one free amplitude, fit Nori's spectrum (over its detector's response, 396 to 522 nm) to 4.5 % of its peak
  (rms): CH*'s head at 430 and its shoulder at 435 nm, the Swan band at 468. Its C2* at 516 nm lies 1 nm short of the
  band's own place: his axis.
- **C2*/CH* agrees with Kojima's**: the fit's bands (500 to 518 over 418 to 442 nm) are 0.61 by energy, 0.72 by photons
  at 1.22; Kojima's 0.69. Delft's own ratios (peaks, its spectrometer not corrected) rise alike, two to three times as
  high.
- **The colour.** Today's cone is x 0.167, y 0.151 at every valve. Measured, it runs from (0.215, 0.207) at 1.0 to
  (0.215, 0.264) at 1.5: violet-blue to blue-green as the air is closed. CO2* alone is (0.220, 0.212).
- **A diffusion flame is not a cone's mantle.** Over a premixed cone the mantle burns carbon monoxide and hydrogen:
  CO2*'s continuum. A diffusion flame's blue is CH*'s, with a continuum a fifth as strong against it as the cone's
  (Giassi; his camera's filter cuts past 518 nm, so local ratios alone are taken).
- **Soot's light is not today's yellow.** A grey-to-1/wavelength soot at 1700 to 1900 K is orange (x 0.52 to 0.55, y
  0.41) against the room's daylight; `flame_soot` is (0.468, 0.466), Gaussians placed by eye. It is the soot's stage
  (T-BURN-6), and the user's eye: left as it is here (Open).

- **Potassium and copper chloride are in Stage 82's own source.** Meyerriecks and Kosanke print potassium's colour with
  both its pairs of lines, (0.676, 0.238), and copper monochloride's 29 bands. NIST's coefficients alone leave the 404 nm
  pair 1/24,000 of the 766.5 nm line (a colour of (0.721, 0.259), red): a flame takes its red line's light back. The share
  that gives their colour is 1/5,400. In water their copper chloride shows its 436 nm band at a quarter of its
  hydroxide's at 546 (Fig. 17, read off it).
- **Potassium's red was drawn ten times too bright, or not at all.** On main single pixels of its flame were deep red and
  the rest had no red. Four faults, one under another:
  - `share_at` placed a cut to 1/16384 of the light's share, up to 10 nm off past 745 nm, so the cuts about the 766.5 nm
    line missed it. 22 halvings, not 14.
  - With the cut in its place the red was ten times the spectrum's: the light's table gave each entry an equal share of the
    light's energy, and its last covered some 70 nm as if the light were even across it. No entry is wider than 2 nm now
    (`chem::optics::ENTRY_NM`; GAME_SPEC §12.2), which takes a hundredth of the entries; the two end bands of sixteen hold
    up to 15 % less light than the rest. By hand the line adds 0.34 of the room's red over 90 px: drawn 3.1 before and
    0.32 now; the truth had 0.003 (it stepped over the line) and has 0.34 now. O4 could not have found it.
  - Its violet pair at 404 nm is 1e-4 of its energy and a tenth of what the eye takes: a line now has its cuts by either.
  - Each line was read at one random point of a band it fills in part, and a pixel settled with what those points had found:
    a grain that stayed (6.5 on the eye metric between neighbours, sodium's 15.7). Cut at its whole nanometres, between
    which the glow is a straight line, a band's middle is its mean: 0.8 and 4.4.
    (A pair of cuts of no width drew black pixels on the GPU alone: none is let be.)
- **Blocks of light beside a puffing flame, on main too.** Violet there, pink with a ratio a colour. A puff is drawn as its
  column over its mean, and where the solver's column is next to nothing its harmonics were larger than it. A light never
  under nought has no harmonic over twice its mean: the ladders are held to that as they are read.
- **O4's `4_boiling` fails, and on main's flame alike.** Over 2 recorded (Stage 442), this stage's runs had 6, 7, 11, 6 and
  5 pixels visibly off, Stage 488's tree (main's flame) 8 and 6 beside them on the same afternoon: the rim of the flask over
  the burner, TDD 294's. `4_infrared` had some 137 off in three of this stage's runs and one of the two of Stage 488's. The
  measured spectra's 1 nm spikes were suspected first: smoothed by 10 nm the counts were 5 and 6, so the smoothing was
  taken out.

## 4. The design

- **Three tables, mixed** (`tools/flame_light.py`; `data/optics/flame_{ch,c2,co2}.csv`): `media.json`'s `flame_cone`,
  `flame_cone_rich`, `flame_diffusion` and `flame_mantle` are shares of them (`energy`), each scaled to the luminance of
  the emitter before it, so no flame is brighter or darker.
  `native/tables/src/media.cpp` reads them, so a table set loaded in play (Stage 478) may hold such an emitter too.
- **A burner's emitters at its valve** (`flame_field::blend`): the inner cone between lean and rich by `c2_ch`, the mantle
  between a diffusion flame's and a premixed one's by how much of the cone stands. `OpticsBody` already blends two
  emitters, so it costs the pass nothing.
- **A drop's chloride** goes into the flame only where the drop holds copper: every other flame's load, and so every
  digest, is as it was. `flame_umol` counts the metals.
- **A flickering pixel's hue** (TDD 314, Open). With the measured emitters the one ratio was 5.1 off on the eye metric
  (2.9 before). No third read is needed: where a pixel sees several channels, each of CIE X, Y and Z has a ratio of its own,
  each channel weighed by its own X, Y and Z (`Blend::xyz`, two vec4s a flame's body did not use). The metals' light is
  weighed with the mantle's, which TDD 314 left open too.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The sources read, the spectra made and fitted | done |
| 2 | The emitters, the blend, the gates | done |
| 3 | Potassium's violet, copper chloride's blue | done |
| 4 | The flicker's hue | done: 5.1 to 2.8 off (the still flame's own frames 2.3) |
| 5 | The GPU: O4, the passes' cost, pictures | done: O4 as main's (§3; 4 and 7 off in `4_boiling` with the light's table as it is now); a frame's passes on `flicker.json` against main's 0.00 to +0.18 ms (3 %), starting again +0.32 (within its turns' spread); the pictures looked through: no grain, no dark pixel, no block |
| 6 | The user's look | |

## Open

- Soot's colour, above.
- CO2* against CH* is one mixture's (phi 1.22) at every valve; a spirit flame's blue is methane's.
- The other metals' chlorides (strontium's, calcium's, barium's) are not drawn: in a watery drop the source shows none.
- Potassium's faint continuum: no measured strength was found.
- O4's record for `4_boiling` (2) and `4_infrared` (7) is under what main's own runs show: to be written again with the
  user's approval, and the infrared's patch of some 137 pixels looked into.
- The prism's slit (`test_refraction.cpp`, may fail, Open since Stage 35): its row has 5 pixels visibly wrong before the
  turn and 6 after, where Stage 488's build has 3 and 6. The light's table (§3) moves the bands' edges by up to a hundredth
  of the light, and is the likely cause; not traced.
- Sodium's flame keeps a faint grain (4.4 on the eye metric between neighbours at most, in a light ten times the room's).
