# TDD 1117: a train lane standing idle is an error, and a silent conductor whose process lives is not down

Tooling only: no behaviour of the lab and no record moves.

Two faults of the ledger (`make errors`), both met on 2026-12-24:

- Unseen: the game lane's thread ended without a word at 00:44 with branches ready. `conductor_down` asks for 15 minutes of
  silence of the whole log, and the tooling lane's lines were in it all the time.
- False: at 04:16 `conductor_down` was told while the conductor was making a train's records, 17 minutes without a line. Of
  12-22 to 12-24 its log was silent for over 10 minutes 28 times, the longest 57.

| Phase | What | Test (`errors.py --self-test`) |
|---|---|---|
| 1 | `lane_idle` (Flow's; the Inbox told at once, as of all that holds every land): branches ready (queued, on no train, not held behind another), and no lane of their kind with a train for 15 minutes. Read from the lanes' locks (`train.lane_elsewhere`), not from the log | the night of 12-24 fires; a train on either lane of the kind, less than 15 minutes, every branch held, an empty queue do not |
| 2 | `conductor_down`: no process holds `conductor.lock` and 15 minutes of silence, as before; with its process alive, an hour | 20 minutes silent and alive does not fire, 70 does; 20 silent with no process does |

Run on the machine as it was at 04:45: the conductor alive, two lanes with trains, nothing told.

Since when a lane is idle is kept in `land/lanes_idle.json`, written at each reading (every 150 s).
