# TDD 982: a land's refresh forgets only branches' records, never the train's files

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch and the inbox, 2026-12-23 15:05)

- 14:57: the game train measured main's pace parts into land/main-parts.dfa292f8b....json.
- 14:59: 981 landed, and land.py's refresh read every *.json in the land cache. a_state took the main-parts file for a branch's record. No branch has its name, so it was forgotten (unlinked).
- 15:05: check_pace --make-parts --beside failed (FileNotFoundError). Read as "pace's parts not made", it started the search for whose over eight stages, none at fault.
- The inbox had the old conductor's search stopped and the eight made again as one train (Flow, 15:13).
- The cache's own main_known.json, alarms.json, smooth_blame.json and timeouts.json were forgotten the same way, at every land.

| Phase | What | Test |
|---|---|---|
| 1 | land.TRAIN_FILES gains "main-parts." and "main-floors."; NOT_STATES gains main_known, alarms, smooth_blame and timeouts. The week's clean-up keeps the train's files a week as before. | land self-test: none of them a state; a stage's record one |
| 2 | train.main_parts_figures and main_floors make again a measure whose file is gone, rather than handing back its path. | train self-test |
