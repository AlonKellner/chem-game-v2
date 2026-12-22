# Stage 699: a remote run's failure is cleared by main's own verification that passed it

**Stage:** 699 (2026-12-22; the inbox, request 183). Tooling only: no behaviour of the lab and no record moves.

## 1. Why

Main's known failures (`tools/ci.py`'s `known_failures`, read by the alarms and the train) take in what a remote run on
main's own tip failed (Stage 667). Such a failure was cleared only by a newer remote run on main's line. The alarm of
request 183 named `carry_record` from remote run 50845144293 of the evening before. Main's verification had since
passed it (run 50950750906, after Stage 671), and no one ran it remotely again.

## 2. What changes

A remote run's failure is cleared where the newest finished run of one of main's verifications (`main.yml`,
`verify-main.yml`) ran the entry and passed it, on a main at or past the commit the remote run failed it on. Where that
run is older, or did not run the entry, the failure stands as before.

## Checks

- `ci_self_test`: a remote run's `carry_record` cleared by a newer verification that ran and passed it, and kept where
  the verification did not run it.
- `tools/ci.py known` on main (2026-12-22): `lab_tests.ghost.1` alone, which main's verification still fails (Wall's
  Stage 683); `carry_record` gone.

## Phases

| Phase | Status |
|---|---|
| The remote failure cleared by main's verification | done |
