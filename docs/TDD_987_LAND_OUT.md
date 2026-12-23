# TDD 987: make land-out: a queued branch taken out of the queue by its owner

Tooling only: no behaviour of the lab and no record moves.

## Why (Chem, 2026-12-23 15:55)

Chem queued 827 on the inbox's answer to q683, then the inbox's q684 said that 827 waits for Dev's cost stage 986. No command took a queued branch out of the queue, so the only ways were editing queue.json by hand or letting a train fail on it. Chem's 914 was in the same position: it was being made again without 827, and its old entry had to go.

| Phase | What | Test |
|---|---|---|
| 1 | `make land-out B=stage-N WHY='...' [WHO=]` (train.py `out BRANCH WHO WHY`) takes B out of the queue under its lock. Its state becomes "stopped", with the why as its hint, and the log says it. Where a train being made carries it, that train still does, and leaves it out only by its own verdict; this is said. Not queued: says so, exit 1. | train self_test_987: taken out, state stopped with the why, riding said; one not queued: None |
