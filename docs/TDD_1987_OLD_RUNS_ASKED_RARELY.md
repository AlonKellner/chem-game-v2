# Stage 1987: an old failed run is not asked of GitHub at every look

On 2027-01-02 at 16:40Z GitHub refused this Mac: its hour's allowance was used up. The conductor was refused 430 times in its last ten minutes, every session waited,
and the trains with them.

**The cause** is Stage 1950 (landed at 12:16Z). A run that failed may be asked to run again under its own number, so since then every look at what is kept of a
failed run asked GitHub for its attempt (`ci.run_failures`). The conductor looks at some 40 failed runs of the last days about 70 times an hour each: 2,253 of its
questions in the hour to 16:43Z (`make ci-reads`, `reads.jsonl`). Its questions rose from 30 in ten minutes at 14:40Z to 852 at 16:20Z.

| What | Was | Is |
|---|---|---|
| a failed run that is kept | asked at each look | asked again once a tenth of its age has gone by since the last time, 2 minutes at least, 6 hours at most (`attempt_due`) |
| what a stage's own ask reads of its gate (`left_tests.py`, `ask_gate.py`) | asked at each look | the same (`newest=True`) |
| a run that passed | never asked again | the same |

What this costs: a run of an hour ago that is asked again and ends is seen by the conductor up to 6 to 12 minutes late. A train's own run is read with no keeping,
as before.

## Tests

`ci.py --self-test` (ctest `ci_self_test`): an hour-old run looked at 72 times in an hour is asked about 5 to 9 times; with `newest` at once; the least and the most;
Stage 1950's own case, a second attempt that passed, is still found.
