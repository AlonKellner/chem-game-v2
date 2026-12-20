# Stage 579: a change on a vessel is the vessel's, not a rod's across it (main's verification, SM1)

Main's daily smoothness walk (SM1, `smooth.yml`) failed on 2026-12-18 at 8b0517353 with 76 rows new or worse in 27
experiments, where on 2026-12-17 at c87b25665 it had 5. Most of them were "the screen's own": a change the walk found and
could not name.

| Phase | What | Status |
|---|---|---|
| 579.1 | Why the rows are new | Done (§1) |
| 579.2 | The body a change lies on, by its shape | Done (§2) |
| 579.3 | Every experiment walked again: what stays new | Done (§3) |
| 579.4 | A keys way under the sanitizers: an hour | Done (§4) |
| 579.5 | The record made again | Done (§5): all, with the user's approval |

## 1. Why the rows are new

The walk names a change by the body at its hottest tile's point, the smallest whose rectangle holds it
(`smooth.cpp`'s `body_at`), and that body by the item it is (`chem_tool smooth`'s `named`); a body no item is, is
"the screen's own". In heating_curve, walked on this machine at main (110 s), the record's rows on the ice
("Stir it": by 18.4, 3 tiles; "The first plateau": by 26.9, 9 tiles) came back as the screen's own, by the same: the
bodies at their points were bars (form 4) of 126 by 139 and 30 by 106 pixels and a slab of 164 by 8, none an item. A
bar's rectangle is its line's: a stirring rod or a tripod's leg across a vessel has a rectangle over most of the vessel
and smaller than it. Stage 547 (landed 2026-12-17, in the window) draws a tripod's legs as they unfold, bars across the
vessel on it.

## 2. The body a change lies on, by its shape

`body_at` holds a bar to where it lies: within half its width of its line, and a pixel more, as the pass draws it
(`thing_at`). Test: `smooth: a change in a beaker a rod lies across is the beaker's, where the rod's rectangle holds
the most of it (Stage 579)` (fails without it: body 1, the rod). heating_curve walked again: steps 11 and 12 are the
ice's as recorded; step 3's 21 tiles are the cubes' (the record's screen's own).

## 3. Every experiment walked again

