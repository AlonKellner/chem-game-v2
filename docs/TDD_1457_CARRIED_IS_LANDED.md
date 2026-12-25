# TDD 1457: carried is landed

Tooling only: `tools/alarms.py`, `tools/errors.py`. No behaviour of the game, no record and no limit changes.

**What happened**, 2026-12-25: Torch was told "stage-721 out of the queue for 13.8 h". 721 had been on main since 13:18, within
Stage 1179, which carried it with four others. `out_alarms` knew a stage as landed by a merge named for it ("Merge Stage 721"),
and a carried one has none. The errors' ledger, by its news and its land state, held the same row.

**The change**: `tips_on_main` asks git whether the branch's tip on origin is on main, under whatever name. Where the branch is
deleted on origin, it asks for the tip the train last had. Both tools leave such a branch out.

**What is still told**: a branch with a commit main does not have, a sign-off commit pushed after its work was carried
included. Its owner can say so with `make land-out` or `make errors`; the other way round, unlanded work would go unseen.

**Test**: `alarms --self-test`, a small repository: a branch carried, one with a newer commit, one deleted on origin and carried,
one deleted and never merged, and one with no tip known.
