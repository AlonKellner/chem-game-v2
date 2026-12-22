# TDD 680: the pace Stage 591 cost, won back (Stage 680)

Stage 591 made a vessel's wall three cells and a profile. Its own cost was measured on the demo alone (653: 26 % more
instructions a step). The dev cycle's Stage 676 then counted the instructions of all 72 paced experiments, before 591
and after: 31 of them were over a quarter dearer, ten over twice. The inbox, on the user's behalf (2026-12-21): win it
back with every digest as it is, in parts; the first two as this stage, the third (the dew's empty knots) apart.

**Status: built** (every digest as it was: §3).

| Phase | What | Status |
|---|---|---|
| 680.1 | A bounded profile reads each height once (lab, `wall_profile.cpp`) | Done (§1) |
| 680.2 | A kept vessel's radii worked out once (lab, `glassware.cpp`) | Done (§2) |
| 680.3 | Every digest compared; the cost before 591, with it and now | Done (§3, §4) |

## 1. A height read once

Where a wall's cells would take its profile past what its glass touches (591's WP3), `Profile::bound` tries up to some
twenty ramps, and for each finds two sums and eight pulls by Simpson's rule. Each of those ten read every height afresh:
its piece searched for, that piece's constants worked out again (three exponentials and a division), two exponentials
more for the height, all through a `std::function`.

Now a piece's constants are kept in it once it is solved; each height's clamped temperature is read once and kept for
the parts the next ramp leaves as they are; and the five sums of a cell are made together over them, each term for term
as before. On 300,000 walls drawn at random (one to seven stretches, 188,403 of them bounded) the old code and the new
gave the same bits at every height, mean, integral and source read; a bounded wall took 22 us for 168.

## 2. A radius worked out once

A vessel's radius at a height is a search along its outline, 80 halvings of it. Five parts of a step asked it, at much
the same heights step after step (the walls' cuts and middles, their profile's, their exchanges', a flame's reach, the
knots'). A vessel `glass::find` keeps never changes shape, so each thread keeps the last answers (4096, a slot by the
vessel, its side and the height). The search itself ends where its halvings can no longer move it, as Stage 312's own
does. Its test: a kept vessel against a copy of it, for which nothing is kept, at 12,000 heights, bit for bit.

## 3. The digests

