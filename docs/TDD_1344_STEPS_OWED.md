# TDD 1344: steps the inbox accepts are owed beside the old cap

Tooling only: `tools/check_pace.py`. No behaviour of the lab moves. Asked of the inbox as question 1356 (answer A), found
by Mishap on Stage 946.

A slowdown in instructions that is accepted keeps the record's ceiling, with the figure accepted beside it as `owed`,
itself a ceiling (Stage 676). Steps had no such place: the check never looked at `owed` for them and no tool wrote them.
What was accepted for Stages 693 (question 1333) and 946 (question 1352) was typed over the old caps in `data/pace.json`,
with the old figures left in the words beside it alone, and nothing said that the debt was open.

## What it does

- `owed` holds `all_steps` and `most_steps`, at the ordinary cap and at 100x. The old cap stays in the row.
- A run over the cap (and its 10 % margin, as ever) and within the figure owed is said as known, and passes. **No margin
  over the figure owed**: one step more fails. Typed by hand, the 10 % stood on top of the figure accepted, so this is
  stricter.
- They are written by `make pace-work ONLY=ID OWED='...'` alone. `WHY=` raises no step cap: a step count over its cap
  there is said, and the row's cap stays.
- A debt falls with the run and never grows; paid, it goes. The record made again (a train's) keeps the old cap and the
  debt, where it would have taken the new steps as the record's and lost both.
- Steps owed excuse nothing else: the CPU's share is let by where instructions are owed, not where steps alone are.
- A hold prints each experiment's steps (`check_pace: steps`), so the counts of two machines can be laid side by side.

A record made again where no steps are owed takes its own steps, as before.

## The counts on three machines (the inbox's condition; R-CORE-3)

@TABLE@

The largest count seen is the one owed.

## Moved into `owed`

@MOVED@

Self-test: `tools/check_pace.py --self-test` (the figure owed, one step over it, another count, each cap; a ceiling's run
and a record made again, with and without a debt).
