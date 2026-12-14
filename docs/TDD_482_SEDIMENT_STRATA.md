# TDD 482: a sediment poured from its top, settled graded

T-LIQ-20, part 3 (GAME_SPEC §11 A sediment poured from its top, settled graded). Stage 473 kept what lies as strata,
Stage 476 gave each its own solids and colour, picture only: "the lab's pour takes the vessel's mix". This stage is
the lab's half: a hand's pour runs the top stratum first, and what settles out of a liquid lies graded by fall.

The stage began as a parallel build of the whole of T-LIQ-20 (its own strata model and picture), started before 473
and 476 were seen in the train. The user had it rebuilt on them (2026-12-14, "Rebuild on 473/476"): only the kernel's
drain and what 473/476 lacked are kept here. The parallel build is on the branch `stage-482-dup`, for the record.

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What 473/476 hold and lack; the user's choices (graded by fall speed; one cell, strata follow) | done |
| 1 | The kernel: a drain's solids each by itself, up to what it is given (`Edge::solids_from`) | done |
| 2 | The lab: a hand's pour gives its drain the top stratum's quanta; arrivals graded by flux; the least neighbours joined | done |
| 3 | Records (the commit gate's sessions and goldens as they were), the look | done: signed off by the user, 2026-12-14 |

## Phase 0: what 473/476 hold and lack

- **Strata** (`Item::strata`, bottom first; each `{m3, u, slope, rain, solids}`): held to the cell by `follow_strata`
  after each step. A solid the cell holds less of than the strata leaves the strata from the top down, so anything
  that takes the top stratum's solids from the cell strips them off the top: no second bookkeeping.
- **A pour** took solids from the cell as one mix (`drain_liquids`: each solid at its share of all of them). Nothing
  took the top first.
- **An arrival** (what newly lies) was made of what was held up, each solid in its share of that: a coarse and a fine
  solid stirred up together lay as one mixed stratum, however differently they fall.

## Phase 1: the kernel (GAME_SPEC §4.3, §6)

`Edge::solids_from` (by species index, quanta; empty: as before) and `World::set_drain_from` (an open drain's only;
refused mid-step). In `drain_liquids`, a solid's "runs by itself" amount is `min(solids_from[s], amount)` where a list
is given (none past its end), and what rests on the lip counts those. Each solid moves its carried share as before,
plus its given quanta at the share of the step the weir passes (`own`); never more than the cell holds. Saved as the
edge's `solids_from` where given (digested: a hand's pour of a sediment of one solid gives none, so no digest moves
where none is poured). Test: `test_phase.cpp` (malachite over copper oxide: given malachite only, the oxide stays;
given more than there is, at most what is there; none given, the mix as before).

## Phase 2: the lab

- **The top first** (`runs_first`): where a vessel's strata hold more than one solid, the top stratum's solids, each in
  quanta (rounded, at least one), go in the hand's pour's `Outflow::first`; `aired` gives them to the exits drain
  each step (and clears a list once none is given). The top stratum's species leave; `follow_strata` takes them off the
  top; the next step gives the next stratum.
- **Graded** (`graded`, `falls_of`): an arrival out of a liquid, less than all that is held up, is apportioned by each
  solid's flux, its volume held up times its own fall: a grain's Stokes-to-Ferguson–Church fall where it does not
  stick (`flocs::sticks`), its flocs' fall where it does (a floc no wider than its grain: the grain's), a lump at once;
  a solid that runs out leaves the rest to the others; what falls by none comes last, in proportion. The arrival's
  total is Stage 316's, as before.
- **Two mixes of the same solids** are one stratum while each solid's share of them is within `ALIKE_SHARE` (0.25) of
  the other's; a graded settling's shares drift, so it lays strata.
- **Past `STRATA_MOST`** (8), the two neighbours least between them join, as the greater of them lies (473 joined the
  lowest two, level): a slowing swirl's tea leaves and its rain leave thin deposits turn about, and the lowest-two rule
  merged a graded bed's base back into one mix.

## Measured

- **Dry, tipped**: copper oxide 20 g (2000 grains) set out, malachite 5 g tipped on it: two strata, malachite on top.
  At full tilt, as the first milligram of oxide leaves, the malachite left is 0 g of 5. Everything is poured at the end
  (25 g, to 1e-3).
- **Under water** (60 g): the water first (Stage 475), then the malachite, then the oxide: 6.6e-10 g of malachite left
  as the oxide begins.
- **Graded**: 2 g of copper oxide (5000 grains, 0.49 mm, 15 cm/s) and 2 g of malachite (7.6 million grains, 51 µm,
  3.6 mm/s, 2 % of it sticking) in 100 g of water, stirred a minute and left: the bottom stratum 0.317 cm³ of copper
  oxide with 0.064 of malachite (83 % oxide), the malachite's strata over it.
- **When fines floc they do not grade**: the same with malachite at 10 µm (94 % sticking) makes 1 mm flocs falling
  1.7 cm/s, as fast as the oxide's 85 µm grains (1.6 cm/s): one mixed stratum, as it should be.

## Records

The commit gate's sessions and goldens are unchanged: no session pours a sediment of more than one solid by hand.
The experiments' golden records and times were sent to the runners (verify-check, times-check); GitHub's API limit
held their outcome at the sign-off, and the train's gate holds them.

## Open

- A script's `pour` (an amount, decanted) moves liquid only, as before; a decant by script taking the top stratum is
  not this stage's.
- The pour's head and the bar's bed are the whole bed's (Stage 475): the top stratum runs first, but over the lip at
  the whole heap's height.
- A slowing swirl's tea leaves leave thin point and rain deposits turn about (Stage 473): they are the ones joined past
  eight.
- Each stratum's own packing and grain size (T-SEP-12).
