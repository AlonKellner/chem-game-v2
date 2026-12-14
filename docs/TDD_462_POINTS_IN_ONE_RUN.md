# TDD 462: a parted experiment's points taken in its record's own run (Stage 462)

The user, 2026-12-14: "Very well, proceed with your recommendation". The recommendation was B, "alum's points taken in
its first run", beside A (Stage 461).

T-DEV. **In short:** no behaviour of the lab changes, and no record does. `chem_tool verify ID --record` for an
experiment played in parts (`bench/verify/parts.json`: alum, 4) played it twice: once for the record, and once more
to take the points. It now takes the kept record's points in the record's own run and keeps them where they still split
the run's CPU evenly. alum's record takes one run, and its points file no longer changes at every record.

## 1. What was found

- **A parted experiment's record was two strict runs** (Stage 299). The first run noted where it stood and the CPU
  taken to get there. Points were then chosen nearest each share j/N of the whole, and a second strict run, the same
  digest for digest, took them. For alum, each run is some 5 minutes alone.
- **alum's points moved at every record.** They sit in one long wait (step 18, mid-wait frames), at CPU shares, and
  CPU time is noise: in the last 11 records the first point's ticks went from 256.8e9 to 301.4e9. Every remake changed
  `alum.points.jsonl` (Stage 458's TDD: "alum.points.jsonl alone").

  A branch that remade alum therefore always changed the file. Two such branches made Stage 359's driver mark
  alum's records on the merge, so the train made them again (Stage 461: 1,168 to 2,458 s). The points' share of a
  part is a convenience: it lets the parts run side by side in about the same time. No check reads `cpu_share`.

## 2. The design

- **The lab** (`lab::VerifyOptions::take_at_of`): an experiment's own list of places to take points at, used for it
  instead of `take_at`. One run over many experiments takes each one's own points, and none of another's.
- **The host** (`native/hosts/headless/verify.cpp`), with `--record DIR` and a parted experiment whose kept
  `DIR/ID.points.jsonl` has its N - 1 lines:
  - The record's run takes points at the kept points' places. Each is told just after the place (`on_at`), so it is
    known where it was taken.
  - After the run, the kept points hold where each was stood at and taken, and its CPU share in this run is within
    `POINTS_SHARE_HELD` (0.05) of j/N. A part is then at most a fifth of its quarter longer than an even split.
  - **When they hold**, the points are written from this run: the place, the lines, the record's digest each comes
    after, and the point. Each keeps the share it was chosen at (`cpu_share`), so the file is the same wherever the
    lab is. Said as `points     alum: 3, the record's kept, taken in its run (the CPU's shares now 0.26 0.52 0.75)`.
  - **Otherwise** (none kept, a place not stood at, a share off), the points are chosen again and taken by a second
    run, as before, and the reason is said.

## 3. What was measured

On main's code (56973868), at a load of some 10 from the other sessions, alum's record
(`chem_tool verify alum --record bench/verify`) took:

| Case | Runs | Length | `bench/` |
|---|---|---|---|
| Before (Stage 461's remake, the same hour) | 2 | 585 s | `alum.points.jsonl` changed (CPU noise) |
| The kept points hold (shares now 0.26, 0.52, 0.75) | 1 | 315 s | byte for byte the same |
| A kept point moved (its ticks + 1): "point 1 not stood at" | 2 | 573 s | the points chosen again |
| On main with Stage 450 merged (alum's record re-made there): kept (shares now 0.29, 0.52, 0.79) | 1 | 294 s | byte for byte the same |

- **The record is 1.9x shorter**, and its points file stays the same where the lab is. A branch that remakes alum
  without changing it no longer changes the file, so a merge of two such branches marks nothing to remake.
- **The lab test** (`test_verify.cpp`, Stage 462) holds that points taken in the record's own run (`take_at_of`) are
  the second run's, point for point; that taking them changes no digest of the run; and that another experiment's
  list takes none.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | `take_at_of` in the lab; a lab test: points taken in the record's own run are the second run's, point for point | done |
| 2 | The host keeps the kept points that hold; a fallback to the second run | done |
| 3 | alum recorded: the points kept, `bench/` byte for byte the same; a point moved: the second run | done |

## 5. Open

- `cpu_share` now says the share a point was chosen at, not this run's; the run's own are printed.
- The shares' noise reaches 0.04 (0.29 for 0.25, on a loaded machine): a record past 0.05 takes the second run, as
  before, and chooses points that sit nearer. Widen `POINTS_SHARE_HELD` if that is seen often.
