# TDD 970: make pace-parts RECUT=1 says why main's parts were not measured

Tooling only: no behaviour of the lab and no record moves.

## Why (Torch, 2026-12-23 12:09 and 12:27)

Torch's re-cut of 753 (alum) failed twice, fast, with "its pace parts not measured on the train's cut (code 1)" and nothing else said. Played by hand, main's build at 753's cut ran all four parts to completion. Two things were silent:
- the step that failed (make core, or the parts' play);
- the play's own words (check_pace's parts_figures sent each part's stderr nowhere).

| Phase | What | Test |
|---|---|---|
| 1 | check_pace parts_figures: each part's stderr kept beside its JSON. A part that exits non-zero is named on stderr with its code and its last three lines. | check_pace --self-test (unchanged cases) |
| 2 | train.py main_parts_figures: a failure names its step (make core, or check_pace.py --parts-figures) and the last six lines that step said. These go to the train's log, and to `make pace-parts RECUT=1`'s stderr. | train self-test |
