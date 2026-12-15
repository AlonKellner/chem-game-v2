# TDD 503: a merge's records checked before they are made again (Stage 503)

The next dev-cycle bottleneck after Stage 501, looked for at the user's "Approved, land and proceed". T-DEV.
**In short:** no behaviour of the lab changes, and no record does. A train made alum's records again whenever main and a
branch had both touched them, 12 to 41 minutes each time; in eight of eleven they came out as main's, digest for digest.
They are now taken whole from one side and checked, and made again only where they are not the merged build's.

## 1. What was found

- **Eleven remakes** on trains from 12-12 to 12-15: 216 minutes, every branch aboard waiting (some 7 hours of
  branches' waits), and each moved the train's tip, so CI's run on it (Stage 397's early push) was thrown away.
- **In eight of them alum's golden record and readings did not change by a byte**, and the record was main's. What was
  made again was its points (the labs its four parts start from) and its pace floor.
- **Why they were made again:** git's drivers merge file by file. Where a branch had only chosen alum's points again
  (Stages 444, 474, 475), the merge kept main's record, **the branch's points** (made before main's last change) and
  main's pace floor: three files of no one build. The mark then had the train make everything again, nothing checked.
- **The other three** (Stages 411 with 422, 426, 316) changed the lab alum plays, as main had: a remake was due.

## 2. The design

- **One side's whole** (`land.one_side`), at the merge, before CI's run is pushed: a marked experiment's record,
  readings, points, pace floor and time are all taken from the side that *moved* it since the two parted; main's
  where neither did or both did. Moved (`land.record_movers`): its golden record, the steps its pace floor counts (not
  its CPU, which differs by the run, nor its parts', which go with the points), its person run's time.
- **Checked first** (`land.records_held`), on the train's one build: where one side at most moved it (main, or one branch
  of the train's), the strict run against the record, part by part from its points where it has parts. Every digest
  the record's: it is the merged build's, and is **not made again**; the tip stays, and CI's run on it goes on.
- **Made again as before** where a digest differs, even within its readings' resolutions, where a part fails, or where two
  sides moved it (not checked: it would fail).
- `make pre-land` and `make remake` (a worktree after merging main) do the same; `make remake` never over records made
  since the merge and not committed (an approved `make verify-record APPROVED=1`).
- CI's full gate holds the records still (`verify_golden.*`: the digests, the pace floor, the time).

## 3. What was checked

- **The eleven, by the rule:** the eight take main's and are checked; the three are made again unchecked.
- **One of the eight, built:** the merge of the train 5123dd02b with main's set taken whole. Alum's four parts were
  checked on that build and all came out digest for digest: 107 s side by side (393 s one after another), where the
  train had taken 1,237 s to make the same record again. The other seven are by the files alone: their remade record
  and readings were main's, byte for byte.
- `tools/land.py self-test` (`self_test_503`): each side's moves, the pace floor and the time with the record, another
  experiment's entry untouched; held at exit 0 alone, not within resolution; two branches' moves not checked.
- `tools/train.py --self-test`: a marked record that holds: one build, one check, the tip unmoved.

## Open

- **503.1** After some days of lands: how many marked records held, and the minutes of those made again.
- **503.2** A land that changes `tools/train.py` or `tools/land.py` starts no new train until the running lanes end (the
  conductor starts again on them, Stage 334): on 12-15 from 10:27 the queue waited for a 40-minute cold build.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: the eleven remakes, what each changed | done |
| 2 | `record_movers`, `one_side`, `records_held`; the train, the pre-land, `make remake` | done |
| 3 | Self-tests; the past cases; a real merge | done |
| 4 | Docs | done |
