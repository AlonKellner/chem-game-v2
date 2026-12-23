# TDD 877: a queued tip whose merge changes nothing on main is dropped

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23)

Stage 859 landed three times: 50d61e233 at 01:27 with its changes, then 6347c13c9 at 01:28 and b2fb46c04 at 01:33 with no file changed. After its first land it was queued again at dc60ac0f4, a tip that only merged main in.

869's guard drops a tip only when main already has it as an ancestor; dc60ac0f4 isn't one. Each empty land moves main under the trains in flight and starts their checks again.

| Phase | What | Test |
|---|---|---|
| 1 | merges_nothing(tip, main): git merge-tree --write-tree main tip gives main's own tree (a conflict counts as a change). already_on_main drops such a tip as it drops one main has: out of the queue, its outcome landed, said. | train self-test (859's dc60ac0f4 on 50d61e233 changes nothing; 859's own 283ae8661 on 720eafcc8 does; skipped in a shallow checkout) |
