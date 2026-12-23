# TDD 912: a golden record's two files are both held

No behaviour of the lab changes.

## Why (Wall and Watch, 2026-12-23; the ledger's reported:1798002060)

`bench/verify/heating_curve` gave 14.487 C on main at step 12 and 14.120 C on branches, and was taken for an experiment of two
states. Wall showed that main's code gives 14.120 alone. The record was wrong: at Stage 714's land its digests were Stage 670's
and its readings 714's own, made before 670. `golden_compare` said "the same, digest for digest" and did not read the readings.
Main passed; four branches whose digests moved for reasons of their own were told of a change of 4.42 resolutions that was not
theirs, and one was listed for the user.

| Phase | What | Test |
|---|---|---|
| 1 | digests the same: the readings are compared too; other than the run's, the record is not the same (3 within their resolution, 1 beyond), and says that its readings are another build's | test_verify.cpp, the golden record's case |
| 2 | `--record` writes such a record right without an approval: the digests say that the lab's outcome is the record's | by hand (below) |

FOUND
