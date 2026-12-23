# TDD 1007: a compiler cache a newer one replaced is deleted

Tooling only: no behaviour of the lab, no record and no limit moves. Watch's finding, 2026-12-23.

GitHub keeps 10 GB of a repository's caches without charge, and over that drops those read longest ago (its documentation). At 17:28 on 2026-12-23 there were 10.7 GB:
two generations each of the release tree's (3.4 GB) and the Godot extension's (3.0 GB) Linux compiler caches, a new one every four hours.
A restore takes the newest, so the older is not read again. Windows' caches, read every six hours, were not found that day, and Windows compiled everything.

| Phase | What | Test |
|---|---|---|
| 1 | `ci.py caches-trim`: main's compiler caches with a newer one of their kind an hour old or more, deleted; where the newest is younger, the one before it stays | `self_test_1007` |
| 2 | `main.yml`'s `spent` job runs it after a land (it may delete already; its failure fails nothing) | - |

That Windows' cache then survives between its runs is expected, not yet seen.
