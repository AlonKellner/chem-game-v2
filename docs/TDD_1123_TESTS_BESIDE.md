# TDD 1123: a train.py stage's self-test sits beside its code, run by a registry, not a shared list

Tooling only: no behaviour of the lab and no record moves.

## Why

On 12-24 each of seven tooling stages (1089, 1090, 1092, 1093, 1103, 1106, 1108) added its self-test at the same two lines of tools/train.py: its function above `self_test_1067` and its call after `self_test_1067()`. So each land left the others conflicting with main: main was merged into them again three times in five hours, and each time cost a self-test (4 to 10 minutes at the Mac's load) and a turn in the queue.

| Phase | What | Test |
|---|---|---|
| 1 | `@beside` marks a self-test written beside the code it tests; `--self-test` runs every marked one (BESIDE) before the list. A new stage adds no line to the list and no function at a shared place, so two stages' tests merge apart. | train self_test_1123 |
