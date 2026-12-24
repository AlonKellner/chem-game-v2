# TDD 1063: a run of some experiments alone is estimated as its own

Tooling only: no behaviour of the lab and no record moves.

## Why (Playtest's 1039, the inbox, 2026-12-23)

`make pace-hold` was refused twice by the slots (437 s estimated, over LOCAL_MOST_S's 300 s). The narrower form the refusal itself suggests, `ONLY='hydrate fizz'`, got the same 437 s estimate and was refused too. The slots' history keys a run by its --name alone, so two experiments were judged as the whole catalogue.

| Phase | What | Test |
|---|---|---|
| 1 | Makefile ONLY_KEY: pace-hold, pace-work, pace-parts and study pass name their run "NAME [N only]" where ONLY or ID names N experiments. Such a run is estimated from runs of as many, and is not refused on an estimate before one has run. The whole catalogue's key is as it was. | `make -n pace-hold ONLY='hydrate fizz'` names "pace-hold [2 only]" |
