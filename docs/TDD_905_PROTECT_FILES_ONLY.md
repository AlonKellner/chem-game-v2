# TDD 905: a remade train's hold, files only by default

Tooling only: no behaviour of the lab and no record moves.

The Inbox, q550 (2026-12-23, after 683 landed at 05:13): Stage 892's hold covers only lands that change a file the remade train changes. A land apart from its files can't void its verdict.

| Phase | What | Test |
|---|---|---|
| 1 | LAND_PROTECT_ALL defaults to 0 (Watch's rule); =1 holds every land, as 892 did for 683. | train self_test_892 (both modes) |

If a remade train is starved again under files-only, the Inbox and Watch are told at once.
