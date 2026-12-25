# TDD 1360: a gate is judged by what main failed when it ran

Tooling only. No behaviour of the lab, no test limit and no record moves.

On 2026-12-25 at 09:31 the conductor put Stages 1209, 1232 and 1288 out of the queue, all signed, and their train, whose
full gate was running, was made again without them. Each one's own gate of 06:30 had failed on `chem_tool_play_puzzle`
alone. Main failed it too, since the day before; Stage 1298 mended it at 07:25. While main failed it the conductor passed
such gates by (Stage 337), and it had boarded all three. When main's own run passed the entry, it left the list of main's
known failures, and the same gates, judged by the list of now, were red.

- `tools/alarms.py`, `note_known`: what leaves main's known failures is kept a day as `mended`, in the same file
  (`land/main_known.json`), with when main's newest judged run began (`ci.NEWEST_JUDGED`): main was mended by then.
- `tools/train.py`, `own_gate`: a gate that began before that is passed by for those entries as well. A gate begun after it
  is not, nor one with another failure beside it, nor an entry main had failed for over a day (expired).
- `tools/errors.py`: the ledger judges alike. It said at 09:31 that two trains of 06:32, which had passed by main's known
  failures, had failed.

What it lets by is boarding alone. The train's full gate runs the entry on the merged build, where main's mend is, and
nothing is forgiven there that main passes.

Tests: the self-tests of the three tools (Stage 1360's lines).