All 90 experiments walked on the runners with §2 (2026-12-18/19; six of the first run's eight shards lost to GitHub's
outage at 20:07 UTC and walked again). Against the record: 105 rows are only renamed or merged (a row the record had as
the screen's own, by the same, now its item's: `partial_molar_volume`'s "to the mark", 132.8 on 46 tiles, is the water's;
or one split into its items' rows, each under the record's own). 45 rows are new or worse and were so in main's own
walk before §2, on stages landed 2026-12-17 (main's walk of that day had 5, alum's and copper_cycle's):

- alum WORSE step 18 (Until it has run through) crucible: by 19.1, 2 tiles; record 10.2, 2 tiles
- freezing_point NEW step 14 (Frozen) water: by 11.2, 2 tiles
- copper_cycle WORSE step 5 (Burner off) the screen's own: by 61.4, 1 tiles; record 33.3, 1 tiles
- copper_cycle NEW step 6 (Sulfuric acid) beaker: by 72.9, 3 tiles
- precipitate NEW step 8 (The goal) beaker: by 59, 3 tiles
- freezing_ideal NEW step 8 (Below 0 C, still liquid) water, the real lab: by 8.7, 2 tiles
- galvanic_cell WORSE step 3 (Join the two solutions) zinc_beaker: by 30.9, 41 tiles; record 10.9, 1 tiles
- galvanic_cell NEW step 4 (Read it) the screen's own: by 18.7, 20 tiles
- quota NEW step 13 (The crystals onto the paper) the screen's own: by 62.1, 2 tiles
- quota WORSE step 15 (Into the dish) funnel: by 141.8, 19 tiles; record 10.8, 19 tiles
- heating_curve NEW step 10 (Ice warming) ice: by 7.8, 2 tiles
- heating_curve NEW step 13 (The rise, and the second plateau) ice: by 16.2, 6 tiles
- heating_curve WORSE step 14 (The burner off) the screen's own: by 64.1, 5 tiles; record 38.6, 4 tiles
- demo NEW step 17 (Wait for the oxide to dissolve) flask: by 21.5, 2 tiles
- demo NEW step 21 (Under the outlet) beaker: by 25.9, 1 tiles
- demo NEW step 31 (Boil it down, not dry) flask: by 32.8, 2 tiles
- demo NEW step 36 (Pour off the liquor) flask: by 57.9, 19 tiles
- demo NEW step 36 (Pour off the liquor) waste: by 29.4, 1 tiles
- demo NEW step 37 (Hand in the water) beaker: by 34, 1 tiles
- demo NEW step 39 (The goal) the screen's own: by 78.1, 2 tiles
- specific_heat WORSE step 6 (Mixed in the cup) cylinder: by 123.2, 24 tiles; record 9.7, 24 tiles
- specific_heat WORSE step 8 (The mixture's temperature) cup: by 36.5, 2 tiles; record 11.9, 1 tiles
- vacuum WORSE step 15 (Until the stopper pops) the screen's own: by 6.4, 255 tiles; record 61.6, 2 tiles
- iodine_clock NEW step 13 (Run D: pour, start the clock) c1: by 18.4, 3 tiles
- solubility NEW step 4 (Its temperature, and its solubility) the screen's own: by 63.1, 4 tiles
- solubility NEW step 7 (Its temperature, and its solubility) b6: by 27.7, 2 tiles
- solubility NEW step 7 (Its temperature, and its solubility) the screen's own: by 67.3, 4 tiles
- solubility NEW step 10 (Its temperature, and its solubility) b7: by 8.6, 2 tiles
- solubility NEW step 10 (Its temperature, and its solubility) the screen's own: by 38.6, 2 tiles
- solubility NEW step 12 (Until the last crystal goes) b5: by 45.2, 3 tiles
- solubility NEW step 12 (Until the last crystal goes) b6: by 43.3, 4 tiles
- solubility NEW step 12 (Until the last crystal goes) b7: by 37.6, 4 tiles
- solubility NEW step 13 (Its temperature, and its solubility) the screen's own: by 27.2, 2 tiles
- mixtures WORSE step 4 (Stand the ethanol in the bath) the screen's own: by 41.9, 30 tiles; record 10.2, 30 tiles
- mixtures WORSE step 5 (Stand the 50 % mixture in it) the screen's own: by 40.9, 30 tiles; record 10.2, 29 tiles
- mixtures WORSE step 6 (And the 20 % mixture) the screen's own: by 51.1, 31 tiles; record 10.2, 31 tiles
- mixtures NEW step 11 (The ethanol boils) ethanol: by 21, 8 tiles
- mixtures WORSE step 13 (The burner off) the screen's own: by 63.5, 6 tiles; record 42.4, 6 tiles
- magnesium_oxide WORSE step 2 (Weighed empty) the screen's own: by 68.7, 4 tiles; record 29.4, 9 tiles
- magnesium_oxide WORSE step 20 (Weighed with the oxide) the screen's own: by 68.7, 4 tiles; record 25.7, 8 tiles
- dumas WORSE step 11 (The vapour's temperature) flask: by 94.1, 16 tiles; record 65.1, 18 tiles
- dumas NEW step 12 (Out of the bath) bath: by 10.2, 9 tiles
- dumas WORSE step 12 (Out of the bath) flask: by 94, 15 tiles; record 49.4, 18 tiles
- partial_molar_volume NEW step 7 (The goal) flask: by 9.3, 5 tiles
- hydrate NEW step 2 (Tare) dish: by 29.2, 1 tiles

## 4. A keys way under the sanitizers: an hour

Main's sanitizers (2026-12-18, 5a8aeba29) failed one entry: `verify_keys.hydrogen_volume`, past its 900 s. It is the same
work as where it passed (466ede7da): 1.0272 and 1.0285 million million instructions, 73 and 78 s in the release tree;
under the sanitizers alone on a runner 705 s, past 900 on a shard beside others. A keys way's TIMEOUT is 900 s in the
release tree (one that never ends fails, not a runner held) and an hour under the sanitizers (ten to thirty times, Stage
363).

## 5. The record made again (the user, 2026-12-19)

The user chose to record every row, the 45 of §3 too, so main's walk is green and catches what comes next
(`smooth_record.py write --approved` over the 90 walks; it then checks with none new or worse). Each of §3's rows stays
Open, for a stage that mends its family:

- **Weighings and the menu's pour** (magnesium_oxide 2 and 20, hydrate 2, specific_heat 8): Stage 557, open (a balance
  glides under what stands on it; the menu's pour is seen running).
- **A vessel stood in a bath or taken out of it** (mixtures 4 to 6, dumas 11 and 12, specific_heat 6): the bath's
  liquid drawn anew at once.
- **The burner off** (heating_curve 14, mixtures 13, copper_cycle 5): the flame or the gauze's glow gone in a frame.
- **Solids that dissolve or come out** (solubility's nine, demo 17, 31, 36, quota 13 and 15, precipitate 8,
  copper_cycle 6): since Stage 563's salts.
- **Ice** (heating_curve 10 and 13, freezing_point 14, freezing_ideal 8) and the rest (alum 18, galvanic_cell 3 and 4,
  vacuum 15, iodine_clock 13, demo 21, 37, 39, partial_molar_volume 7).
