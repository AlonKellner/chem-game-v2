# TDD 1159: a pace hold takes the slots its longest experiment leaves busy, not five: the same wall, fewer slots

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox, 2026-12-24: where a native/ land's pace hold spends its slot-hours)

In the 24 h to 10:00 the lands' holds took 48 slot-hours on this Mac:

| Part | Slot-hours | Waiting (h) | Runs |
|---|---|---|---|
| counting (`make pace-hold`, five slots each) | 44.9 | 22.8 | 92 (27 failed) |
| building chem_tool (the compiler cache: a median of 10 s) | 2.6 | 7.6 | 100 (54 quick) |

All 88 short experiments, played as a hold plays them (five side by side, the dearest first) on main's build of 05:51, took 263 s of wall and 1064 s of the slots' time. triiodide alone took 263 s, and the other 84 took 801 s between four slots. So 19% of the hold's slot time was idle. On four slots, dearest first, the wall is 266 s. On three it is 355 s, and on two 532 s.

| Phase | What | Test |
|---|---|---|
| 1 | `check_pace.played` keeps each experiment's seconds as played (this Mac's, in ~/Library/Caches/chem-game-v2/pace/hold_times.json). `slots_for(ids, most)` is the fewest slots whose dearest-first wall is within 5% (and 1 s) of the full width's. Where any experiment's seconds are not known, it is the full width. | check_pace self_test_1159 |
| 2 | `make pace-hold` asks those slots (`--slots-for $(JOBS) $(ONLY)`): every hold, a land's or main's. What is held, and to what, is as before. PACE_SLOTS_FIT=0: the full width. | check_pace self_test_1159 |

## Found on the way (Watch)

ethanol_rises, spin_a_solution, isopycnic and sedimentation_equilibrium end under `pace` at a step's 20000 s wait, as docs/TDD_923_LONGEST_WAITS_PACED.md says they always have. Their steps are held on GitHub by verify_golden, but their instructions by no hold, since check_pace passes over a run that does not complete. The hold's last line now names them and their count, rather than passing them quietly (phase 3). Played in full, they would add about 700 s, 217 s and 215 s of CPU, and this stage would then take three slots for the same wall rather than five.

| Phase | What | Test |
|---|---|---|
| 3 | `check_pace --hold`'s last line names the experiments that did not complete under `pace`, with their count. What fails is as before. | check_pace's self-test |
