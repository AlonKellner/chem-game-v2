# TDD 845: a train of one branch or of tooling takes the commit tier

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate, 2026-12-22 23:45)

A train took the commit tier only where every branch's own gate had passed (Stage 775), or was documents alone (835).
A branch that boards alone with "its gate not asked, its train's gate its own" has no gate, so its train ran in full.
840's and 841's trains (tools/train.py and docs) each planned about 2,640 entries on 24 shards: about 170 runner-minutes
apiece.

A train of one branch at the commit tier runs what that branch's own commit gate would, on main as it is. The same
holds for a train of tooling and documents alone.

| Phase | What | Test |
|---|---|---|
| 1 | gateless_tier: one branch alone, or every branch tooling and documents alone, takes the tier with no gate of its own. Records keep Gate-Must and the owed entries (841). | self_test_845 |
