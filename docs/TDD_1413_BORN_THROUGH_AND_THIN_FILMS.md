# TDD 1413: Crystals born through the liquid, and a film's bubbles thinned out (Stage 1413)

GAME_SPEC §6 (A settling suspension, Stage 316; Sizes settling, Stage 513), §11 (boiling's bubbles, Stage 45; the thin film,
Stage 1192), §18 SM1. Found in the user's own play: their look at Stage 1196's nickel crystals, 2026-12-25 (Stage 1358's save).
Torch walked the first jump as its own (the flame's); naming its bodies showed the bottle, and handed it to Sep.

## 1. The faults

A bottle of nickel sulfate solution boils down on a burner. Walked for SM1 at a person's pace (frames of 1/60 s), the bottle
("green", its body 6 or 10 by the scene) jumped twice. Each was read frame by frame, with probes since taken out.

- **Lab 1177.5 s, 4 tiles at its foot** (`STANDS|HOLDS|SHAPED|DRAWN`). Crystals were coming out of the liquid every step, as
  the cloud before them settled. What a step makes counted as held up, but in the cloud's own band: its top stayed where it
  was. That band was a sliver at the floor by then. The new crystals packed into it, and their share reached the band's
  gel point: everything held up lay down at once. For one step nothing was held up (`suspended` 0.0042, then 0, then
  0.0087), the haze by height went with it (its flag 2.04, then 0, then 2.04), and the next step's cloud was the whole
  liquid (0.026 mL, then 36.5 mL).
- **Lab 1319.0 s, 23 tiles over its liquid.** Stage 1192 boils no departing bubbles from a film of water shallower than a
  bubble is wide (d0, here 2.32 mm over the floor's 40.2 cm2, 9.31 mL). The bottle's lowest layer crossed it, and in one
  frame its bubbles were gone: their column's end went from 0.388 cm to 0, its bubbles a second from 31 to 0.

## 2. The rules

- **Born through the liquid** (`Lab::Impl::born_through`, after each step, beside `follow_grown`). What came out of the
  liquid in the step (`came_out_m3`, its sinking solids' share) was born through it, not in its cloud. A cloud let go is
  that much younger: its top goes that share of the way to the level, as Stage 513's clock is made younger for a cloud of
  several sizes. Mass is unchanged: only where the cloud stands. With no cloud, what is born is already a cloud through
  the whole liquid (`zones_of`). A cloud of several sizes keeps its own clock (untouched).
- **A film's bubbles** (`bubbles::boil`). Of each bubble, the share its film holds: a sphere resting on the floor, under a
  height x of its diameter, holds x²(3 − 2x) of itself. That share of the boil leaves as departing bubbles; the rest of
  the vapour leaves through the surface the bubble breaks as it grows. It is 1 at a film of a bubble's width, as before,
  and goes to nothing smoothly as the film thins. Stage 1192's dry salts are kept: a film that makes under one bubble a
  second makes none.

## 3. Test

`test_nickel_jumps.cpp`, two cases, each from a resume point of the user's play (`native/tests/data/nickel_point_1176.json`,
lab 1176.0 s, and `nickel_point_1317.json`, lab 1317.5 s), made from their save on main (Stage 1358's
`nickel_crystals_specks.json`). Each is walked for SM1 three seconds at a person's pace, frames of 1/60 s; nothing may be
found, and the lab may not stop.

| | lab 1176 to 1179 s | lab 1317.5 to 1320.5 s |
|---|---|---|
| main (branch `stage-1413-before`, run 51832890187) | 1 found: lab 1177.54 s, 4 tiles at 416,544 | 1 found: lab 1318.99 s, 23 tiles at 608,512 |
| with the rules (run 51832886127) | 0 found | 0 found |

## 4. Not in this stage

- **A bed stratum's grains** (Stage 1426, next): in the same bottle, a stratum's grain count falls a billionfold a step
  (`lab_pouring.cpp`, the rescale to the widest classes), its grain size to infinity and back. It feeds the strata's packing.
- **The specks over the bottle** (Screen) and the bubble's top at the swollen surface (Wall's 1357, held by 1358).

## 5. Records

The commit gate compared 74 experiments' digests on b488dacc9: none moved. At Chem's ask, the 29 that hold most of the
crystals and settling precipitates were made again on the runners (`make verify-record`, run 51836813503, on main
da959a7ec merged): 27 records were written again and **no reading moved beyond its resolution**.

- **19 move with main alone**, the same bytes on Stage 1426's branch (another change, a later main): antacid,
  batch_settling, battery, crystal_violet, dumas, electroplating, emulsion, entropy (and its readings), extraction,
  flames, hydrogen_volume, iodine_clock, ksp, peroxide, separating_funnel, size_by_settling, soap, spin_law, triiodide.
  Every one differs from main's record from its first step, before anything boils or comes out.
- **7 move by a precipitate's birth** (they differ from 1426's at the step where one comes out, and from main's at the
  first): activity_series (step 7, what comes out), alum (step 17, washed again: its one moved line), ammine (step 14),
  copper_cycle (step 2, base in excess), gravimetric (step 6, silver nitrate in excess), hardness (step 4, the buffer),
  sulfate (step 6, barium chloride in excess). `born_through` moves a settling cloud's top as its precipitate comes out.
- solubility's record is unchanged; its points and alum's (the Mac's) are kept: "the record's kept" for solubility,
  alum's chosen again by the runners' second run.
