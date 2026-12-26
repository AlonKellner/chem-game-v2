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
| A new or changed row passes too when it holds a "source" of its own that no row of its list had (Chem's rule, 2026-12-25): a new row from a paper the list already cites names its table or page; a new value beside its row's unchanged source fails | the same, `own_source` |
| No base (a shallow checkout, no main): fails and says so | the same |
| In every branch's commit gate: gate.yml's `verdict` job (full history, the branch merged with main's rev), against that rev; a failure turns the verdict red, so `make ask` refuses the run | `.github/workflows/gate.yml`, step "the data's changes said" |
| Its self-test: the 999 mPa s row fails; its entry changed passes; a spacing-only change fails; a changed value fails; a moved row passes; a design change passes, printed; a CSV of 30 new rows prints 20; a train of two branches, each sourced, passes on the merged tree | ctest `data_source_changes_self_test` |
| By hand: `make source-changes [BASE=rev]` | `Makefile` |

Not judged: rows already on main (no guessing at their sources), main's own runs and the trains (each branch is judged
by its own gate before its ask), data/models/<id>/ (held to its own sources.json).

## Measured

Replayed over main's merges, newest first, until twelve had changed rows of a list or a CSV under an entry that is no
design (148 merges touching data/ read, back to Stage 648): two would have failed, the rest passed.

| Merge | Unit | What it changed | Its entry |
|---|---|---|---|
| Stage 1222 | `flame.json/model/chloride/at_umol` | 8.0 to 4.0 | measured (Meyerriecks and Kosanke), its text unchanged |
| Stage 898 | `solutions.json/pairs/#` | three bromide Pitzer rows added, each with its own `"source": "PHREEQC v3 pitzer.dat (Stage 898)"` | measured, its text unchanged |

Stage 1222's was a real silence, and its value right (Chem's reading, checked here against main before 1222): the
chloride is a loop's drop (`model/drop_ml`, 20 uL then 10 uL) of 0.2 M CuCl2, two chlorides to each, so 8 then 4 umol.
Its entry now says so. Stage 898's rows say their source each, so under Chem's rule they pass: 1 of the 12 fails.

Rows a merge only takes away ask no source (what stays is what was sourced), and a list whose rows hold no number (an
author's names, a step's words) is no data list. On the Mac 0.7 s: only the files that differ from the base are read
at it.

## Its limit

It judges a branch's own commit gate: a row added by hand in a merge after that gate (a train's conflict mended) is
not seen until the next branch's gate that changes that list. A base that cannot be read fails the step, saying so.
