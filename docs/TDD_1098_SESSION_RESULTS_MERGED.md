# Stage 1098: the sessions' results merged as their records

Watch, 2026-12-24. `bench/sessions/demo.results.txt` and `pressure.results.txt` are written by the same play as the
records beside them (`make sessions`, `tools/land.py`'s `rerecord`). Only the `*.jsonl` had a driver (`merge=golden`,
Stage 118), so any two stages that both moved the sessions conflicted in the results. In the last 3,000 "conflicts with"
lines of the train's log, the two files are in nearly every hold of the sessions: 27 distinct file lists each, against
4 for `data/CREDITS.md`. Tonight they held:
- 890 behind 939 and 998;
- 675, 693 and 701 against main;
- 946 behind 890;
- 693 behind 830, with nine stages waiting.

## What

`.gitattributes`: `bench/sessions/*.results.txt merge=golden`. Ours is kept, and the file is named in the git directory's
`golden_rerecord`.

It is safe because a merged results file is never read. `rerecord` writes it again from the merged build's own play, and
holds the readings, or without them the results, to both sides' files, taken from git by revision. The records' mark
already makes the train and `make sessions` play again.

The mark's readers (gates.sh, land.py's pre-land, train.py's prepare) read it only as "something to re-record" and list
its lines. None of them goes by the files' endings, so a results file in it does no harm.

## Self-tests

`tools/test_merge_drivers.sh`: both sides change `demo.results.txt` beside `demo.jsonl`. They merge with no conflict, ours
is kept, and both files are marked. `tools/train.py --self-test` and `tools/land.py self-test` pass unchanged. Their
cases that name `demo.results.txt` as a clash build their own states, and are not driven by the attributes.

Tooling only: no behaviour of the lab and no record moves.
