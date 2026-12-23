# Stage 974: a merge's pace floor over its record, where main's tip is as dear, is main's own

Watch, 2026-12-23: Stage 800 (Pack) was left out of its train. `tools/land.py` `records_remade` made its marked
experiments' pace floors on the merged build and got "the pace floor not made" for battery and vapour (100x work_most
1.64). Main itself was that dear: battery about three times its record since the night before (Stage 909 mends it),
vapour 1.63 on main. So any stage whose merge marks battery was thrown out until 909 lands, whatever it did. About
100 minutes of the Mac that day.

Stage 873 taught this for pace PARTS (`check_pace.py` `record_parts`' `beside`, `main_own`): a part over its record's
where main's tip's is as dear, within the margin, is main's own: said, the ceiling kept, not refused. A whole
experiment's floor had no such rule: `records_remade` called `check_pace.py --update` with nothing of main's, and
`lowered_row` refused.

## What

- `tools/check_pace.py`: `--update SURVEY --beside MAIN_SURVEY`. An experiment over its record (`lowered_row`) where
  main's tip's survey is over the record too and the merge's is over main's by no more than the record's margin
  (873's `main_own`, both caps) is said, figures first (`check_pace: main's own: ID: FIGURES (main's tip as dear,
  within the margin): its ceiling kept`), its old ceiling kept and nothing slower written; one worse than main's by
  more than the margin is refused as before. No limit changes: the same margin, the same rule as the parts'.
- `tools/land.py` `records_remade`: a refused floor, where the train gave a way to main's tip (`PACE_MAIN[scratch]`),
  asks it for main's survey of those refused alone, and runs `--update` once more beside it; main's own lines go
  where the parts' go (`PARTS_MAIN_OWN`). No second build, no second record or person run: only main's survey of the
  experiments over (seconds to minutes; none in the common case). A floor refused is said with each experiment and
  its figures first (`floor_failed`): the run's last 300 characters lost them ("en make pace-work ONLY=battery").
- `tools/train.py`: `main_tool` (873's worktree of main's tip, `cache_dir/main-parts`, built by `make core`; now
  shared by `main_parts_figures` and `main_floors`), `main_floors` (pace_survey of the ids on main's tip, kept by tip
  and ids), `floors_beside` (sets `L.PACE_MAIN` for the train's scratch, in `merged_train` and `points_once`).
  Main's own floors are told to the errors' ledger as main's own parts are (`main_owes_told`). A branch left out
  for a floor is told `FLOOR_HINT` (nothing to approve; merge main, make the step cheaper), not the moved readings'
  `APPROVED=1` hint (`records_hint`).
- Self-tests: `check_pace.py` (main as dear: kept; worse than main: refused; no main: refused; main holds: refused;
  not over: as before), `land.py` (figures first; beside main's, once more; main's not known: refused), `train.py`
  (the hook, main's own told, the hints, `main_floors` kept by tip and refused where main's survey fails).

A design note: Flow proposed mirroring 873 whole (set the beside, run `records_remade` again). That would play the
golden record, the person run and the survey again; the hook asks only for main's survey of the refused ids, inside
the one `records_remade`.

No behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | check_pace `--beside` for floors; land.py's retry and message; train.py's hook, hint, main_tool | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
