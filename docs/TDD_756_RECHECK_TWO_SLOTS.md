# TDD 756: a tooling train's recheck asks two slots

Tooling only: no behaviour of the lab and no record moves.

## Why

When main moves under a tooling train, the scripts both changes reach are run again here on the new main (Stage 656,
`recheck_here`). They asked `JOBS` slots (six). On 12-22 at 13:20, 22 scripts (26 s on six slots) would have waited 402 s
for six slots behind a record's run (verify-record held six). `slots.py` refused the run as past five minutes, and the
train 3ffb709d4 (750, 751, 746) was gated again in full on CI: 23 more minutes.

| Phase | What | Test |
|---|---|---|
| 1 | `recheck_slots`: `LAND_RECHECK_SLOTS` (2) at most, one for a single script; the ctest's `-j` the same | `train --self-test`: 22 scripts ask two, one asks one |

Two slots run the 22 scripts in about 80 s. Four of the machine's ten were free then.
