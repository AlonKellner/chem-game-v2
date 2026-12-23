# TDD 940: make pace-parts RECUT=1: a re-cut's part ceilings made again, held to main's build on that cut

Tooling only: no behaviour of the lab and no record moves.

## Why (the user, 2026-12-23, inbox q529; the Inbox's request after 875)

The user's re-cut rule: an experiment whose part points are chosen again is judged by its total; its part ceilings are made again, held to 25 % against main's build on the same cut.

Before this stage, `make pace-parts` refused a part over 25 % of its old ceiling, which was measured on the old cut, and took no WHY. pace-work's WHY writes work ceilings only (Torch found this). Torch (648, 721, 753) and Pack (675, 786) wait for a way to write the rule.

| Phase | What | Test |
|---|---|---|
| 1 | check_pace.py `--make-parts TOOL IDS --recut MAIN_JSON --why WHY`: each part's figures (steps, samples, instructions; both caps) held to main's on the same cut at the rules' work_over (25 %), not to the old cut's ceiling. Within it, the parts are written as played with WHY beside each (`work_why`). Over it, main's figures not had, or no WHY: refused, nothing written. | check_pace --self-test (re-cut) |
| 2 | train.py `main-parts IDS`: main's build (origin/main, its own worktree main-parts-recut, one session at a time) plays this tree's cut (Stage 875's main_parts_figures, cut_from the cwd); prints the JSON's path. | used by phase 3 |
| 3 | `make pace-parts RECUT=1 ONLY='ids' WHY='the user's words'`: the two above in turn; refused without ONLY/ID or WHY. | `make -o core pace-parts RECUT=1 ONLY=alum`: refused, no WHY |
