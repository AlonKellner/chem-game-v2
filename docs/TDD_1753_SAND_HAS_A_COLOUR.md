# Stage 1753: sand has a colour, a measured sand's, and is darker wet (GAME_SPEC §12 "Wet powders as measured")

**The finding (the user, 2026-12-29T18:45:49Z):** "Sand is currently very clear, like glass. However, I expect it to have
contaminations which make sand colored, like beach sand. At least when we call it sand, it should have some color to
it." (18:46:32Z) "Otherwise it should just be called "silica sand" or "silica powder"", (18:48:42Z) "It could also be
called "quartz sand" or something like that, whatever you think is more accurate". The Judge chose option C: a measured
sand's own spectrum, the name kept "sand" and its scientific name saying what colours it.

## Before
`media.json`'s quartz was a white crystalline powder's design value, 0.85 flat (Stage 76's, given to sand by Stage 727).
Dry, sand drew as white as the chalk beside it; under water its bed (Stage 490) is seen through, a faint haze, so a wet
heap all but vanished: "clear, like glass".

## The source
- **Chosen: USGS Spectral Library 7 (splib07a), "Sand GrndIsle1 no oil"** (Record 13249, ASD, 1 nm): a dune sand of Grand
  Isle, Louisiana, measured for Kokaly et al. 2013 (RSE 129, 210–230) as the clean beach against the oiled. Public domain
  (U.S. Government work), so it fits the data's CC BY. The library's metadata names no mineralogy (XRD_ANALYSIS: None);
  a Gulf coast dune sand is quartz with iron-oxide coats, as its spectrum shows: 0.13 at 380 nm rising to 0.29 at 780,
  the blue taken by Fe³⁺'s charge-transfer edge. Under D65 alone its colour is L* 56.4, a* 0.6, b* 11.2: tan.
- A second sand of the library, DWO-3-DEL2ar1 (the Mississippi delta), agrees within 0.03 across 400–700 nm.
- **Rejected: ECOSTRESS's quartz sands** (89P1772, 87P706): their licence reads "ALL RIGHTS RESERVED".
- 759–769 nm are deleted in the library (−1.23e34): the 760 nm row is straight between 758 and 770, marked as such.
- In full: `docs/DATA_SOURCES.md`, "Sand (`quartz`)"; the files in the sources cache `quartz_sand_1753/`.

## The mend
- `data/optics/quartz_sand.csv`: 380–780 nm every 10, each the library's 1 nm channel; `media.json`'s quartz reads it
  (`"table"`, as malachite's does). Sand's scientific name: "silicon dioxide, quartz grains stained by a little iron".
- **Wet is darker, by a law and the bed's own numbers** (`wet_reflectance`, `optics_pixel.glsl`, shared with the CPU
  reference): a solid's row is a dry powder's reflectance; a grain bed under a liquid scatters less (its grains' Mie
  against the liquid, not air: Stage 490's transport codes for both), so its absorption tells for more. Kubelka-Munk's
  K/S = (1 − R)²/2R, K the same wet and dry, S scaled by S_dry/S_wet from the bed's two codes; R = 1 + K/S − √(K/S
  (K/S + 2)). A bed opaque either way keeps its row. White powders (R near 1) hardly move; sand, 90–113 µm, its S
  dry/wet about 3.3, goes from L* 42 to 30 on the bench. This is the usual account of a wet soil's darkening (Twomey,
  Bohren and Mergenthaler 1986, Appl. Opt. 25, 431) in the bed's own terms.
- `engines/godot/tools/play.gd`: a play resumes only from `LAB_RESUME` (a bug report's save, a copy); none set, from
  nothing, so a look is never the user's own save.

## Tests
- `measured: sand reflects as the USGS library's Grand Isle dune sand, through the model's own spectrum (Stage 1753)`
  (`chem_tests`): seven rows within 1e-5 through `optics::spectrum`, the spectrum rising from the blue (0.15 or more
  over 380–780 nm), under 0.34.
- `colour: nothing named sand is grey, its spectrum rises from the blue as a stained grain's (Stage 1753)`
  (`lab_tests`): every species `data/names.json` calls sand (its everyday or scientific name) reflects, spread over
  400–700 nm by more than 0.05, redder than bluer.
- `wet powders: sand under water is darker than dry, by its grains' own scattering; tan both ways (Stage 1753)`
  (`lab_tests`): dry L* 42.3, b* 8.5; under water L* 30.2, b* 4.9 (`lab::optics_truth`). With the K/S scale taken out it
  fails (wet L* 42.1).

## Look
`inbox/pictures/stage1753_sand_before_after.png` (puzzle nothing_takes, the bench as given, zoomed at the beakers; main
52fac10ad and this branch, the Mac's GPU): main's sand as white as the chalk; 1753's tan dry, darker with 10 mL of water
on it. `stage1753_sand_grid.png`: the whole screens.

## Budgets
`tools/shader_budget.json` raised for `wet_reflectance`: code lines 11073 to 11087, functions 502 to 503; written out,
step_pixel 421717 to 423553, relay_step 71657 to 71929, corner_step 55686 to 55890. `play.gd` keeps its one line
by sharing the tutorial's (the GDScript budget, 300).

## Records
(filled in at the gate)
