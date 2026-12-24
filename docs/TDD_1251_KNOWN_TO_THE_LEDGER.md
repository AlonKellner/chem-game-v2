# TDD 1251: main's known failures raise no row for a branch or a train

A branch's gate or a train that fails only by what main's own verification fails already is let past (Stage 337): the branch keeps
its place in the queue. The errors ledger (`make errors`) did not know that rule. On 2026-12-24 at 18:54 it raised stage-843, whose
gate had failed by `lab_tests.kept.1` and `lab_tests.recorder.1.2`, both main's since the morning, and would have raised each game stage
and each train's early run until main is mended.

`owed_alone` (Stage 1237) now takes a run's failed entries one by one. An entry is excused when it is
- a golden record that the train makes again (Stage 1237), or, on a train that owes records, one of the experiments' times (Stage 1244);
- main's known failure, in the tree where main fails it, while the trains still excuse it (a day). The list is the conductor's own
  (`land/main_known.json`), used while younger than six hours.

One entry beyond these, a failed build, or a log not read, and the row is raised as before. Main's own runs are never excused:
`main_red` stands as long as main fails. No limit moves, and nothing passes by it: the ledger judges no land.

Self-test: `tools/errors.py --self-test` (stage-843's gate; an entry of its own beside; expired; another tree's; a train's early run).
