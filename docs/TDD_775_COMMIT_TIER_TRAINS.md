# TDD 775: a train of gated branches asks CI for the commit tier

Tooling only: no behaviour of the lab and no record moves.

## Why

- The inbox said yes on q324, within the user's lever B (q322, "Recommendation approved"): a game train whose
  branches all passed their own gates need not run the full tier. Main's verification is the backstop, and failures
  are fixed forward.
- On 12-22 a game train used 150-180 runner-minutes on CI's full gate. A branch's own gate, at the commit tier, used
  about 35.
- The split with Gate (its message, 2026-12-22):
  - The conductor writes `Gate-Level: commit` on the train's last merge message.
  - preland.yml reads that line, which is Gate's stage. `level` stays `full`, and so do the artifact names, the check
    name and the train-states step. A new input applies the commit tier's limits.
  - The entries those limits leave out have no pass, so main's verification runs them.

| Phase | What | Test |
|---|---|---|
| 1 | `merged_train` adds `Gate-Level: commit` to a merge's message while every branch merged so far passed its own gate (`own_passed`). The train's last merge carries it only when all of them did. A trailing commit of the train's own (records, shares made again) does not carry it, so that train is gated in full. | `self_test_775` |
| 2 | The line is written only once main's `.github/workflows/preland.yml` contains it (`commit_tier_read`), so it waits for Gate's stage with no stage of its own. `LAND_COMMIT_TIER=0`: never. | `self_test_775` |
