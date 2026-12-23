# TDD 1022: main's own failures, found by a train's search, are owned

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox, 2026-12-23)

Since Stage 1021 a failed train's search asks main alone before it blames the first merge; what fails there is main's own,
and is written to `land/main_fails.jsonl` (at, main, entries, log). Nothing read that file: such a failure had no owner.

| Phase | What | Test |
|---|---|---|
| 1 | `errors.py` reads the file: one error an entry (`main_fails:ENTRY`), told to its owner and the Inbox as main's others | `errors.py --self-test` |
| 2 | A row stays after its fault is mended, so an entry is closed by hand (`errors.py fixed`); only a later row opens it again, with the owner it had | the same |
| 3 | A read begun before a fix was said does not open it again | by the ledger's own time of reading |

Before Stage 1021 is on main the file does not exist, and nothing is read.
