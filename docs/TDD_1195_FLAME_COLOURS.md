# Stage 1195: salt flames held to their spectra

The user's blind look at Stage 1152's flames (none, Na, Li, K, Ca, Sr, Ba, Cu): "They do look extreme. Do these match
the captured colours of real flames with salts?" The inbox's reading: sodium and the plain flame right; lithium and
strontium pink, calcium pale, barium mint, copper neon, potassium without its lilac. The inbox's own check
(`~/Library/Caches/chem-game-v2/evidence/flame-colours-2026-12-24/`): no rendering fault (each coloured pixel is the wall
plus a multiple of the emitter's spectrum through the gamut map, to 4/255), the gaps in the data.

## 1. The limits (set before the game's figures were read)

In CIE 1976 u'v', against each salt's reference:

- **The flame's light** (what the flame adds to the picture, each pixel's truth in linear sRGB less the same view's with
  the burner shut, summed where it shows): within **0.02**. A chloride salt's reference is the segment between its
  hydroxide's and its chloride's colour (a flame of a chloride shows both); a molecule's bands, the same 0.02.
- **The flame as the display draws it** on a dark ground (that light brought to its brightest channel and into the gamut,
  the game's own way): within **0.03** of the reference brought into sRGB along its line to D65 (its dominant
  wavelength kept). Wider than the light's: no display shows these lights, and two standard ways of bringing one in (the
  game's OKLCh, the dominant wavelength's line) differ by up to 0.023 for a spectral red.

0.02 is some five of MacAdam's steps, and under the gap between neighbouring names of lights at the gamut's edge. A
figure past a limit goes on the known-wrong list below, never a wider limit.

## 2. The references

| Salt (the bench's) | Reference, CIE 1931 x, y | Source |
|---|---|---|
| none | (0.205, 0.32) to (0.20, 0.22), air ratio 0.7 to 1.0 | Ito et al. 1992, Fig. 2 (a propane premixed flame; read off a figure) |
| NaCl | Na (0.576, 0.423) | Meyerriecks and Kosanke 2003, Table 3 |
| LiCl | the 670.8 nm line (0.732, 0.268) | NBS's lines, the CIE's functions (no measured lithium flame found) |
| KCl | lilac: off the plain flame toward K (0.676, 0.238) | Table 3 (both pairs) |
| CaCl₂ | CaOH (0.630, 0.369) to CaCl (0.661, 0.338) | Table 3 |
| SrCl₂ | SrOH (0.679, 0.321) to SrCl (0.720, 0.280) | Table 3 |
| BaCl₂ | BaOH (0.066, 0.606) to BaCl (0.094, 0.811) | Table 3 |
| CuSO₄ | CuOH (0.290, 0.666) | Table 3 |

Meyerriecks and Kosanke read in full (each emitter isolated in a propane flame at about 1900 C, a calibrated
spectrometer; `docs/DATA_SOURCES.md`, "Salt flames held to their spectra (Stage 1195)"). The NIST Atomic Spectra
Database is not used (its terms keep all rights, Stage 520): the lines stay the NBS printed tables'. The inbox's
Commons photographs are compared, not gated: cameras' clipped sRGB, scattered from blue to yellow for one salt.

## 3. What was wrong, and the mends (one general mechanism each, no salt's own factor)

Each salt, its light (x, y; distance in u'v' from its reference). Before: Stage 1152's spectrum; after: the picture's
light less the plain flame's, from `test_flame_colours.cpp` on GitHub's runners.

| Salt | Before | After | Limit 0.02 |
|---|---|---|---|
| Na | (0.570, 0.429) 0.007 | (0.571, 0.429) 0.007 | within |
| Li | (0.732, 0.268) 0 | (0.732, 0.268) 0.0005 | within |
| K | lines (0.670, 0.237) | lines (0.676, 0.246); the flame no lilac (below) | known wrong |
| Ca | (0.544, 0.387) 0.077 | (0.597, 0.363) 0.023 | known wrong |
| Sr | (0.609, 0.295) 0.046 | (0.655, 0.297) 0.016 | within |
| Ba | (0.151, 0.660) 0.029 | (0.091, 0.669) 0.006 | within |
| Cu | (0.194, 0.741) 0.044 | (0.331, 0.643) 0.020 | known wrong (by 0.0004) |

Drawn on a dark ground, every salt within 0.03 (lithium's 0.023 the most: the OKLCh gamut map's red against the
dominant wavelength's; the display transform is not changed, the inbox's finding).

The causes, three, each mended for every element at once:

1. **Bands as spikes.** Meyerriecks and Kosanke's Table 2 gives each band's peak; drawn as 4 nm Gaussians at the peaks,
   the hydroxides' colours miss their own Table 3 (CaOH by 0.075, CuOH by 0.044). Read as a spectrum, straight between
   neighbouring peaks within 60 nm and to nought 4 nm past a lone one (their spectra are band systems, continuous
   between the heads), every molecule's colour comes within 0.02 of Table 3 but CaOH's (0.022) and CuOH's (0.021).
2. **Resonance lines at their thin light.** A drop's atoms take back their own resonance lines: calcium's 422.7,
   strontium's 460.7 (some 12% of strontium's signal before, so its flame pink) and barium's 553.5 nm were drawn as if
   the flame were thin. Now each line's light is its thin light times W(τ)/τ, a Doppler line's curve of growth; τ from
   each line's own g_k A λ³, its lower level's Boltzmann factor and √(M/T), its one scale set by potassium's measured
   colour (both pairs, Table 3) at a 0.1 M drop. At a drop sodium's D lines keep 0.33, lithium's 0.41, calcium's 0.16,
   strontium's 0.10, barium's 0.08; potassium's red doublet comes out 1.14 : 1 (their appendix 100 : 78, thin 2 : 1).
