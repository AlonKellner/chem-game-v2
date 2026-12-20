# TDD 618: what moved on the merged build alone is recorded, not a branch out (Stage 618)

**In short:** a train whose CI fails only on golden records that no merge marked is made again once, with those
records re-made on its tip. A reading beyond its resolution is recorded and listed for the user (Stage 597: land
first, approve after), so the branch no longer goes out. No behaviour of the lab changes, and no record does.

This is the first half of item 4 of the dev-cycle backlog the user approved through the Inbox (2026-12-20): one
stage's records should not hold the train. The Inbox put this half first because the old behaviour broke a rule the
user had already set.

## 1. What was found

On 2026-12-20, stage-589's train (2a7640d58, run 50618959700) failed at 11:49 on one entry:
`verify_golden.extraction`, "A READING MOVED BEYOND ITS RESOLUTION (5678 readings moved, the most by 1.31 of its
resolution)". Its play was fine: 77 gestures, strict and person. 589 went out of the queue after an hour aboard,
with six signed stages behind it.

The train already re-makes records on its tip: `points_once` → `land.records_remade` → `recorded_held`, where Stage
597's `later` records a move beyond resolution with `--approved` and lists it. But it does so only for the records
a merge **marked**, the ones both sides changed (`tools/merge_records.py`). Extraction's record was changed on one
side only, or neither: what each side changed moves it only together. Such a record was left to CI's
`verify_golden`, and its failure took the branch out, contrary to Stage 597.

## 2. The fix

`tools/train.py`:
- **`records_moved`**, asked in `settle` before a branch goes out or a train is halved. If CI's run failed on
  entries alone (no build, shard or Godot job), and every failure new to main is a golden record's check
  (`verify_golden.ID` or a parted one's `verify_golden.ID.N`), the ids are kept in `MOVED_ALONE` under the train's
  branches at their tips (`moved_key`), and the train is made again on the same branches (`conduct_once`).
- **`marked_moved`**, in `make_train`: the next train of those branches at those tips adds those ids to its marked
  records, so `points_once` makes them again on the tip, in one commit after the last merge.
- **Once per train:** the same branches at the same tips failing on the same records again go the old way (the
  culprit search, halving, or out alone). So do a local tier's failure, a failure of main's alone (known, not
  expired), and anything else failing beside them. `LAND_MOVED_RECORDS=0` turns it off.

Folded in, from the Inbox's answer to question 19: `tools/train_shape.py`'s failure line read "failed as asan full
on main's gate checks it out". Torch's session took that for main's tree, and main's record for stale, when it was
the branch's (see TDD 604). It now reads "failed with this branch's build and files, checked out as asan full on
main's gate would".

## 3. What was checked

- `train.py --self-test`, with `self_test_618`. A failure on golden records alone is made again once, with the
  ids marked on the next make of the same branches at the same tips (in any order), and not at a newer tip. Each of
  these goes the old way: another entry failing beside them, a shard's failure, main's known failure alone, a
  local tier, the same train failing a second time, and `LAND_MOVED_RECORDS=0`.
- `train_shape.py --self-test`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 618.1 | A train failed on golden records alone made again with them marked | done |
| 618.2 | train_shape's failure line names the branch's build | done |
| later | Item 4's second half: the re-records in parallel on the runners, or the queue passing a stage on them, sized by the KPI | open |
