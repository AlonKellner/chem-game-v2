# TDD 851: owed entries kept from land's refresh

Tooling only: no behaviour of the lab and no record moves.

## Why

Stage 841 kept a failed train's entries in land/owed_entries.json. land's refresh forgets any JSON in that cache with no branch of its name (a_state: neither in NOT_STATES nor starting train.), so the file was deleted soon after each write: seeded at 23:33 on 2026-12-22, gone before 23:50, seeded again and gone again. The owed entries did not hold.

| Phase | What | Test |
|---|---|---|
| 1 | The file is train.owed_entries.json: a train's file, which the refresh keeps (forgotten only after a week unwritten). | self_test_841: not a_state (fails on the old name) |
