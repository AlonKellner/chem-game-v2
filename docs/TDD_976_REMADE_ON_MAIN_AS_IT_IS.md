# TDD 976: a train made again at each merge starts from main as it is then

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 13:40)

- The game train 17a6d49bb was formed at 11:20 on main's f6d2c07a2. Its points' check took to 12:04.
- It was then made again at each merge, on f6d2c07a2 still, though five lands had moved main meanwhile.
- One of those lands, 953 at 11:55, had mended vapour's cost.
- 800 was left out over battery and vapour; at 13:25 the tip failed on kc and vapour, and 921 was blamed. Main passed both by then.
- About 75 minutes of the Mac's records and a train went for grounds that were already gone.

The records are made anew at each merge either way, so starting from the newer main loses nothing.

| Phase | What | Test |
|---|---|---|
| 1 | make_train(rebase=True): before the per-entry remake, main as it is (under PUSH_LOCK) replaces the base where the old base is behind it; it is said, and kept in REBASED[scratch]. conduct_once and remade_on ask for it, and settle over the new main. A stacked train (its base a train below, not on main) and the other callers keep their base. LAND_REBASE=0: as before. | train self_test_976: main moved between the forming and the making again: the second base is the new main; not asked: as before |
