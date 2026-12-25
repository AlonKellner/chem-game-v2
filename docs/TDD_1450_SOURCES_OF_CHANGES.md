# TDD 1450: what a branch changes in data/ it says in data/sources.json

Tooling only: no behaviour of the lab, no limit and no record moves. The findings ledger's Q-5 (QA, 2026-12-25); the
design Gate's and Watch's (compare with main, no pinned hash: two branches adding rows to one list would conflict on
it), the form Chem's (the data's owner).

## The hole

`data_sources` (`tools/check_sources.py`) holds every value of data/ to one entry by its path. A list's unnamed rows
are one path (`.../viscosity/#/mpa_s`), and a CSV file one value, so a row added, removed or changed under a sourced
list or table asked nothing of its entry. Shown on main at da959a7ec: water's viscosity given a row
`{"celsius": 200, "mpa_s": 999}` in data/liquids.json, `check_sources` still said "18654 values in data/, 956 entries;
0 failures". 15,988 of the 18,654 values stand under a `*`, `**` or `#`; the 54 CSV files hold 57,550 cells behind 54
values.

## The check

| What | Where |
|---|---|
| data/ against the merge base with main, by unit: a list of unnamed rows a multiset of its rows (moved: no change; a value changed in a row: a row removed and one added); a CSV its lines; any other value alone | `tools/check_source_changes.py` |
| A changed unit under an entry that is no design needs one such entry's text changed in the branch (more than its spacing; a new entry counts); it fails naming the unit, its rows printed beside the entry's text (a CSV: how many, the first 20) | the same |
| A design entry's changes printed, not held | the same |
| No base (a shallow checkout, no main): fails and says so | the same |
| In every branch's commit gate: gate.yml's `verdict` job (full history, the branch merged with main's rev), against that rev; a failure turns the verdict red, so `make ask` refuses the run | `.github/workflows/gate.yml`, step "the data's changes said" |
| Its self-test: the 999 mPa s row fails; its entry changed passes; a spacing-only change fails; a changed value fails; a moved row passes; a design change passes, printed; a CSV of 30 new rows prints 20; a train of two branches, each sourced, passes on the merged tree | ctest `data_source_changes_self_test` |
| By hand: `make source-changes [BASE=rev]` | `Makefile` |

Not judged: rows already on main (no guessing at their sources), main's own runs and the trains (each branch is judged
by its own gate before its ask), data/models/<id>/ (held to its own sources.json).

## Measured

Replayed over main's last 30 merges that touched data/ (Stages 1167 to 1391): none would have failed, so no stage
would have paid for it; the changes they made were under design entries or came with their entries' words. On the
Mac 0.7 s (only the files that differ from the base are read at it).
