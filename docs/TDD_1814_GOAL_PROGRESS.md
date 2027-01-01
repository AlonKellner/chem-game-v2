# TDD 1814: how near a goal of several parts is, and what holds it back

The user (2027-01-01): "the player gets no sense of progress. Perhaps the progress should a geometric mean of the sub goals ... and
the worse factor is brought forward to the attention of the player ... Right now the player can't know what the chloride ion is
without external knowledge." A look stage (`SHOW_FIRST.md`). The rule: GAME_SPEC 13.5 "A goal of several parts".

## What is built

- **The bar** of a goal of two or more terms: the geometric mean of its terms' shares (`Goal::shares`, `term_share`). A goal of one
  term is as it was. When a goal is met is untouched.
- **The line** under its row: the part furthest from met, what is there now, what is asked. It comes with the first change in the
  goal's vessel, keeps its part until that is met or another is clearly further off, and the rows below ease.
- **Secret benches**: no line, no percentage, no fill. A line would tell which cup held the acid.
- **Plain words** for ten ions (`data/names.json`, `plain`): a page has them all, a card the first sentence (no card may be taller
  than main's: Stage 1699), the preview of a substance not met yet none.

## Tests

`native/tests/game/test_goal_parts_1814.cpp`, five cases: the mean's figures; the line, its card and its page at a person's pace;
near-equal parts do not take turns; no puzzle opens with the line; no secret puzzle ever has it.

Main's lines that change, all of a goal of several parts, none of when a goal is done:

| Test | was | now |
|---|---|---|
| `test_goal_strip.cpp`, 0.54 g of 0.9 g, the other part met | 60 % | 77 % |
| `test_goal_share.cpp`, chalk lying in the salt cup | 0 % | under half (39 %), the chalk named |
| `test_goal_share.cpp`, oil in the acid cup | 0 % | under half (32 %), the oil named |
| `test_goal_share.cpp`, salt in two portions | never falls | falls once, 59 to 42 %, as the second portion is tipped in |
| `test_goal_share.cpp`, the warmth at nothing | "0 %" | "0 %" and the part named |

The Judge took all five on 2027-01-01 (the 1758 rules they replace were the Judge's own): held as never met, the wrong thing taken out
raising the figure, the fall at the tip alone and the end above it; one portion of 10 g or 12 g still never falls.

The card opened from the line stands under it (`NameSpot::clear`), so the row and its figures stay readable.

## Its cases on main without it (`make fail-first`, run 53140505858, on main 455d692c1; asked with Stage 1816)

Of 11 cases 5 fail there, as a test of something new should: salt in two portions, chalk in the salt cup, oil in the acid cup, and the two of
`test_goal_strip.cpp`. The five of `test_goal_parts_1814.cpp` do not compile there, for the file reads `SubstanceName::plain`, which this stage
adds: nothing was seen to fail for them. Two of those five (no puzzle opens with the line; no secret puzzle has it) hold what must never appear,
and would pass on a main that has no line at all.

passes on base: goal share: several measures: every one counts (Stage 1814: their geometric mean), and a term that has no way counts 0 or 100: A's water half way is held to 0 by the warmth asked beside it, never a hundred while one is open (Stage 1758): it holds that a part at nothing keeps the whole at 0, true of the weakest part's rule too; only its words changed
