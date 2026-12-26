# TDD 1539: A pace debt is lowered by the stage that pays it

Tooling only: no record, no reading, no game code. Asked by Chem, 2026-12-26 03:03.

## The fault

An experiment slower than its record, accepted by a person, keeps its old ceiling and the accepted figure beside it
(`owed`, Stage 676). The figure is the largest of the machines that judge it: `sulfate`'s dearest sample is 3.25 G
instructions on the x86 runner, 3.05 G on this Mac (question 1427, 2026-12-25).

Any records run rewrote that figure as the smaller of the old and its own. As Stage 1364 landed, the train made
`sulfate`'s record again on the Mac (4c1a5583e), and 3.25 G became 3.05 G. With the 5 % over a debt that allows 3.20 G;
main counts 3.22 G on the runner. So main failed what had been accepted, with no code slower, and each stage reaching
`sulfate` was told so. The same run could take a debt out whole: under the margin on the Mac, over it on the runner.

## The rule

A records run (`check_pace.py --update`, `--record`, `--record-parts`; the train's and a stage's `make records`) leaves an
old debt's figures as they were accepted: neither lower nor gone (`debt_kept`). Only `make pace-work`, which the stage
that pays runs on purpose, lowers a debt or takes it out (and keeps who owed it, `paid`, Stage 1501).

What stays as it was:

- No limit is looser than the one a person accepted. The ceiling under a debt (`work_all`, `work_most`) still falls with
  any cheaper run.
- A run over the debt by more than its 5 % is refused.
- A new slowdown needs OWED or WHY.

What it costs: a debt paid by the way, by a stage that never owed it, stays until somebody runs pace-work. The hold says so
each time ("no longer dearer than its record: make pace-work ONLY=... takes its `owed` out").

Not taken: the machine's name beside each figure. Chem's other way; more to keep, and the figure is already the largest
of them.

`sulfate`'s own figure is put back by Chem's Stage 1538.

## Test

`check_pace.py --self-test` (`self_test_1539`), on `sulfate`'s figures: a records run counting fewer, and one under the
margin, leave the debt; pace-work lowers it; a run over it is refused; and the two ways in (`record --update`,
`write_work`) do as the rule says. It fails with the rule taken out.
