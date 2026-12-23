# TDD 892: a train made again because main moved lands before other lanes land

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch and the Inbox, 2026-12-23 04:05)

Three game trains carrying 683 passed CI (03:14, 03:48, 04:00) and none landed. Each time, a smaller lane landed one or two branches during the train's 30 minutes of CI, over the same files (heating_curve's readings, lab.hpp, lab_vessels.cpp, data/sources.json), so the train was made again. The Inbox: hold every land, tooling and docs too, until it lands; the smallest lever, asked after.

| Phase | What | Test |
|---|---|---|
| 1 | settle, where a lane's first train passed and is made again because main moved, records it (train.protected.json: its branches, tip, main; on disk across a handover). Before another lane's passed train or direct land pushes, protected_wait holds it while the record stands: every branch of it is still queued, for 90 min at most (LAND_PROTECT_MOST_S). Checked each minute. | train self_test_892 |
| 2 | LAND_PROTECT_ALL=1 (default; the Inbox): every other land is held. LAND_PROTECT_ALL=0 (Watch's rule): only those that change a file the remade train changes. LAND_PROTECT=0: no hold. | train self_test_892 |

Asked after the land: whether the default stays every land or becomes the files-only rule once 683 is on main.
