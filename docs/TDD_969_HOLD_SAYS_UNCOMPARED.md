# Stage 969: a pace hold names what it did not compare, and never says a bare "ok" over it

Watch, 2026-12-23 (found by Sep on stage-909's alum:0): `make pace-hold` said "ok" for a part it never compared.
`misses()` returns at once with one `('ended', "played from other points than its record's ...")` where the run's points
differ from the record's; `hold()` kept only the `work` and `owed` misses, so that one fell out, the part was counted as
held, and the line ended "ok". On alum:0 the hold said ok where `pace-parts` said 1.40 times the record. From the same
drop: a row with `owed` and other points was told "no longer dearer than its record: make pace-work ... takes its
`owed` out", which was false; and "at 100x's cap: no samples" fell out alike.

The gate's `pace_points` (Stage 820) catches other points (it failed 675 and 783 on alum), so nothing dearer is known
to have landed through this; it misled whoever trusted the local hold, and `tools/land.py`'s hold, which is
`make pace-hold`.

## What

- `hold()`: a part or experiment whose run could not be compared (`misses()`'s `ended`: other points, no samples at
  100x's cap) is said by name with why (`!! pace: ID: not compared: ...`), is not counted as held, is not told it is
  no longer dearer, and fails the hold (exit 1): its record must be made again anyway (`make pace-parts`). The last
  line says how many were not compared, never a bare "ok" over them.
- `--self-test`: other points with and without `owed`: both named, the hold fails, no "no longer dearer".

No limit changes. No behaviour of the lab and no record moves. `tools/land.py`'s hold fails where a part's points moved
without its pace being made again, as the gate's `pace_points` already does.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `hold()` names what it did not compare; the self-test | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
