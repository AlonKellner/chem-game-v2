# TDD 1109: a pace just over its limit is played again, and the least held

Tooling only: no behaviour of the lab, no record and no limit moves. How a limit is read does change, so it is the user's to accept.

An experiment's cost is held by the instructions its samples retire: a quarter over its record at most (Stage 676). One build's count
is not one number. `chem_tool pace mountain` on main's f294065b4, 2026-12-24, six runs one after another at a load of 14, `work_most` over
the record: 1.2609, 1.2388, 1.2345, 1.2387, 1.2338, 1.2602. Two are past 1.25, on main itself.

That night it cost a train: 1066, 944, 880 and 1054 were refused at 1.26, and made again merge by merge to find whose it was. Stage
1040, which changes no code of the lab, was refused at 1.26 too. Neither was excused beside main (Stages 974, 1074), as main's one
run had read 1.23 and so held.

What the machine adds to a run whose steps are its own is never negative. So a figure over its limit by no more than 5 % is played again,
three runs in all at most, and the least of them is held to the same limit. A figure within its limit stays the first run's, so
that playing more runs lowers no recorded ceiling (Flow's point).

| Phase | What | Test |
|---|---|---|
| 1 | `check_pace.py --hold` and `--update` (a train's floors): `near`, `least`, `played_least`; said with both figures | its self-test (ctest): noise passes after two runs or three; dear in every run is refused; far over is refused at once, unplayed; other steps, or no second run, change nothing |

Tried on the real tool: eight holds of mountain on that build, two of them just over (1.258 and 1.250), both held at 1.241 after three
runs; none refused. A slowdown of more than 5 % past the limit is refused as fast as before.

Left out: the parts of the long experiments (`--make-parts`), which have their own check beside main's; and mountain itself, 1.23 of its
record on main, which Speed has.
