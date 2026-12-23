# TDD 857: a landed branch's gate is cancelled

Tooling only: no behaviour of the lab, no limit and no record moves.

A tooling stage may land on its self-tests, or by a train, before its branch's own gate has ended; nothing stopped that
gate. Main's gate (`main.yml`, `full`) runs the same tests after the land. From 2026-12-22 18:00 to 2026-12-23 00:10,
48 stages landed and their gates ran 470 runner-minutes after the land (164 of them one stage's, 767), while up to 27
jobs waited for a runner, three of a game train's among them.

| Phase | What | Test |
|---|---|---|
| 1 | `ci.py cancel-landed SHA`: unfinished `stage.yml` runs on a commit main holds; a newer push goes on | `tools/ci.py --self-test` (`self_test_857`) |
| 2 | `main.yml`'s job `spent`, at each land; its failure fails nothing | the workflow's faults (`self-test`) |

What is given up: a landed branch's gate would have said a failure some minutes before main's gate does.
