# Stage 1811: quartz sand, brighter (GAME_SPEC §12 "Wet powders as measured")

**The finding (the user, 2026-12-31T11:24:44Z):** "The new dry sand color should be brighter, try to match beach sand
colors. Compare to real beach sand colors and compositions …". Five measured sands were drawn side by side; the user
(2027-01-01T09:44:57Z): "I like both 3 which reads like oridnary sandbox sand, and 4 which reads like a bright tropical
beach sand. Take whichever you think will have a better experience for players, both in terms of relatability, but also
simplicity of material." Its name (2026-12-29T18:48:42Z): "It could also be called "quartz sand" or something like that,
whatever you think is more accurate".

## Before
Stage 1753's sand was the USGS library's Grand Isle dune sand: 0.131 at 380 nm, 0.244 at 550, 0.295 at 780. Its heap
drew dark (light 0.272, L* 59), darker than a person's sandbox sand.

## The source
- **Chosen: USGS Spectral Library 7 (splib07a) Record 9302, "Quartz GDS74 Sand Ottawa"**: "Pure commercial quartz sand",
  Beckman spectrometer, absolute reflectance. Public domain. 0.315 at 380 nm, 0.437 at 550, 0.542 at 780: pale and faintly
  warm (D65 alone: L* 72.4, a* 1.1, b* 7.3). The game's substance is quartz, and so is this sand, which is also the
  sandbox sand everyone knows. The crushed crystal (HS32) is brighter but reads as a tropical beach, which is not what
  the bench's sand is.
- The Beckman channels are about 2 nm apart in the visible (1.6 to 3.0 nm: 187 channels from 380 to 780 nm; Stage 1818
  mends the 50 nm said here before). Each row is read straight between the two channels on either
  side (`tools/quartz_sand_table.py`, from the library's wavelength file), and no channel is deleted.
- Rejected: the DWO delta beach sand (as dark as Grand Isle's) and a shell sand (aragonite and calcite: not quartz).
- In full: `docs/DATA_SOURCES.md`, "Sand (`quartz`)"; the files in the sources cache `splib07a_2027-01-01/`.

## The mend
- `data/optics/quartz_sand.csv` remade by `tools/quartz_sand_table.py`. No law changes: the grains' Mie scattering, the
  wet powders' Kubelka–Munk and the wet share are Stage 1753's.
- `data/names.json`: sand's everyday name is "quartz sand" (scientific "silicon dioxide").
- `data/references.json`: Kokaly 2013 (Grand Isle's paper) is cited nowhere now and is removed.

## Tests
- `measured: sand reflects as the USGS library's Ottawa quartz sand, each of its channels at its own wavelength`: at every
  10 nm from 380 to 780, the two library channels about it are transcribed with their own wavelengths, the value worked
  out straight between them, and the model's row held to it within 1e-5 (the table is written to five places). Both ends
  held, as main's test held them; the red end between 0.5 and 0.56 (the channel gives 0.542). It replaces Stage 1753's
  Grand Isle test. (The inbox, q2197: a first form held eight channels within 0.003, 300 times looser on sourced data.)
- `wet powders: dry quartz sand is drawn as much brighter than Stage 1753's Grand Isle sand as the two measured sands
  are, and darker wet than dry`: the drawn heap's light over Grand Isle's drawn 0.27227 (main, remote run 53122048975)
  equals the samples' ratio at 550 nm (0.44228 / 0.24299) within a fifth. Set before the numbers. Read: 0.4587, 1.685 of
  Grand Isle's against the samples' 1.820; wet 0.2596.
- Stage 1753's damp-sand tests had Grand Isle's rows written in (0.244 dry, 0.101 under water, 0.096 for two pieces). They
  now read them from a heap of the sand (`sand_rows()`), so they follow the data. Their limits, fractions of that span,
  are unchanged. The brightness test pins both rows, as read on the runners, within 1 % each: dry 0.44178,
  under water 0.24070.
- Wet over dry: drawn 0.566, Kubelka and Munk's 0.571 (Grand Isle's 0.458 and 0.447): a brighter sand loses more of its
  light to water, as the law has it.

## Records
Sand is drawn in "What nothing takes", "Rinse, and rinse again", "While it is warm", "Clean chalk out of dirty chalk",
"Red copper out of blue crystals" and the bench's copper ore. No record moves: the branch's gate on the merged tip
(38c784c95) passed, and the whole pace-hold held 88 of 88 experiments.

## Passes on base

passes on base: wet powders: damp sand tipped into an empty beaker is drawn damp from its first frame, never dry and then darkening (Stage 1753): they hold Stage 1753's law of smoothness, unchanged here; only their rows are read from the sand instead of Grand Isle's written in, so they pass with either sand

passes on base: wet powders: a damp heap tipped out whole goes as damp as it was, never darkening as it leaves (Stage 1753): they hold Stage 1753's law of smoothness, unchanged here; only their rows are read from the sand instead of Grand Isle's written in, so they pass with either sand

passes on base: wet powders: a lump of quartz tipped out of water goes as wet as it lay, never dry at once (Stage 1753): they hold Stage 1753's law of smoothness, unchanged here; only their rows are read from the sand instead of Grand Isle's written in, so they pass with either sand

passes on base: wet powders: two damp pieces of quartz tipped out go as damp as they lay, never wetter at once (Stage 1753): they hold Stage 1753's law of smoothness, unchanged here; only their rows are read from the sand instead of Grand Isle's written in, so they pass with either sand
