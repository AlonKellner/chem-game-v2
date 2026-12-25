# Stage 1417: the ARM pace ratios made again

Tooling; no behaviour, no record, no limit moves. `tools/ci/pace_arm.json` written by Stage 1317's command
(`tools/pace_arm.py ratios --write`), the median over main's five newest tips counted on both machines.

Stage 1287 (09:30 UTC, 2026-12-25) made spectra cheaper: on the Mac 174.8 to 96.7 million instructions (`work_all`), and by more
on the ARM runner. Its ratio, made at 04:30, was left 0.777 where the machines now read 0.627, so a branch or main could grow
dearer there by 12 to 24 %, by the figure, before its count over the ratio passed the record as it should. The Mac's own hold was not affected.

What moved by over 1 %, as the command said it:

```
pace_arm: of d5a87a771, a01ebe8a8, 74260ca34, 5ef32dab2, e1969808f
  boiling: work_all 0.9059 -> 0.8928, x100_work_all 0.9098 -> 0.8978
  boyle: work_all 0.8274 -> 0.801, work_most 0.8271 -> 0.8053, x100_work_all 0.8261 -> 0.8121, x100_work_most 0.8627 -> 0.8533
  carbonate: work_all 0.8404 -> 0.8317, work_most 0.8288 -> 0.8376, x100_work_most 0.8247 -> 0.8355
  hydrate: work_all 0.8443 -> 0.8299
  oxygen_chlorate: work_all 0.8542 -> 0.8442
  rate: x100_work_most 0.9455 -> 0.9572
  sedimentation_velocity: work_most 0.938 -> 0.9479, x100_work_all 0.9248 -> 0.9484, x100_work_most 0.9047 -> 0.9281
  separate: work_most 0.932 -> 0.9216
  settle_or_spin: work_most 0.93 -> 0.9177, x100_work_most 0.9334 -> 0.9122
  spectra: work_all 0.7773 -> 0.6265, work_most 0.8204 -> 0.7309, x100_work_all 0.7086 -> 0.594, x100_work_most 0.7169 -> 0.5895
  spin_law: work_most 0.9276 -> 0.9176, x100_work_most 0.9231 -> 0.9033
  standardise: work_most 0.9135 -> 0.9241
```

## The ratios that rose

A higher ratio makes the ARM check that much more lenient. Four experiments rose by over 1 %:

| Experiment | Figure | Before | Now | Rise |
|---|---|---|---|---|
| sedimentation_velocity | x100_work_most | 0.9047 | 0.9281 | 2.6 % |
| sedimentation_velocity | x100_work_all | 0.9248 | 0.9484 | 2.6 % |
| sedimentation_velocity | work_most | 0.9380 | 0.9479 | 1.1 % |
| carbonate | x100_work_most | 0.8247 | 0.8355 | 1.3 % |
| carbonate | work_most | 0.8288 | 0.8376 | 1.1 % |
| rate | x100_work_most | 0.9455 | 0.9572 | 1.2 % |
| standardise | work_most | 0.9135 | 0.9241 | 1.2 % |

Of all 416 figures 87 rose, the others of these by 0.7 % at most, and 247 fell. They are kept as measured (the inbox,
2026-12-25): a ratio is the instrument's calibration, not a limit, and the Mac's ceilings are unchanged; putting back only
those that rose would be choosing by the numbers.

Rules for the next remake (the inbox, 2026-12-25): from measurements on main alone, never on a branch that changes pace (the
command reads main's tips only, `pairs_of_main`); a ratio that would rise by over 5 % is asked of the inbox first.

Test: `pace_arm.py --self-test` (the table's making), and the branch's own pace check on the ARM runner wherever a change can
move a count.
