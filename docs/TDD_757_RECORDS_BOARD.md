# TDD 757: a branch whose own gate failed on golden records alone boards

Tooling only: no behaviour of the lab and no record moves.

## Why

A branch boards a train only once its own gate passes (Stage 447). Pack's 693 and 675 merged main, and each one's own gate
then failed on the same eight golden records alone (`verify_golden.charles`, copper_cycle, freezing_ideal,
freezing_point, heating_curve, mixtures, quota, solution_heat). A train makes such records again on its tip itself
(Stage 618, `records_moved`), and its full gate checks them. Even so, 693 was out of the queue for three hours (alarm
287), 675 went another round, and Pack re-made the records by hand.

| Phase | What | Test |
|---|---|---|
| 1 | `own_gate`: a failure whose entries are golden records alone (`moved_ids`), tests alone failing, has the verdict `records`. `boarding` lets it on, and `make land` does not refuse it. `LAND_RECORDS_BOARD=0` keeps it out, as before | `train --self-test`: records alone give `records` and board; records with another entry, or with a build's failure, give `failed` and stay out |

The train's full gate still checks every record after it makes them again. A reading beyond its resolution is listed
for the user (Stage 597), as for any train.
