# TDD 1062: a passed game train's verdict carries over append-only registries

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of 2026-12-23; the inbox's answer to q912)

Nine game trains passed CI and were made again when main moved under them: 194 CI minutes. All but 13 minutes came from game lands, the two game lanes undoing each other's verdicts. In four of them the files both changed were append-only registries alone, data/sources.json above all: 72 minutes (93ba 24, a4a1 15, 335a 19, ba4f 14).

| Phase | What | Test |
|---|---|---|
| 1 | train carried_over (game): files both changed that are append-only registries (data/sources.json, data/simplifications.json, data/references.json, data/references_todo.json, data/CREDITS.md, and native/CMakeLists.txt where both sides add test lines alone) do not gate the train again. Its verdict carries, merged again on the new main (remade_on; a conflict there is made again as before). | train self_test_1062 |
| 2 | Their own checks (data_sources, credits_drift, which writes the credits and compares them byte for byte, simplifications_drift, and references, Stage 1040's registry check) run here on the merged tip before it lands (RECHECK, recheck_here). A failure there gates it again on CI. | train self_test_1062 |
| 3 | Any other file both changed is gated again as now. Main's verification after is the backstop. LAND_REGISTRY_CARRY=0: gated again, as before. | train self_test_1062 |

Next (q912, step 2), after a day of data: the second game lane boards only branches whose non-registry files are apart from the first lane's train. To be shown against its idle time; 109 minutes today.
