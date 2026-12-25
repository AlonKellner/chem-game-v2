# TDD 1300: a part played alone ends at its point, or says that it missed it

Two experiments are played in parts (`bench/verify/parts.json`: alum in 4, solubility in 3), each part from a point of the golden record to the
next (Stage 299), and what each part costs is recorded in `data/pace.json`.

**The fault.** `chem_tool pace ID --part K` ended a part where the lab's clock stood at the next point's ticks exactly
(`pace.cpp`: `ticks == end_ticks`). A play that never stood on that tick went on to the end of the experiment and said `complete`. On two
branches (946, 1280; Mishap, 2026-12-25) parts read as about three times as dear as main's:

| | steps of the parts | their sum | the whole |
|---|---|---|---|
| main, alum | 6104, 4200, 3900, 5718 | 19922 | 19922 |
| 946, alum | 19424, 13503, 3840, 5459 | 42226 | 19922 |

A re-cut of alum passed as "within main's", since main's build on that cut overran as well; only solubility's refusal, in the same run, kept it
from being recorded.

**The change.**
- A part ends at the first moment at or past its end, as `--split`'s cut does (Stage 975), or where the step its end lies in is over. Its row
  then has `missed_end`, the ticks it stopped at.
- `check_pace.py` records no part that missed its end, re-cut or not. Main's build played on a branch's cut (`--parts-figures`) may miss
  it: it is then the cost of the same stretch, which is what is compared.
- **The parts are held to their whole** (`parts_sum_apart`): the samples they hold (one a minute of the lab's clock) are the whole's within
  10 %, or one a part where that is more. Checked as parts are recorded, and on the files at every gate (`--points`).

**The rows recorded before this** (the Inbox asked for all of them): the two experiments are the only ones in parts. On main now alum's parts
hold 320 samples of 320, solubility's 113 of 114. In the 134 versions of `data/pace.json` on main's first-parent line, the parts never held
more than 1.01 of their whole's samples, nor less than 0.94. None of the 150 branches last pushed is more than 5 % off. So no recorded row was
made by the fault, and none is made again here.

**Beside it: no conflict marker lands unseen.** Stage 1249's merge left `=======` and `>>>>>>> theirs` in GAME_SPEC.md (§ "A supply's
stock"), and main took them at 02:28: only CHANGELOG.md was read for markers. No text was lost; the two lines are taken out, and
`tools/lint_changelog.py --markers` (ctest `no_conflict_markers`) reads every tracked file.

**Tests.** ctest `chem_tool_pace_end` (`tools/pace_end_check.py`, its cut given by `pace --points FILE`): a part whose end is a moment nobody stands at stops there and says so; given
the very moment it stopped at, it stops there and says nothing; one whose end lies in a step already over stops. `check_pace.py --self-test`: a
part that missed its end is not recorded; the sums of 946's and 1280's parts are refused, main's is not.
