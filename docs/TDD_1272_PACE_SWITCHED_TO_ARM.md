# TDD 1272: a branch's pace is held on GitHub's ARM runners

Tooling only: no behaviour of the lab, no limit and no record moves. The switch that Stage 1118 built, made (the inbox's answer to
question 1253, 2026-12-24).

Of the Mac's 13,274 slot-minutes used from 12-23 22:27 to 12-24 22:27, the lands' own pace holds and their builds took 4,590 (35 %): 175
holds, each 10 minutes of wait and 4 of run in the median.

| Phase | What | Test |
|---|---|---|
| 1 | `land.py`: `LAND_PACE_BRANCH` is 0 by default. A branch whose gate's `pace` job passed is held already; one whose gate did not count is held on the Mac, as before | `land_self_test` |
| 2 | `pace_arm.py uncounted`: a short experiment that the record and the ratios have a count of, and that the runner did not count, fails the job. Until now `check_pace --hold` passed over what it could not count and returned 0: a runner whose counter did not open would have been a green gate with nothing held | `pace_arm_self_test`; the trial below |
| 3 | the repository variable `CI_PACE_ARM` set to 1 once this is on main | |

To undo it: `CI_PACE_ARM` 0. A gate without the job then leaves each branch to the Mac's hold by phase 1's rule, with nothing to land.

The margin (25 %) and `data/pace.json` stay as they are: the Mac's counts, each ARM count brought to the Mac's by its experiment's ratio
(Stage 997), and what is dearer held beside main's own count on the same runner. Main is still counted on the Mac after each land.

**The trial** on GitHub's ARM runner (run 51678980541, a branch never merged), the job's own steps:

| | `check_pace` said | the job |
|---|---|---|
| the processor's counter closed | "0 of 3 experiments' instructions held to data/pace.json: ok" | failed, the three named |
| `chem_tool` ending at once | "0 of 84 ... 84 not complete under pace" | failed |
| as it is | "84 of 84 ...: ok" | passed |
