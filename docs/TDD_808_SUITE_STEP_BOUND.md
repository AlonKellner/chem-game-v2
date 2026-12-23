# TDD 808: the Godot suite's step on CI is bounded near its own time

Tooling only: no behaviour of the lab and no record moves. On Stage 797, whose limit (300 s) is for any machine.

| Phase | What | Test |
|---|---|---|
| 1 | gate.yml's `suite` step: `SUITE_MOST_S` 120, `timeout-minutes` 4 | `tools/ci.py --self-test` (the workflow parses); the stage's own gate |

A new bound, not a loosened one (the job alone had one, 120 min). Over 2026-12-22's 155 suites that did not hang the step took
17 s at the median and 22 at most. The job (63 that passed: 6.4 min at the median, 11.9 at most) keeps its 120 min: it
builds the extension, and with no generators' cache that build had not ended after 75 min on a runner the same day.
