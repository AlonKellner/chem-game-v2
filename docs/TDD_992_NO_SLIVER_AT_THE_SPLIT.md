# TDD 992: No sliver of wall at the split (Stage 992)

## Why

Stage 830's random play (`test_syringe_lab.cpp`, seed 12, step 1308) stopped on WP1: the heat along a syringe's glass
parted at the split by 1.32e-12 W, over its limit of 1e-12 W. The gap was the same read from 1e-12 to 1e-6 m off the split,
so it was no rounding of the reading. The profile's pieces said what it was: between the wet stretch and the dry one lay a
third, 3.95e-14 m long.

`Profile`'s constructor adds the segments' lengths up its wall and cuts the segment the split falls in. The sum rounds, and
where it fell short of the split the dry segment was cut again, a sliver below its end. Being under the split, the sliver
took the wet cell's source with the dry stretch's surroundings (its far at 255.7 K, the room at 293.15 K). What it then
exchanged, 0.8712 W/(m K) x 3.95e-14 m x 38.28 K, is the 1.318e-12 W.

**What it did besides**: `admittance_w_k`, the glass's own conductance at a junction, takes the larger of `m` and one over
the length for each piece that meets there, so the sliver made it 7.3e9 W/K where the glass passes some 0.02 to 0.04. Stage
663's `lambda = (q / g)^2 / 4` was then nought: the junction had the bare ratio of heat to difference again, with its pole
where the two means meet, which Stage 663 had taken away.

How often, counted on Stage 830's build in the experiments' pace runs: 1,560 of `syringes`' 4,662 profiles, 896 of
`charles`' 16,923; none in `kc`, `beer`, `capillary`, `vapour`,
`heating_curve`, `henry`, `rate` and `specific_heat`.

## What changes

A split within 1e-12 m of a segment's end (`admittance_w_k`'s own tolerance) is that end. WP1's limit stays as it was.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The test, red: a split 4e-14 and 9e-13 m either side of a stretch's end; 16 checks fail (7.2e9 against 0.0357 W/K) | done |
| 2 | The snap; `test_wall_profile.cpp`'s 13 cases green | done |
| 3 | The records made again, and what moved | done: 33 of 101 experiments' digests moved, and no reading by its instrument's resolution (113,455 read) |

## What it costs

`charles`: 531 steps, 78 in its worst sample (the record 523 and 74), and at 100x 143 and 37 (180 and 40). `syringes` as
its record: 317 and 65, 62 and 14. No pace record is made again.
