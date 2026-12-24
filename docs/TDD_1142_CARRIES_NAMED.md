# TDD 1142: make land CARRIES=stage-N: a signed stage below, stopped for what the top mends, carried by name

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 07:50)

946 (signed, request 676; Mishap's boiling mends) is made on 924 (signed, request 643) and holds its tip whole. The Inbox decided that 924 lands within 946 (requests 1020, 1048). But 924 was taken out at 18:23 on 12-23 for crucible_lab.1 and kept.1, which 946 mends. Its own land is refused by its pace hold, because its approved costs are in 946's data/pace.json. Stage 1060 carries a stage below only where it left by "conflict", so 946 has stood "held: made on Stage 924, Stage 924 not queued" since 12-23 16:00.

| Phase | What | Test |
|---|---|---|
| 1 | `make land CARRIES=stage-N[,stage-M]` on the top writes the names into its queue entry. carried_below carries a named stage below whatever it left by, where it is signed and its signed head (else its last queued tip) is an ancestor of the top's tip. It is named, so a stage stopped for a fault is never carried in silence. The top's own gate and pace hold judge both whole, and main notes it as 1060 does. | train self_test_1142 (@beside) |
