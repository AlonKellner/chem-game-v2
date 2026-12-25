# TDD: Stage 1298, the puzzle play's test counts any number of puzzles

Main was red (run 51700853492, 5fe189cf4): ctest `chem_tool_play_puzzle` (Stage 1218) looked for "Puzzles: 1 of 2 solved",
and main had 13 puzzles by then. The game was right: "1 of 13 solved", `"solved": true`, the journal replayed.

- It looks for one solved of however many there are: `Puzzles: 1 of [0-9]+ solved`.
- **Why the train that landed it was green** (run 51698530358, with 13 puzzles in it): the entry was not run. No shard's
  log names it. A land's gate leaves an entry over its time limit (11 s; this one took 20 s in run 51624987724) to main's gate, unless it can tell that the
  change reaches it, and for a script it can tell only by `reads:` labels (`tools/gate_cache.py`, `reached_key`). This one
  had none. It is not a stale pass: an entry with no label is never kept from an earlier run.
- It is given its labels: `data`, and by file `data/puzzles.json` and its script, since `reached_by` matches files.
  A gate still runs the long entries it reaches cheapest first within its budget, so this makes the entry eligible, not
  certain to run.

The entry's own command, run by hand on this Mac with a build of main's 14 puzzles (Stage 1171 in it): it passes, all
its parts; with the old text it fails.
