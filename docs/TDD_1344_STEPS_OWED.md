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

Whole plays at 100x, steps in all and at most in a sample:

| Build | Experiment | This Mac (ARM, clang) | GitHub's x86 | GitHub's ARM |
|---|---|---|---|---|
| Stage 693, a18b7aa32 | specific_heat | 557, 93 | 557, 93 (run 51728112353) | 557, 93 (run 51753954226) |
| Stage 946 | manometer | 111, 45 | 111, 45 (run 51747793733) | 111, 45 (run 51753960696) |
| Stage 946 | mountain, at most | 16 | 16 (the same run) | 16 (the same run) |

The Mac's of Stage 946 are of its build of 06:04, x86's of 2736d6e86, ARM's of 44bd15ecd. specific_heat's 1327 and 104 at
the ordinary cap are the same on all three too. No count differs, so the figure accepted is the figure owed.

## Moved into `owed`

Nothing yet: neither stage was on main when this was written, and no row of main's holds a step cap typed by hand
(`steps_why`). Watch moves specific_heat's (293 and 22 at 100x put back; 1183 and 63 at the ordinary cap) when 693 lands, and
manometer's and mountain's (81, 33 and 14) when 946 does, in a stage of its own, so that neither changes after its sign-off.
Stage 890's figures (question 1349) are instructions, not steps: they stay.

## What the counts found

Every short experiment's steps, against its cap: on 693's tip none is over, and no cap stands more than 10 % above its
count. On 946's five more are over than its branch's gate named (hydrate, quota, magnesium_oxide, mixtures, specific_heat;
hydrate's dearest sample 664 steps for 250): its gate's log names manometer and mountain alone. So a hold, which plays them
all, now says each step cap missed (`steps over the cap, its verify_golden will fail`). It is said and not judged there: what
a hold passes or fails is as before.

Self-test: `tools/check_pace.py --self-test` (the figure owed, one step over it, another count, each cap; a ceiling's run
and a record made again, with and without a debt).
