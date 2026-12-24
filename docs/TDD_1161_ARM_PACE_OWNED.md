# TDD 1161: the gate's ARM pace job holds what the branch owns

Tooling only: no behaviour of the lab, no limit and no record moves. The job is still switched off (`CI_PACE_ARM`, Stage 1118).

Since Stage 1153 a land on the Mac holds, where a branch changes experiments' own files alone (a tutorial, its bench, its entry in
`data/experiments.json`), those experiments and no other. The job that is to take that hold's place counted all 84.

| Phase | What | Test |
|---|---|---|
| 1 | `pace_arm.py due` asks the same rule (`land.pace_owned`, the merge base with main) and names the experiments; none of them a short one: nothing is built or counted | `pace_arm.py --self-test` |
| 2 | `gate.yml` gives the names to `hold`, which counts those alone; none named: every one, as before | the same; a run of the real rule on a branch's files |

`LAND_PACE_OWNED=0` in a job's environment: every experiment, as before.

What it is worth: of 442 stages landed in the three days to 2026-12-24, 161 could move a count, and 10 of those changed experiments' own
files alone. The gain is small; the reason is that both machines hold by one rule when the switch is made.
