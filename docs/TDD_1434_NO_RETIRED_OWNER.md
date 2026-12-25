# TDD 1434: no error is told to a session that is gone

Tooling only: `tools/alarms.py`, `tools/errors.py`, `tools/efficiency.py`. No behaviour of the game, no record and no limit
changes.

On 2026-12-25 the alarm of 71 smoothness rows on main (inbox q1485) named Dev as its owner. That session is closed; the
Inbox noticed and passed the alarm on by hand. The name stood in three tools:

| Where | What it named Dev for | Now |
|---|---|---|
| `alarms.py` | a failure on main that no stage is found for | Watch |
| `errors.py` `TOOL_OWNER` | slots refused, a local run that hangs | Watch |
| `errors.py` `RENAMED` | the claims of the old session "dev-cycle" | Watch, and Dev's own claims too |
| `efficiency.py` `EXPECTED` | a session expected to be open | taken out; Playtest, which is open, added |

`TOOL_OWNER` also named Flow for the trains and the conductor. Since the user split the sessions into groups that day, Watch
leads the landing tools and Flow has no work open in them, so those rows are Watch's too.

**A false row, found on the way**: the row of the failed train 2cc83b55a came back at 19:22, "none on its lane passed since",
after the next train had passed and landed at 19:11. That one's records were made again, so it was judged on
`land/train-moved`, which the ledger took for another lane, and its early run on `land/train` is left out by rule (Stage 874).
`lane_ref` reads both refs as one lane. Its cases: a pass on the moved ref closes the row, one on another lane's doesn't, and a
failure on the moved ref still gives one.

**Test**: `errors.py --self-test` holds every owner the ledger names by itself to `efficiency.EXPECTED`, the list of open
sessions, so closing one there without giving its errors to another fails. `alarms.py`'s owners are words in its messages:
its own case checks the one it had.
