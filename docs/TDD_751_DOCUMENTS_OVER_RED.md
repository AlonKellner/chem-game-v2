# TDD 751: documents over a failed gate are gated again

Tooling only: no behaviour of the lab and no record moves.

## Why

`commit_gate.judged` lets a tip take the verdict of the nearest gate below it when only documents changed since (Stage
447). A failed gate below a documents-only fix kept the fix red: 746's own gate failed on `changelog_form`, its fix was a
CHANGELOG edit, and `make land` refused it on the old failure until `LAND_RED=1`.

| Phase | What | Test |
|---|---|---|
| 1 | `judged`: a failed gate below is the tip's verdict only where nothing changed since (a sign-off). If documents changed, no gate judges the tip: it is asked again | `commit_gate --self-test`: documents over a failed gate give (None, None); a sign-off over one stays failed |
