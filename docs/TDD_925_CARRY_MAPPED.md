# Stage 925: carry_record and carry_record_over mapped under coverage

The two carry studies (`chem_tool study carry`, Stage 578/583) never ended under coverage: stopped at 150 minutes in
every whole run, written down as `stopped-1` (Stage 879), they had no map. Unmapped, they always ran: 5 233 s of every
six-hourly ASan run on main (2 116 and 3 117 s), and main's gate ran them again at each change to the game (442 and
625 CPU seconds in its run of 05:16; Gate).

## Why

They run the optical pass's frames on the CPU in `in_pieces` (`optics_frames.hpp`) on `LAB_THREADS=4`. Clang's
coverage counters are shared and not atomic: four threads in the same per-pixel loop fight over their cache lines.
Measured on GitHub's Linux runners, the coverage tree (RelWithDebInfo), the whole `carried.json` play, one job each
(run 51274721217):

| LAB_THREADS | Outcome |
|---|---|
| 4 | not done at the 3 300 s limit |
| 1 | done in 1 398 s |

## What

- In the coverage tree alone (`CHEM_COVERAGE`), `carry_record` and `carry_record_over` run on one thread
  (`LAB_THREADS=1`, one processor). Under ASan and in the gates they keep four: the threads are part of what they test.
  The three-hourly runs stop at 3 600 s, so they fit there too.
- With one thread `in_pieces`' pool is not reached by them; `carry_torn_without` (the same study, four threads, mapped
  already) reaches it.
- Their `stopped-1` stubs are not cleared here: the nightly whole run (02:17 UTC) tries every entry, and maps them.

No behaviour of the lab changes and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The runner's measure, four threads against one | done |
| 2 | One thread in the coverage tree | done |
| 3 | Sign-off (the inbox), land PRIORITY=1 | |
| 4 | After the nightly whole run: both mapped; their items against carry_torn_without's, and whether the cover keeps them | |
