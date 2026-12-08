# TDD 310: points on the train (Stage 310)

The user asked on 2026-12-08 for a stage's whole path, done to landed, to be faster ("Let's try all of those ideas"),
and to "prioritize reducing CI resource usage waste and not just merge speed, both are important". This is the last
of Stages 305-310.

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **The one failed train of the day was a merge's points.** The train of Stages 300, 299 and 297 (9ff0a829a, CI
  run 48074451363) failed on `verify_golden.alum.0-3` and `pace_alum.0-3`: "point 1 is not the record's", "part 0
  did not reach its point", "the save was made with other reactions". Stage 299's alum points (labs saved along the
  golden record's run, Stage 299) were made on the tables before Stage 297's brochantite; each branch passed alone.
  The train was halved, and 297 and 299 each landed on a train of its own: two more full gates.
- **A point is exact.** Its lab is a save; the part before it must reach its digest. Any change of what the lab plays
  leaves it behind, even where every reading stays within its resolution (where the golden record itself passes).
  A session's record is re-made on the train in that case (Stage 277); a point was not.
- **The doubt is often there, the change seldom.** Replayed over the 35 merges of main before this stage
  (`parts_in_doubt` on each branch's `Stage N: main merged`): 27 had the lab changed on both sides; of the 9 since
  the points landed (Stage 299), 5 put alum's points in doubt (299, 288, 297, 313, 301), one of them truly moved.
- **The check is cheap; the re-make is not.** alum's four parts checked side by side (`chem_tool verify alum --check
  bench/verify --part K`): 103 s on main's build, held. A record made again (strict run, about 5 min) and its pace
  parts (four side by side, 1.5-3.5 min): some 8 min.

## 2. The design

- **In doubt** (`land.parts_in_doubt`): a parted experiment (`bench/verify/parts.json`, two parts or more) whose
  points no side of the merge (main or the train before it; the branch) holds with the merged tree's lab: the same
  points file, and no change of `LAB_PATHS` (the core, the lab, the data generator, the build's files, `data/` but
  its pace, times, sources and simplifications). Each side's own gates held its points to its lab.
- **Checked, then made again** (`land.points_remade`): the merged build (`make core`), its parts checked side by side
  (`parts_hold`); where every part holds, nothing is done. Where one does not: `chem_tool verify ID --record
  bench/verify` (the record held within its readings' resolutions, never approved here; beyond it, the branch is
  left out, "records", what moved in its record), then `tools/check_pace.py --make-parts`, committed on the branch's
  merge (`Stage N: ID's points and pace parts made again on the merged build ...`).
- **Where**: the train after each branch's merge (`train.make_train`, after the sessions' re-record), and a
  pre-land (`land.py pre`) the same way.
- The cost falls where the merge's lab changed on both sides: the check before CI's push (some 100 s); the re-make
  only where a point truly moved, in place of a failed train, its halving and two more full gates.

## 3. Tests

- `tools/land.py self-test`: in a repository of its own, the 297/299 case (one side's points, the other's tables) is
  in doubt; a merge whose other side changed docs and pace alone is not. In doubt and holding: nothing run but the
  build, nothing committed. Not holding: the record made, then the pace parts, one commit on the merge. Moved beyond
  its resolution: the branch's "records", nothing committed.
- The real check on main's build: alum's four parts held, 103 s.

## 4. Measured

| | |
|---|---|
| merges of main replayed | 35 (27 with the lab changed on both sides) |
| since alum's points (Stage 299) | 9 merges, 5 checked, 1 made again (297 on 299's points) |
| alum's parts checked side by side | 103 s |
| the failed train it would have saved | 32 min of CI's full gate, then two more gates |

## Open

- The check runs before the train's CI push (about 100 s, where in doubt); beside it, it would cost a cancelled run
  where a point moved. Measure the trains' added time over a few days.
- `LAB_PATHS` is coarse: the impact map holds no `verify_golden.*` or `pace_*` entry (long tier); alum's lab tests
  reach most of the core and the lab anyway.
