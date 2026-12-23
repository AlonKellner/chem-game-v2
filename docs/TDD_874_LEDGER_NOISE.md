# TDD 874: the error ledger without what is no error

Tooling only: no behaviour of the lab and no record moves.

## Why (the ledger's first night, 2026-12-23)

An entry that is no error costs its reader a look, and teaches them to look less. Three kinds came up:

- A session's own trials: 779's (`ltc=single*,...`) and 838's (`lsf=test_headspace.cpp`, a test written to fail before its
  fix) were listed as remote failures. The branch's gate judges both stages before they land.
- 1f18dc0ac, a train's early run, listed as a failed train: its tip had moved to bf3ff0666, whose gate passed.
- Stage 873 reports main's own pace failure from the conductor, at every train: each report opened an entry.

| Phase | What | Test |
|---|---|---|
| 1 | `trial`: a remote run of named tests (`tc=`, `ltc=`, `lsf=`, `regex=`) or of a command that is no make target is not listed. A whole area's check, a make target and a title not known still are | errors_self_test, real titles of each |
| 2 | `early_runs`: the tips the conductor's log says moved on are not trains that failed. An early run that failed on a tip that stood still is | errors_self_test, both |
| 3 | `reported`: the same words as an open report are that error, its owner and answer kept; after it is closed, a new one | errors_self_test |
| 4 | `disk_low`: under 50 GB free on the Mac's disk (the Inbox's limit), told to the Inbox at once. On 2026-12-23 at 01:27, 2.4 GB of 927 were left, 152 landed worktrees held 232 GB, and nothing said so | errors_self_test |

What this no longer shows: a trial left failing on a branch never gated. Its stage cannot land without its gate.
