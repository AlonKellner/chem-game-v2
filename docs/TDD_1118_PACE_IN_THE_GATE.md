# TDD 1118: a branch's pace held in its commit gate

Tooling only: no behaviour of the lab, no limit and no record moves. Off until the repository variable `CI_PACE_ARM` is 1.

Since Stage 1023 a game branch's short experiments are counted on the Mac at its land, one branch at a time. On 2026-12-24 nine
such holds waited there from 04:25, 5.5 to 8 minutes each alone and one 21 beside other work. GitHub's ARM runners count the same
instructions (Stage 997), and a gate's runners stand side by side.

**The two machines on the same commits of main** (five tips, 12-24 00:16 to 03:20 UTC, 83 experiments each):

| | |
|---|---|
| ARM against the Mac | 0.4 % apart in the median, 95 of 100 within 1.9 %, the worst 6.7 % (`vapour`, ARM higher every time) |
| over the margin on both | `boiling`, `magnesium_oxide`, `specific_heat`, `syringes`, every tip |
| over it on the Mac alone | none |
| over it on ARM alone | `mountain`, three tips: 1.25 to 1.26, the Mac's 1.23 |

| Phase | What | Test |
|---|---|---|
| 1 | `gate.yml`'s `pace` job, a branch's commit gate alone: `tools/pace_arm.py due` asks `land.pace_moved`; then the hold. Its failure fails the verdict | the trials below |
| 2 | `pace_arm.py hold`: where some are dearer, main (the branch's merge base) is built on the same runner, those alone are counted there, and the branch is held again beside them (Stage 1074's rule: as dear as main, and 5 %, is main's own). Main not built or not counted: the branch is held to the record alone | `pace_arm_self_test` |
| 3 | `check_pace.py`: main's figures from ARM go over the ratios as the branch's do; the dearer named on one line | `pace_self_test` |
| 4 | `.github/actions/arm-build`: one recipe for this job and `pace-arm.yml` | both use it |
| 5 | `solution_heat`'s ratio, from both machines' counts of f294065b4 | no experiment both machines count is without one |
| 6 | `land.py pace_held`, where `LAND_PACE_BRANCH` is 0: held already where the very gate that judges the tip passed its `pace` job, and else on this Mac as before; an experiment with no ratio is held here alone. The four that play to no counted end on the Mac's own hold of main (`ethanol_rises`, `isopycnic`, `sedimentation_equilibrium`, `spin_a_solution`) are held by neither machine, as before | `land_self_test` |

Main's own is counted there and then, not read from `pace-arm.yml`'s last report: that ends some 12 minutes after a land, and a
branch merged with a newer main would find no figures of it. It costs only where something is dearer.

**Two trials on GitHub** (12-24, never merged), each with `pace.cpp` changed:

| | the job | what it said |
|---|---|---|
| no slowdown, the whole branch gate (run 51513069077) | passed, 12.6 min, ended 14 s after the last shard | `syringes` and `mountain` over the margin, main at f58fa4324 as dear on the same runner |
| three tenths of each sample's work planted, the job's steps alone (run 51513063403) | failed, 26 min | every one of the 84 counted dearer, main's own beside them; each count 1.30 times the clean one in the median (1.27 to 1.31) |

Stage 997's plant found 69 of 83: the others then cost less than their records. On f294065b4 none of the 83 is under 0.977 of its
record, so 1.3 times is over the margin in each.

**The switch** (the inbox's answer to question 1019): after a whole day of reports (00:16 UTC, 12-25), if ARM missed nothing the
Mac found, its figures shown to the inbox first; `CI_PACE_ARM` 1 and `LAND_PACE_BRANCH=0` in the same hour, never both. The Mac
counts main after each land as before (`main_holds.py`).
