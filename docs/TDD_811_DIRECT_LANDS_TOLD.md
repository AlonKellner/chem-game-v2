# TDD 811: a direct land says what judged it; a branch changing records goes by a train

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, 2026-12-22 21:00)

Tonight's tooling stages (767–807) landed directly through a helper that counted a branch's own gate as passed before
it ran. The log said "its own gate passed"; their self-tests, run here, were their real gate.

Separately, 670 landed directly on its own gate. That gate's budget left alum's entries out, and 670 had moved alum's
points without its pace parts. Main has been red since 19:41, about 200 runner-minutes for each train that failed on it.

| Phase | What | Test |
|---|---|---|
| 1 | The conductor itself: a tooling-only branch (tools/, .github/, docs/, the Makefile, CLAUDE.md, the versions) with no own-gate verdict yet lands alone where the scripts its change reaches (`gated_reached` on its own files) pass here. The log says "self-tested (tooling)". One reaching a binary of the game's waits for its real gate, as does every other branch. | `self_test_811` |
| 2 | A branch that changes a record (bench/, data/pace.json, data/times.json) never lands alone. Its train is not marked for the commit tier (Stage 775), so its full gate runs every record. | `self_test_811`: "changes records"; `records_changed` |

`LAND_SELF_TESTED=0`: the real own gate alone.
