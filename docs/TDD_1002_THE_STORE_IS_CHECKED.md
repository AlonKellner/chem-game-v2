# TDD 1002: the flame store is checked, not remembered

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23; the Inbox asked for phase 2)

Main's Windows build was cut at its 100 minutes (platforms run 51371895609, 17:25). The runners take the burners' flame fields
from a store (Stage 505), and it held none of Stage 648's: 42 columns of main's were solved there instead. This Mac had shared
them and noted so; the store has since been cut to 395 rungs, the size of one older tree's own set. The tool from before
Stage 761 leaves that: it keeps 300, or its own tree's where they are more (that a branch with it did so is inferred, the
store keeps no history). The note was never held to the store, so no gate shared them again. Linux's runners have their own
cache and showed nothing.

| Phase | What | Test |
|---|---|---|
| 1 | A share notes its rungs' names beside its inputs' key; before a runner builds, they are looked for in the store (about 2 s), and shared again where any was dropped. The store not read: gone on with, as before | `flame_fields.py --self-test`: dropped by another's share, a share that fails, a note without names, no network |
| 2 | The flames' store is a new ref, `refs/store/flame-rungs-2`. A stale branch runs its own old tool, which no check here could stop; it shares to the old ref, which nothing new reads | the same: the ref's name |

The old ref stays for the branches that have not merged this. The new one began as a copy of it with main's rungs in (482).
