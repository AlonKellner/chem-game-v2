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

RESULTS

## 4. Names

NAMES

## 5. Evidence

EVIDENCE

## Tests

| Test (`native/tests/game/test_flame_colours.cpp`) | Holds |
|---|---|
| each molecule's bands, read as its spectrum at its peaks, have the colour Meyerriecks and Kosanke measured of it | Table 2 read so gives Table 3 within 0.02 (CaOH known wrong) |
| potassium's lines, each taken back by its own atoms, ... | both pairs (0.676, 0.238); its red doublet near their 100 : 78 |
| each salt's flame, as the optics draws it, has its measured colour | §1's limits, six salts |
| a potassium flame is lilac | on the line from the plain flame toward K's light, off the plain flame by more than 0.02 |
| the burner's own flame is a premixed hydrocarbon flame's blue | Ito et al.'s segment |
| each flame as a picture, where asked | `FLAME_SHOTS=DIR`: the pictures and each light's x, y |

Changed: `test_flame.cpp` (strontium's bands 0.99 of its light; the glow's unit a drop; the doublets 2 : 1 thin; copper
chloride's quarter as peaks), `test_flame_names.cpp` (the names that moved).

## Known wrong

KNOWN

## Records

RECORDS
