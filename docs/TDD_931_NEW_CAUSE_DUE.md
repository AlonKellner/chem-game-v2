# TDD 931: an acknowledged red of main that gets a new cause is due again

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 07:45)

The ledger keeps main's holds under one key, `main_hold`, and each of main's workflows under one, `main_red:NAME`. Vapour's hold
failed (Stage 802) and was acknowledged for eight hours. Another experiment made dearer in that time would have stood under the same
key and the same acknowledgement: listed, and due to nobody.

| Phase | What | Test |
|---|---|---|
| 1 | An error has `causes`: a hold's as asked (Stage 868: "pace vapour 1.63"; the figure changes only where it is worse), a run's address, and the names of its failed jobs while it still runs (a shard's number left out) | errors_self_test |
| 2 | Told, acknowledged or escalated, it keeps the causes it had as `known`; one that is not among them makes it new again, its note naming it, and the Inbox told again where it blocks | the same cause: quiet; one more: due; one fewer: quiet; acknowledged before this stage: quiet |

## Left

A finished run of main's is one cause: what failed in it beside what is known is read by who looks. Two failures in shards of one job
are one cause while the run goes on.
