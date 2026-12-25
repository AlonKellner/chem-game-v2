# TDD 1224: make land-out withdraws a branch the train put out

The inbox, q1162 (2026-12-24): stage-1053, put out of the queue by a conflict at 13:51, kept raising the alarm of a
branch out of the queue (`tools/alarms.py` `out_alarms`, past 3 h, until 72 h) though Stage 1202 had carried its one
change to main (landed at 81209f886). The inbox asked for `make land-out`; it answered "stage-1053 is not queued": since
Stage 987 it took out only a branch still in the queue, and nothing withdrew one the train had put out.

## The change (`tools/train.py`)

`taken_out` (make land-out B= WHY= WHO=): a branch not in the queue whose state is a train's outcome other than landed
(`withdrawable`: conflict, records, failed, version, stopped) is withdrawn: its state "withdrawn", with who and why, and
the log says so. "withdrawn" is none of the alarm's outcomes, so it is told no more; `make land` queues it again as ever.
A branch landed, or never queued, is left as it was ("not queued, nor out of the queue").

## Test

`self_test_1224` (beside its code, run by `train.py --self-test`), in a state folder of its own: a branch out on a
conflict 5 h is alarmed; land-out withdraws it, its state says by whom and why, and an hour on it is not alarmed; a
landed branch and one never queued are not withdrawn.

## Used

`make land-out B=stage-1053 WHO=Speed WHY='...'` once this lands.
