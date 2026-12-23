# Stage 991: a pace alarm on main is over when main is back to the tip before it, not when it is under the margin

The inbox, 2026-12-23, after Stage 986's bisect: Stage 768 (boiling over) cost beer 26.5 % and kc 26.2 % at 100x's cap
(`chem_tool pace`, the Mac's instruction counts), all at its own merge in the game train of 00:36 (beer 831.9 M before
it and through 697 and 761, 1051.5 M at 47420ba4d). How did it land past a 25 % margin?

- **No land gate can see it.** Instructions are counted on macOS alone (`lab/work.hpp`); CI's runners count none, so
  CI's full gate (run 51207078314) ran `verify_golden.beer` on a Linux shard and held its steps only. The train's
  local gate (commit level) runs within its budget. Since Stage 776 (the user: move the jobs to main) the instruction
  holds are `tools/main_holds.py`'s, after the land.
- **main_holds saw it at once.** The hold at 822b4e647 failed (beer 1.28, kc 1.29 to 1.31, salts_ph 1.27) and asked the
  inbox at 00:52 (request 483). Watch traced it to 768, and Mishap's Stage 867 fixed it forward (signed 01:43, request
  504).
- **The alarm closed too early.** 867 won back about 5 %: beer 1.22, kc 1.24 of their records, under the margin, so
  main held again and nothing stayed open. About 22 of the 28 points stayed on main. The margin was eaten, and the next
  stage to add 2 to 3 % (Stage 827, at 15:35) was refused for it.

So the gap: an alarm was over once its experiments passed the margin, not once main had won back what the land cost.

## What

- `tools/check_pace.py` `hold()`: one line more, `check_pace: figures {...}`: each compared experiment's instructions
  (both caps) and its ratio to its record.
- `tools/main_holds.py`:
  - keeps the pace figures of the tip that last held (`held_figures`);
  - when a pace hold alarms, keeps its experiments' figures on that tip (`before`: the tip before the alarm);
  - when main holds again, `won_back` holds each of them to that tip: within `BACK` (3 %) of it, the alarm is over;
    else the inbox is told once a set, `PARTLY: ... fixed forward in part: beer 1.22 of its record, 1.20 of
    <tip>'s`, and it stays open, said again in the log at each hold, until it is won back. A slower pace record
    is still the user's alone.
  - `BACK` was chosen before any figure was looked at: instruction counts are near-deterministic (a build's own figure
    again within a fraction of a percent), so a few percent is noise; the 25 % margin would let a land keep nearly all
    it cost.
- Self-tests: `main_holds.py` (held: figures kept; an alarm: the tip before it kept; under the margin but 20 % over
  that tip: told PARTLY once, kept open; no pace played: nothing known; within 3 %: over); `check_pace.py`'s holds
  as before.

The 768 case itself is closed already: Mishap's Stage 989 wins it back, judged against dc2acb181 (the inbox,
2026-12-23: from now on a fix forward is judged against the tip before the alarm).

No behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | figures on the hold's output; main_holds keeps the tip before the alarm, `won_back` | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
