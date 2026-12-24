# TDD 1092: pace_points counts with the golden records at a branch's own gate

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 00:15)

A branch merges main where both sides changed alum or solubility. It keeps its own golden files, takes main's data/pace.json for those experiments, and marks them to be made again by the train (merge_records, Stage 1008). Until the train makes them, `check_pace.py --points` (ctest pace_points) fails the branch's own gate. Since Stage 757, own_gate let a branch board on the verdict 'records' only where every failure was a verify_golden.\* entry. Of tonight's 35 own gates that failed, pace_points was in 10, the most of any entry, and alone in 4 (675, 802-b, 648, 693). Each was taken out of the queue for work the train does anyway, and 675 and five Sessions stages waited on 693.

| Phase | What | Test |
|---|---|---|
| 1 | train records_failed: a gate's failures that are golden records' checks and/or pace_points alone give the verdict 'records'. With pace_points, the experiments the branch's tip plays in parts (bench/verify/parts.json, more than one part) are named too, so Stage 1036 marks them at the branch's merge. records_remade makes a marked experiment's record and its pace parts on the train's tip (its parted, paced ids: parts_run), and the train's full gate checks them with pace_points as ever. Beside any other failure, or where the parts cannot be read, it does not board. LAND_RECORDS_PACE=0: golden records alone, as before. | train self_test_1092 |
