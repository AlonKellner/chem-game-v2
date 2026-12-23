# TDD 963: a passed train is never held by its own branches' protection

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 11:58; the Inbox, urgent)

- 10:57: stage-957's train in the tools-2 lane was made again, so Stage 892 protected it: `protect("tools-2", [stage-957])`.
- 11:01: 957 boarded again, but in the tools lane, and passed at 11:13.
- `protected_against("tools")` skipped only its own lane's record. "tools-2" still listed stage-957, still queued, over its own files. So 957 waited for itself, and the passed trains of 960, 953 and 952 waited with it.
- At 11:54 the tools-2 entry was dropped from train.protected.json by hand, and all four went on.

| Phase | What | Test |
|---|---|---|
| 1 | protected_wait takes the train's own branches (settle's `names`); protected_against skips a record any of whose branches the asking train carries. That train is the one the record protects; once it lands, the record ends anyway. | train self_test_892_files: its own branches' record, not held; another's, held |
