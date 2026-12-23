# TDD 993: a passed train is not held for another lane's over the documents both change

Tooling only: no behaviour of the lab and no record moves.

## Why (Flow's measure of train.log, 2026-12-23, 00:00 to 16:06 UTC; the inbox's answer to q686)

The day's biggest loss was passed trains held for another lane's train (Stage 892's protection): 22 holds, 478 train-minutes, 288 minutes of wall time. Of those, 230 train-minutes cited docs/ARCHITECTURE.md alone ("both change docs/ARCHITECTURE.md"), and more cited it beside other files. The longest hold was 74 minutes, 07:13 to 08:27, for stage-850. These documents merge apart: by the added driver, or as documents for carried_over's soft files. Every stage adds its lines to docs/ARCHITECTURE.md, so the protection held nearly every pair.

| Phase | What | Test |
|---|---|---|
| 1 | protected_against drops the files that merge apart (merged_apart: soft_file's documents, data/CREDITS.md) from those both change. A hold is only for a file that does not. | train self_test_892_files: docs/ARCHITECTURE.md and data/CREDITS.md both changed: not held |
