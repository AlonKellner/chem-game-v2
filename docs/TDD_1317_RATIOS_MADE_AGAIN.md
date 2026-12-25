# TDD 1317: the ARM pace ratios made again

Tooling only: no behaviour of the lab, no record and no limit moves.

A branch's pace is held in its gate on GitHub's ARM runner (Stage 1118): ARM's count is divided by a ratio, ARM's to the Mac's, and
the result is held to `data/pace.json`. The ratios were counted on 12-23 (Stage 997). The code has moved since, and with it how much
dearer one machine finds it than the other. Watch saw `sedimentation_velocity` called dearer on main itself: its 100x `work_most` has a
ratio of 0.905 since Stage 1041, the table said 0.866, so ARM read 1.278 of the record where the Mac reads 1.224 (the limit is 1.25).
`effusion` and `oxygen_chlorate` had no ratio, and were held to nothing.

`pace_arm.py ratios` takes main's newest five tips that both the Mac's hold and `pace-arm.yml` have counted, and gives each figure the
median of its five ratios. A median, as one count in some tens reads 3 to 5 % off on either machine (`boiling_point`). A figure with
fewer than three pairs keeps what it had: the long experiments and the parts, which the Mac's hold of main does not count.

How far ARM's count over its ratio is from the Mac's own, on the 9 tips before those five, which the new table was not made from:

| table | figures | median | 95 in 100 within | most |
|---|---|---|---|---|
| Stage 997's | 3024 | 0.37 % | 4.45 % | 7.7 % |
| this one | 3028 | 0.13 % | 1.27 % | 7.2 % |

A ratio that rises lets ARM's count be that much higher, one that falls holds it closer: both to what the Mac would say.

| Phase | What | Test |
|---|---|---|
| 1 | `ratios_of`: the medians, and what is kept | `pace_arm.py --self-test` |
| 2 | the table made by `pace_arm.py ratios --write` on 34cc040ac, cdec415bb, d5561a9e2, 02569e13c, 7ae91e3fb | the table above |
