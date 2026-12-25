# TDD 1442: main's record of now, not an older one

Tooling only: `tools/merge_records.py`, `tools/merge_golden.sh` (merge drivers). No behaviour of the game, no record and no
limit changes.

**What happened**, 2026-12-25: Stage 1368 merged main after the train that made the demo's session again, and its gate failed on
`demo_record.1` and `table_set.2` after half an hour. Its `bench/sessions/demo.jsonl` was, byte for byte, the one main had
before that train (blob 0d7cbef636). The branch had never made it: it came with Stage 1307, on which 1368 stood. Git saw a
file changed on both sides, and the driver's rule for that is to keep the branch's and mark it to be made again.

**The change**: where one side is the file as main has it now, and the other one that main had before, neither side made it
and main's of now is the later. It is taken, and nothing is marked. `newer` asks git: the blob main has now, and whether the
other's is in the history of main at that path. It covers the golden records (`bench/verify`) and the sessions
(`bench/sessions`), whichever side is main's.

**What stays**: a record the branch made itself is kept and marked, as before. That was the case of Stage 1280 the same day, whose
stale copy was its own; the mark, and `make remake`, are its answer. `data/pace.json`, `times.json` and `shares.json` merge by
experiment, as before.

**Its limit**: a branch that puts an older record of main's back on purpose loses it at the next merge of main. Its gate then
fails on that record, so it is seen.

**Test** `tools/test_merge_drivers.sh`: a branch with main's older record and session merges main; that record is merged into
main; and a branch with records of its own merges main, which are still kept and marked.
