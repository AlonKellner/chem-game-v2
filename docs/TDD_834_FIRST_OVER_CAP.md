# TDD 834: the user's run over the cap does not crash

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-22 22:36)

A run with SLOTS_FIRST=1 (Stage 792) that finds every slot held runs over the cap, holding none (got 0). With an
estimate, its holder file divided it by got: ZeroDivisionError. That run is every train's recheck since Stage 795, and
the user's own make run / make play-ready. 825 and 826 failed their rechecks for it at 22:36 and went to a full train.

| Phase | What | Test |
|---|---|---|
| 1 | The estimate over max(got, 1) | slots --self-test: self_test_792's run over the cap now has an estimate; without the fix it fails with ZeroDivisionError |
