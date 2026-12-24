# TDD 1131: the git upkeep waits for its slots, and is watched

Tooling only: no behaviour of the lab and no record moves. A fix forward of Stage 1125.

Stage 1125 landed at 06:01 on 2026-12-24, and its first maintenance, at that land, did not run: `slots.py` refuses a run that would
wait over 300 s for this Mac (code 75) unless it is `LOCAL=only`. The Mac's slots are full most of the day, so it would have been
refused at nearly each land, and git's own upkeep is off since 05:13: nothing would have tidied the repository (9806 loose objects by then). Its
self-test ran a stand-in for the slots, and its one run by hand was not due; neither met the refusal. Watch found it by looking after the land.

| Phase | What | Test |
|---|---|---|
| 1 | `git_upkeep.py in_slots` runs with `LOCAL=only` and its reason: it waits, as a land's hold does | `git_upkeep_self_test`: what `slots.py` is given |
| 2 | `errors.py`: `repo_upkeep`, over 20000 loose objects (three times the bound at which the upkeep is due), or three maintenances at once | `errors_self_test`: each of the two alone, and neither at 12000 and 2 |
