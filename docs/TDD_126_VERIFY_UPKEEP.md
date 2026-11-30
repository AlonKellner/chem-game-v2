# TDD 126: Main's verification keeps its own code and its maps current (Stage 126)

## The request

The user, 2026-11-30, after Stage 123 (the sanitizers run the cover): "Proceed" (TDD 123's phase 4: the first
verification with a cover map, timed, and short tests for what only the long plays still run).

## What was found

- **The daemon ran the code it started with.** The verifier's daemon started at Stage 122's land went on with Stage
  122's `verify_main.py` after Stage 123 landed: 7449df1's verification ran the sanitizers without the cover. Stopped
  (its own processes alone) and started again from main; its release passes were kept by the cache.
- **The cover, measured** (7449df1, after Stage 117's adaptive steps; the cover map seeded from c5a8b0d's profiles):

  | verification | wall | the sanitizers |
  |---|---|---|
  | 827ab3d (every entry, uncached) | 10,554 s | every entry |
  | c5a8b0d (Stage 122: what changed) | 6,465 s | 554 entries, 82 min |
  | 1eab3c9 | 5,910 s | |
  | 7449df1 (Stage 123: the cover) | 1,486 s | 635 entries (357 the cover chose, 278 it did not hold), 1,359 s; 605 left to the week's run |

- **Stage 117 shortened the long plays**: in the release tree, `demo_record.1` 17 s (421 s before), `ui.9` 25 s
  (452), `tutorial.1` 33 s. Under the sanitizers the longest left are `controller.4` (1,006 s) and `ghost.1` (881 s);
  the run's 14,245 s of entries on 12 cores took 1,359 s, so no single entry bounds it any more. A short test for
  `controller.4`'s lines was tried and not kept: its cost is the control itself (a controller acts at every step, so
  Stage 117's longer steps do not apply), and the short one took 61 s against the long one's 80.
- **Maps left old**: after a verification the map was made again only for the entries that ran in the release tree;
  an entry whose test file changed but whose pass came from the cache kept an old map, and the cover could not hold it
  (276 after the stopped run).

## The design

- **The daemon runs itself again when its code changed** (`tools/verify_main.py`): between verifications it compares
  its file's content with what it started with, and `exec`s itself (the same process).
- **Old maps made again** (`impact.py map --stale`, `IMPACT_STALE=1`, set by the verification): every binary entry
  whose map of its reach or of its lines is missing, of another version, or made before its test file last changed.
- **A refused push tried again** (`tools/land.py`: twice, a few seconds apart; chem-game-v2-44 saw one refusal).

## Phases

| Phase | What | Status |
|---|---|---|
| 1 | a land's push tried again | done |
| 2 | the daemon on its current code; the stale daemon restarted on main | done |
| 3 | the cover measured on 7449df1 | done |
| 4 | old maps made again after a verification | done |
| 5 | signed off by the user, 2026-11-30: "Approved, land and proceed" | done |
