# TDD 862: the two lanes' self-test on a shallow checkout

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 00:35)

Since 848 landed, train_self_test failed on every GitHub runner: self_test_743 got [game-2 504] and [game-2 505] where 848 expects them as one train.

A runner's shallow checkout has no main: main_now() is "". The second lane then takes its oldest alone (848 batches only where main is known, and what is apart is read). 848's check ran on the Mac's full worktrees, where main is known, and passed.

849's train 127784e5d failed on it alone (run 51207226342), and 859's gate failed too.

| Phase | What | Test |
|---|---|---|
| 1 | self_test_743 gives conduct() its main and apart_from (and DIRECT=0), as it gives conduct_once. The product's behaviour with main unknown stays: the oldest alone. | train self-test in a git init + fetch --depth 1 checkout: main fails, 862 passes |
