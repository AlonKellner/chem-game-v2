# TDD 1426: A bed's strata keep their grains (Stage 1426)

GAME_SPEC §11 (A sediment as strata, Stage 473; Each deposit its own packing, Stage 500). Found while walking the user's
nickel bottle for Stage 1413 (their look at Stage 1196's nickel crystals, 2026-12-25, Stage 1358's save); put in the error
ledger at Chem's ask, and taken next, ahead of new work, because it reaches the bed's packing.

## 1. The fault

The bottle's nickel sulfate monohydrate comes to lie in strata. The kernel counts its grains (its grades); the strata keep
theirs (`Stratum::Solid::grains`, saved). Each step a few more grains come to lie than the kernel's count has
(some 0.00011 of a grain a step, over a count near 1). `follow_strata` takes the excess "from the strata that lost
some, top down, then from any", each to a billionth of what it held (`grains × (1 − 1e-9)`). The deepest stratum holds
most of them, and every stratum over it was cut to a billionth of its grains a step: in a minute, 1e-300 grains in 0.12
cm3, a grain size of 1e100 µm, then infinite. That size feeds each stratum's packing (`mix_of`, `pack_strata`), so the
bed's height and drain, and the saves hold it.

Read with probes, since taken out: one stratum of 2 to 16 µm grains from lab 1107 s; the first ruined stratum at lab
1176.97 s, as the crystals that had settled landed at once (the fault Stage 1413 mends).

## 2. The rule

What the strata hold of a solid over its count is taken in two parts:

- **From a stratum that lost some** of that solid (dissolved, reacted): no more than the share of its grains that went
  with it, its share of them as of its volume. All of them go with the last of it, as before.
- **The rest from every stratum alike**, by its grains: each keeps the same share of its own.

Strata in proportion keep their sizes against one another; none is emptied of grains while it holds a volume.

## 3. Test

`test_nickel_strata_grains.cpp`, from a resume point of the user's play at lab 1170 s (`native/tests/data/nickel_grains_1170.json`, one stratum of 15 µm
grains), made from their save on main. It is played at a person's pace, frames of 1/60 s, to lab 1260 s, a minute and a half past the landing.
Every stratum's grain must be finite and no wider than the bottle's floor (7.2 cm), a limit set before the numbers were read.

| | strata seen | wider than the floor | the widest |
|---|---|---|---|
| main (branch `stage-1426-before`) | 38,551 | 28,613 (the first at lab 1176.97 s, 20 m) | infinite |
| with the rule | 15,570 | 0 | 18.9 mm |

Fewer strata are seen with the rule: like neighbours (the same solids, arrival and slope) are one, and strata whose
grains no longer differ by billions are alike.

## 4. Records

The commit gate compared its digests on bf4c41927: none moved. At Chem's ask, the 29 experiments that hold most of the
crystallising beds and settling precipitates were made again on the runners (`make verify-record`, on main 2d4ae6d7e
merged): 26 records were written again and **no reading moved beyond its resolution**.

- **19 move with main alone**, the same bytes on Stage 1413's branch (another change, an earlier main): antacid,
  batch_settling, battery, crystal_violet, dumas, electroplating, emulsion, entropy (and its readings), extraction,
  flames, hydrogen_volume, iodine_clock, ksp, peroxide, separating_funnel, size_by_settling, soap, spin_law, triiodide.
  Every one differs from main's record from its first step.
- **6 differ from 1413's** at the step where a precipitate comes out and lies: activity_series, ammine, copper_cycle,
  gravimetric, hardness, sulfate. Which of the two stages (or the later main) moves each is not told apart: neither
  reading moved beyond its resolution.
- alum's and solubility's records are unchanged here; their points (the Mac's) are kept.
