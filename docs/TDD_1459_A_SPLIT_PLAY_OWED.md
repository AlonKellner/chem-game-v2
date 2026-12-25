# TDD 1459: a split play's debt, by a command

Tooling only: `tools/check_pace.py`, `Makefile` (`pace-work`). No behaviour of the game, no record and no limit changes.

**What happened**, 2026-12-25 (Pack, Stage 1345): alum's play became shorter (261 samples, 320 before) and dearer, and the inbox
accepted the rise as owed to Stage 1376 (q1392). No command could write it. `make pace-work OWED=` sends a split experiment to
its parts alone, and the parts are refused against the old whole ("the whole's record is another play's"). `--update` takes
no words, so it refuses a dearer whole; and it drops the old parts, so the new ones would have been held to nothing.

**The change**:
1. `make pace-work ONLY=id WHOLE=1 OWED='...'` (or `WHY='...'`): the whole is played and its row made again by `lowered_row`, as
   every other row's. With `OWED` the old ceilings stay and the dear figures go beside them; the CPU's floor (`worst`) stays too. Then the parts are played, each held
   to the old part's ceiling. If any of it fails, `data/pace.json` is left as it was. Without words it refuses.
2. `--why` and `--owed` given together are each read up to the next flag. The second one's words went into the first's.
3. A new debt on a row that still owes an old one keeps the old one's words before its own. Demo's lost Speed's.

**What it does not do**: accept anything. A slower pace is accepted by the user, or by the inbox under its pace authority, and
the words name it. A train's own remaking (`--update` without words) is as before.

**Test**: `check_pace --self-test` (`self_test_whole`), with made-up runs: owed and why; a stretch lost, no words, not in parts and none
named, each leaving the file as it was.
