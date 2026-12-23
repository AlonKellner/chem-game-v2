# TDD 823: a stage whose entry is on main holds nothing

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-22 21:35)

787 rode 815's land at 21:14 unnamed: its commits and its `Unreleased` entry are on main. At 21:35 it left the queue on
its own gate's failure. From then on, every branch that merged main carried "Unreleased, Stage 787" and was held as
"made on Stage 787, not landed, and Stage 787 not queued" (Stage 687's hold, Stage 794's warning): 816 at 21:35, 713 at
21:36, and every branch after them that merges main.

A stage whose entry is on main has landed for this purpose: its commits are there, so a branch carrying them waits for
nothing.

| Phase | What | Test |
|---|---|---|
| 1 | `on_main`: hold_stacked counts as landed main's released stages and the stages whose Unreleased entry main holds | `train --self-test` (Stage 687's case: 676 on 668, 668's entry on main: it rides) |