3. **The chlorides missing.** Only copper's chloride bands were drawn; a chloride salt's flame shows its monochloride's
   beside its hydroxide's (Table 3: CaCl, SrCl, BaCl). Their bands are added (Table 2), each metal's chloride's light at
   copper's measured share (the chloride's per peak against the hydroxide's; one law, no metal's own factor).

Potassium's let-out (0.000186, Stage 498) checked: it gives Table 3's colour of both pairs; a 1 : 1700 peak ratio (their
text) gives (0.582, 0.195), off. It is replaced by the taken-back law, which gives the same colour.

Not mended, and why: the flames are drawn at full channel value as a flat column (the inbox's third result). The metal's
light is the burner's display channel, not the flame field's: following the field's temperature and where the salt is
needs the glow made a part of the field (a renderer change), past this stage; the next one (Bezold-Brücke) is planned on
top.

## 4. Names

No name changed: `test_flame_names.cpp` passes as it was (sodium orange, lithium red, strontium red, potassium red as its
light's, calcium reddish orange, barium green, copper yellowish green). Calcium moved toward red within its area; copper
from a bluish neon green to a yellowish green, both inside Kelly's same areas.

## 5. Evidence

`~/Library/Caches/chem-game-v2/evidence/stage-1195/`: `flames-blind.png` (none, Na, Li, K, Ca, Sr, Ba, Cu, no labels),
`flames-blind-before.png` (Stage 1152's), `flames-compare.png` (each picture beside its light's swatch, before and after,
and the reference's swatches brought in the game's way); `scripts/strip.py` makes them from `FLAME_SHOTS` (reusable for
a before and after with a display rule changed).

Judged by eye: sodium and lithium as before; strontium a deeper red, no longer pink; calcium from a pale peach to an
orange-red; barium a bluish green (its reference too: BaOH and BaCl are bluish greens, the photographs' yellow-green is
BaO's, not on a watery drop's bench); copper from neon to a yellow-green. Potassium is the plain blue. All are still
drawn bright and flat (not mended, above).

## Tests

| Test (`native/tests/game/test_flame_colours.cpp`) | Holds |
|---|---|
| each molecule's bands, read as its spectrum at its peaks, have the colour Meyerriecks and Kosanke measured of it | Table 2 read so gives Table 3 within 0.02 (CaOH, CuOH known wrong) |
| potassium's lines, each taken back by its own atoms, ... | both pairs (0.676, 0.238); its red doublet near their 100 : 78 |
| each salt's flame, as the optics draws it, has its measured colour | §1's limits, six salts (calcium, copper known wrong) |
| a potassium flame is on the line toward potassium's light | its lilac (off the plain flame by more than 0.02) known wrong |
| the burner's own flame is a premixed hydrocarbon flame's blue | Ito et al.'s segment |
| each flame as a picture, where asked | `FLAME_SHOTS=DIR`: the pictures and each light's x, y |

Changed: `test_flame.cpp` (strontium's bands 0.99 of its light; the glow's unit a drop; the doublets 2 : 1 thin; copper
chloride's quarter as peaks; the two-metal flame load holds the chlorine too). `test_flame_names.cpp` unchanged.

Expectations changed by the behaviour (a chloride's drop now carries its chlorine into the flame wherever the metal's
chloride's bands show): `test_experiments_e.cpp`, qualitative (Stage 85): the flame's load is still compared whole and
exactly, now the salt's own metal and chlorine only where the salt is a chloride of a metal whose chloride shows
(`flame::chloride_shows`; barium chloride `BaCl`, a sulfate or nitrate its metal alone, sodium chloride `Na`).
`test_flame.cpp`: the strontium-chloride-and-sodium flame holds three elements. What reads the load as its metals is
unchanged: `flame_umol` (the cards' and tutorials' reading) counts the metals alone (`flame::binds`, Stage 498), the
flame is named by its light's colour (Stage 1152), not by its load.

## Known wrong

- **Calcium** 0.023 from its segment (its CaOH's bands as read, 0.022 off Table 3's).
- **Copper** 0.0204 from CuOH (its bands as read, 0.021 off).
- **CaOH's** and **CuOH's** bands, as read, 0.022 and 0.021 off their colours.
- **Potassium's lilac**: the flame with a drop is on the line from the plain flame toward potassium's light, but only 0.008
  off the plain flame (its visible light faint against the burner's blue at a drop of 0.1 M; the limit 0.02).
- **The flat column**: the flame's metal light is drawn at full channel value, not following the field (above).

## Records

`flames` and `qualitative` (`bench/verify/flames.jsonl`, `bench/verify/qualitative.jsonl`): their digests move (a chloride's
drop now carries its chlorine into the burner's flame load), every reading the same: made again on GitHub's runners
(`make verify-record ID=...`). Pace (`LOCAL=only REASON='records' make pace-hold`): held, after the curve of growth's
table was made cheaper and the lines' depth made only at a flame's first metal (before that, spectra, boyle, kc, fizz
and the settling pair paid some 0.08 G instructions at a lab's start).
