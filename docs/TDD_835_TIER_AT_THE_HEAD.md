# TDD 835: the train's tier lines at its head

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate, 2026-12-22 23:00)

preland.yml reads the Gate-Level and Gate-Must lines from the head commit's message. The train writes them in its last
merge's message, then may put a commit of its own on top. Without the lines, such a train is gated in full:
- the shares measured on main after a land (Stage 416);
- the records made again on the merged build (points_once);
- records taken from an earlier train.
3e6eaa502 had that shape.

A branch of documents alone (818: CLAUDE.md, a TDD, the changelog) asks no gate, so own_passed was false for it and a
train carrying it ran in full.

| Phase | What | Test |
|---|---|---|
| 1 | tier_tail: each commit on top copies the merge's lines. Records made again add their experiments to Gate-Must (those entries must run). An id not to be named drops the tier. | self_test_835: a shares commit on a tier merge keeps both lines at the head |
| 2 | A branch whose every file is a document (soft_file, the versions) counts as passed for the tier | train --self-test |
