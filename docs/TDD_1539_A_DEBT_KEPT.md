# TDD 1539: A pace debt goes when the machine that judges it says so

Tooling only: no record, no reading, no game code. Asked by Chem, 2026-12-26 03:03.

## The fault

An experiment slower than its record, accepted by a person, keeps its old ceiling and the accepted figure beside it
(`owed`, Stage 676). The figure is the largest of the machines that judge it: `sulfate`'s dearest sample is 3.25 G
instructions on the x86 runner, 3.05 G on this Mac (question 1427, 2026-12-25).

Any records run rewrote that figure as the smaller of the old and its own. As Stage 1364 landed, the train made
`sulfate`'s record again on the Mac (4c1a5583e), and 3.25 G became 3.05 G. With the 5 % over a debt that allows 3.20 G;
main counts 3.22 G on the runner. So main failed what had been accepted, with no code slower, and each stage reaching
`sulfate` was told so.

The paying stage's own act did the same: Stage 1364 took `sulfate`'s debt at 100x out (1.59 G, question 1444) on the
Mac's 1.22 G, where the runner counts 1.54 G against the 1.44 G allowed (Chem, 03:15).

## The rule

A records run (`check_pace.py --update`, `--record`, `--record-parts`; the train's and a stage's `make records`) leaves an
old debt's figures as they were accepted: neither lower nor gone (`debt_kept`). So does `make pace-work` alone.

`make pace-work ONLY=... PAID=RUN` takes a debt out (and keeps who owed it, `paid`, Stage 1501), for the rows that gate
RUN's pace job said are "no longer dearer than its record" and not too near to tell (`paid_there`). RUN's commit must be
one the tree holds (`paid_on`). A debt partly paid is said anew by a person's OWED=, with its new figures.

What stays as it was:

- No limit is looser than the one a person accepted. The ceiling under a debt (`work_all`, `work_most`) still falls with
  any cheaper run.
- A run over the debt by more than its 5 % is refused.
- A new slowdown needs OWED or WHY.

What it costs: the paying stage gates once before it can take its debt out; and a debt paid by the way, by a stage that
never owed it, stays until somebody does. The hold says so each time, with the command.

Not taken: the machine's name beside each figure. Chem's other way; more to keep, and the figure is already the largest
of them.

`sulfate`'s own figure is put back by Chem's Stage 1538.

## Test

`check_pace.py --self-test` (`self_test_1539`), on `sulfate`'s figures: a records run counting fewer, and one under the
margin, leave the debt; a run over it is refused; `record --update` keeps it, pace-work alone keeps it, pace-work with the
runner's word takes it out; a gate's log is read, the rows too near left out; a run of a commit the tree does not hold is
refused. It fails with the rule taken out.
