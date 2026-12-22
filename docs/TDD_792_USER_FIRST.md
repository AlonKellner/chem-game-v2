# TDD 792: the user's own runs take the slots first

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, urgent, 2026-12-22)

The user ran `make run` for a look at stage-738. It waited for the Mac's slots at a load of 23 and never got them. The
standing rule is that the user never waits on a build. `make play-ready`'s build (`native`, LOCAL=gpu) was exempt from
refusal, but it still waited in the slots' queue behind every session's runs.

| Phase | What | Test |
|---|---|---|
| 1 | `SLOTS_FIRST=1`: the run's ticket sorts ahead of every other ("0-"), it is never refused, and it takes whatever slots are free (one at least, its jobs cut to them). With none free after `SLOTS_FIRST_WAIT_S` (10 s), it runs over the cap, holding no slot. | `self_test_792`: every slot held and a run of their holder going; the first run ends in under 4.5 s and says it went over the cap |
| 2 | The Makefile exports `SLOTS_FIRST=1` for `make run` and `make play-ready`, and through them for every prerequisite they build (`native`). A session's `make play-ready` for a look takes it too. | `make -p play-ready -n`: SLOTS_FIRST = 1 |
