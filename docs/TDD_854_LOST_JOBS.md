# TDD 854: main's runs freed from a lost job

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate's find; the inbox, 2026-12-22 23:58)

verify-main's run 51002711444 (made 07:41) held its concurrency group until 20:51. Its ASan shard 9 was "in progress" from 09:43, eleven hours past its 120-minute timeout-minutes: GitHub lost the job and did not apply its own limit. One run may wait behind another, so each later dispatch replaced the one waiting: 33 cancelled, and main had no finished verification from 09:33. Nothing of ours looked. Gate cancelled it by hand.

## What

The conductor looks every 10 minutes (LOST_EVERY_S), on a thread of its own, at the in-progress runs of verify-main.yml and main.yml.

A run whose job has been in progress longer than LOST_GRACE_MIN (30) past its workflow's limit is cancelled once and logged. The limit is the largest timeout-minutes in the workflow and the local workflows it calls (verify-main 150, main 120; 360, GitHub's cap, where none is given).

gate.yml's kept job keeps the shards that passed, as it did for Gate's cancel at 22:33. verify_main.py dispatches the next run. LAND_LOST=0 turns the guard off.

Read through ci.gh, the shared reader: two reads a workflow every 10 minutes, plus one a run in progress.

| Phase | What | Test |
|---|---|---|
| 1 | workflow_limit_min, lost_jobs, free_lost (once a run), lost_watch on the conductor | self_test_854; run against GitHub at 00:05: limits 150/120, nothing lost |