Every verify record (93, the 72 experiments' sessions and their parts) was played again on 680 against the records 670
leaves (`chem_tool verify ID --check bench/verify`, on the runners: run 50889487445, six shards, 99 minutes): every one
held, digest for digest ("strict: ok"). Parts 1 and 2 change no reading and no state: they work out once what was
worked out again each step.

## 4. The cost

The instructions of the 72 paced experiments, counted for six builds: the one before 591, 591, and with 653, 663, 670
and this stage each added. Counts, not times: they repeat. Four counts an experiment: its whole play and its dearest
frame, each at the usual step and at the 100x step's cap. Each is over the same count before 591; the mean of the 72 is
the geometric one.

| Build | The whole play | At 100x | The dearest frame | At 100x | Over a quarter dearer, by any count | Over twice |
|---|---|---|---|---|---|---|
| 591 | 1.12 | 1.20 | 1.23 | 1.29 | 31 | 10 |
| 653 | 1.08 | 1.15 | 1.18 | 1.23 | 28 | 9 |
| 663 | 1.04 | 1.10 | 1.10 | 1.15 | 21 | 5 |
| 670 | 1.04 | 1.10 | 1.10 | 1.15 | 21 | 5 |
| **680** | **0.90** | **0.93** | **0.90** | **0.95** | **1** | **0** |

- **62 of the 72 plays cost less than before 591**, ten more. The dearest of those ten: rates 1.12, magnesium_oxide
  1.07, hydrate and solution_heat 1.06, carbonate 1.05; the other five within 0.02. The cheapest: vinegar and titration
  0.64, titration_curve 0.66, redox_titration 0.68. What is asked over and over (§2) was dear before 591 too.
- **What 663 adds**: nothing; it takes 4 % off the whole plays (charles 0.81 of what it was, manometer 0.82). Two cost
  more: quota 1.03 (1.06 its dearest frame), rate 1.02.
- **What 670 adds**: nothing on the whole (alum 0.97, heating_curve 1.02); the most by any count is mixtures' 1.06.
- **What this stage takes off**: 14 % of a play, 15 % at 100x; manometer to 0.60, charles 0.63, spectra and divider
  next to nothing.
- **specific_heat stays over a quarter: 1.42**, its dearest frame at 100x (its whole play is 0.98). Why is not known:
  more steps in that frame is suspected, and is part 3's to check, with the dew's empty knots.

The 31 that 591 made over a quarter dearer, by the dearest of the four counts; last, the whole play now:

| Experiment | 591 | 653 | 663 | 670 | 680 | 680, the whole play |
|---|---|---|---|---|---|---|
| carbonate | 3.07 | 2.95 | 2.47 | 2.48 | 1.05 | 1.05 |
| hydrate | 2.89 | 2.77 | 2.34 | 2.35 | 1.06 | 1.06 |
| charles | 2.79 | 2.74 | 1.98 | 1.97 | 0.92 | 0.92 |
| boyle | 2.79 | 2.72 | 2.23 | 2.23 | 0.98 | 0.88 |
| mountain | 2.63 | 2.61 | 1.95 | 1.95 | 0.89 | 0.87 |
| specific_heat | 2.62 | 2.56 | 2.05 | 2.05 | 1.42 | 0.98 |
| crystal_violet | 2.53 | 2.45 | 1.88 | 1.88 | 1.06 | 0.97 |
| magnesium_oxide | 2.32 | 2.17 | 2.17 | 2.17 | 1.14 | 1.07 |
| mixtures | 2.05 | 2.03 | 1.37 | 1.45 | 0.90 | 0.79 |
| demo | 2.01 | 1.94 | 1.45 | 1.45 | 0.95 | 0.88 |
| standard | 1.97 | 1.89 | 1.52 | 1.52 | 0.98 | 0.82 |
| manometer | 1.97 | 1.95 | 1.60 | 1.60 | 0.96 | 0.96 |
| boiling | 1.97 | 1.94 | 1.50 | 1.50 | 0.92 | 0.88 |
| solution_heat | 1.90 | 1.84 | 1.55 | 1.55 | 1.09 | 1.06 |
| neutralisation | 1.71 | 1.67 | 1.31 | 1.31 | 0.89 | 0.88 |
| vapour | 1.62 | 1.60 | 1.15 | 1.15 | 0.96 | 0.86 |
| freezing_point | 1.58 | 1.52 | 1.31 | 1.33 | 1.00 | 0.93 |
| iodine_clock | 1.58 | 1.52 | 1.26 | 1.26 | 1.05 | 0.94 |
| activity_series | 1.55 | 1.42 | 1.34 | 1.34 | 1.07 | 0.98 |
| buffer | 1.55 | 1.47 | 1.26 | 1.26 | 0.94 | 0.81 |
| lechatelier | 1.50 | 1.44 | 1.22 | 1.22 | 0.91 | 0.90 |
| rates | 1.49 | 1.41 | 1.34 | 1.34 | 1.16 | 1.12 |
| combustion | 1.45 | 1.41 | 1.21 | 1.20 | 1.01 | 0.97 |
| rate | 1.36 | 1.33 | 1.25 | 1.25 | 1.00 | 0.97 |
| seed | 1.35 | 1.30 | 1.22 | 1.22 | 1.02 | 0.96 |
| qualitative | 1.35 | 1.31 | 1.15 | 1.15 | 0.93 | 0.89 |
| fizz | 1.35 | 1.29 | 1.22 | 1.22 | 1.03 | 0.99 |
| standardise | 1.32 | 1.25 | 1.13 | 1.13 | 0.95 | 0.80 |
| ammine | 1.31 | 1.26 | 1.27 | 1.31 | 1.10 | 0.98 |
| separate | 1.31 | 1.23 | 1.19 | 1.19 | 1.03 | 0.92 |
| quota | 1.28 | 1.20 | 1.20 | 1.20 | 1.08 | 0.98 |
