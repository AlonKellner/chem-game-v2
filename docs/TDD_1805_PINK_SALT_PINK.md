# Stage 1805: pink rock salt is drawn pink, by a measured hematite in a white matrix (GAME_SPEC §12)

**The finding (the user, 2026-12-31T13:01:05Z, play notes):** "In "14 Pink wash" the "pink" salt is not really pink, in
fact the game itself says it's yellow. Investigate".

## Before
`media.json`'s `pink_rock_salt` was a design: base 0.85 with one band at 430 nm, 100 nm wide, depth −0.4 (Stage 1177).
The band took the blue alone, so the heap came out cream. In the 50 mL beaker at the puzzles' heap (6.5 g, 5720 grains)
it drew as (240,221,182), L* 88.8 a* 0.3 b* 21.6, and `lab::colour_name` calls that "yellow". Pink needs green taken
too, and red kept.

## Why pink rock salt is pink
Halite coloured by a little hematite (Fe₂O₃): the iron oxide takes the blue and the green by its charge-transfer
edge and passes the red, as the library's mixture below shows (its reflectance rises from 0.26 at 550 nm to 0.51 at 600). Hematite's own 2 % in a white matrix is
measured in the USGS library, so the row is taken from that rather than designed.

## The source
- **USGS Spectral Library 7 (splib07a), "Hematite GDS27 2 wt% + 98 wt% Pure crystal quartz (less than 250 µm grain
  sizes)"**, GDS76, Beckman spectrometer (BECKa), 0.2–3.0 µm. Public domain (U.S. Government work; Kokaly et al.
  2017). The ASCII release (ScienceBase item 586e8c88e4b0f5ce109fccae), fetched 2027-01-01, in the sources cache
  `splib07a_2027-01-01/` with its README.
- Its rows at 400/450/500/550/600/650/700/750 nm: 0.250, 0.242, 0.244, 0.265, 0.512, 0.596, 0.667, 0.719. These are
  transcribed into the gate test, at the source's own conditions.
- The library's pure quartz of GDS76 is not in the release. The Ottawa quartz sand (GDS74) is a different, darker sand,
  so it is not GDS76's matrix. The matrix is taken as the salt's own white (F of 0.85). Taking it as black instead, or
  as the mixture's least F, moves no row by more than 0.003.

## The model (Kubelka and Munk, as Stage 1753's wet sand)
- F(R) = (1−R)²/2R = K/S for each row. Hematite's own F in the mixture is F(mix) − F(matrix), at 2 wt%.
- The salt's hematite share: one Fe₂O₃ to 12000 NaCl (Stage 1177's species), 2.28e-4 by mass. So F scales by
  2.28e-4 / 0.02.
- S of packed grains goes as 1/D (`mie.hpp`, 1.5 φ t/D). The salt's grains, at the puzzles' heap (6.5 g, 5720 grains,
  2.17 g/cm³), are 1000 µm across. GDS76's quartz is under 250 µm, so S is 4× weaker in the salt and K/S 4× larger.
- R = 1 + F − sqrt(F(F+2)), every 10 nm, 380–780, `tools/pink_salt_table.py` → `data/optics/pink_rock_salt.csv`.
  The values are 0.703 at 380, 0.697 at 500, 0.710 at 550, 0.806 at 600, 0.834 at 700.
- One grain size for the quartz (250 µm, the library's upper bound) is a simplification. If the grains were 125 µm, the
  factor would be 8 and the blue 0.62, not 0.70. This is GAME_SPEC §20, `pink_salt_one_grain`.

## The bound, written before the numbers (2027-01-01T08:28:41Z)
The heap drawn in the 50 mL beaker at the puzzles' heap meets all three:
- red over green, and red over blue;
- green no more than 1.10 × blue (so it is not yellow);
- its ISCC-NBS name contains "pink".

## Tests
- `lab_tests` "wet powders: pink rock salt's heap is drawn pink, its iron oxide taking the blue and green (Stage
  1805)". Fail-first on main: drawn (240,221,182), "yellow, lightness 89", green 0.723 over 1.10 × blue 0.515.
  After the table: (235,220,217), L* 88.8 a* 4.9 b* 3.3, "pink, lightness 89".
- `chem_tests` "measured: pink rock salt reflects as table salt's grains holding hematite as the USGS library's 2 %
  mixture has it, by Kubelka and Munk (Stage 1805)". It recomputes the table from the transcribed mixture rows, within
  1e-4, without the tool. It checks that the grains are 1000 µm, that 450 nm sits 0.08 under 600 nm, and that the blue
  stays under the salt's white.
- Stage 1177's dissolution tests of the pink salt pass unchanged: only the salt's colour moved, not its chemistry.

## Records
No digest of the kernel moves: the chemistry is untouched. The pink salt puzzles' (pink_saved, pink_washed) drawn
pictures move by the salt's colour; what the gate found is listed below.

## Docs
`docs/DATA_SOURCES.md` has a row after "Sand (`quartz`)" and one in "Pink rock salt (Stage 1177)". `data/sources.json`
has the csv's entry (measured, us_gov, GDS76, `kokaly2017splib07`); hematite's own entry keeps Querry's design.
`docs/ARCHITECTURE.md` has the stage's line under `data/`.

## The build
A medium's `"table"` csv was not among the embedding's dependencies (`native/CMakeLists.txt` listed only `media.json`
and the flame's and the eye's csvs). A table edited alone was not embedded again, so the game and the tests went on
with the old row. This was found while drawing candidate sands for the next stage: five builds drew the same sand.
Every `data/optics/*.csv` is now a dependency (a glob, `CONFIGURE_DEPENDS`). Touching `pink_rock_salt.csv` alone now
runs "Embedding the species and reactions" again.
