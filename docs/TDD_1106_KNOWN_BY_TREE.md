# TDD 1106: a failure is forgiven only by main's known failure of the same tree

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 02:38)

Main's verify-main (asan, run 51475195433, ce5ae3df6) stopped 173 entries on one Debug-only assertion (sim.cpp:4754; Chem's 1101 mends it). All became main's known failures: 182 of 183 are in asan's tree, one in release's. ci.known_failures keeps each one's tree, but forgiven compared names alone. So a train whose release gate failed only on those names would have been passed past them and landed, though main passes each in release: that failure is the train's own.

| Phase | What | Test |
|---|---|---|
| 1 | train forgiven takes a gate's failures by tree ({tree: [name]}): each must be main's known failure in its own tree (known_in). A known failure said by hand (no tree), or a failure whose tree is not given, is matched by name as before. CI's full gate (ci_forgiven), a branch's own gate ('main', own_gate) and the local gate (local_forgiven: release's, core) all pass their trees. LAND_KNOWN_TREES=0: by name alone, as before. | train self_test_1106 |

Until it landed, a guard of Flow's ($CLAUDE_JOB_DIR/tmp/hold_known.py) watched every train's run. Where a run's failures were all known by name but one was known only in another tree, it took a branch out (train.py out), so that settle (Stage 1035, first) landed nothing.
