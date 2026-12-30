# Stage 1758: a goal's share on its row (GAME_SPEC §13.5 "A goal's share")

**Why (the user, approved design):** a row said only a bar and a box. It now tells how far the goal has come in percent, and a limit the
goal began within, once broken, reads 0 %. Every goal of every shipped puzzle is in `evidence/designs/goal_share/goals_table.md`
(kind, start, limit, what the row says at the start).

## Rules
1. A term that BEGAN outside its limit (an `at_most` that starts over) is progress: the way from the start to the limit.
2. A term that BEGAN within it has no way to go (met at the start); broken, it reads 0 % (not nearly there, as main's clamp read it). The percent eases in and out over 0.25 s.
3. Several terms: the weakest; a term with no percent (gear, box) counts 0 or 100, so a row never says 100 % while one is open.
4. Secret benches: decided by the goal's own hidden mark (`goal_counted`, the bench's classes), not a list of files; the twelve secret benches tell none.
5. `goal_share(goal)` decides whether a percent is told (the row eases toward it; the card and tree read `goal_state`); the card is a line a term ("water: at most 8 g, now 10 g"), the unit
   once, the everyday name where names.json has one, no phase mark; a "now" that does not fit goes on its own line (no comma at a line's end).

## Parts
| part | what | test |
|---|---|---|
| 1 | `term_progress` one rule | `goal share: one rule for every limit` |
| 2 | several measures: the weakest | `goal share: several measures` |
| 3 | percent eased, nothing on the row moves or widens | `goal share: at a person's pace` |
| 4 | the card a line a term | `goal share: the card tells a line a term` |
| 5 | every shipped goal worded whole; no 100 % open; secret benches tell no % | `goal share: every goal of every shipped puzzle` |

## Fail-first
fails on base: goal share: one rule for every limit; goal share: at a person's pace; goal share: the card tells a line a term; goal share: every goal of every shipped puzzle; goal strip: at a person's pace (its row width moved from 312 to 352 with the tail's room for the percent: the number is changed in place, the old width cannot hold).
passes on base: goal share: several measures: the weakest, and a term that has no way counts 0 or 100: A's water half way is held to 0 by the warmth asked beside it, never a hundred while one is open (Stage 1758): main's `goal_progress` already took the least term (and a term with no way counts 0 or 1); the case pins that through the row's value, which the new share function now feeds, so a later change to the share cannot loosen it.

## Review minors folded in
- ARCHITECTURE.md's stale `paint_goals_pill` line says the pill is gone (Stage 1722).
- Left for the stage that changes the data: `lighter` / `without_a_bubble` label terms the label hides; `white_vanishes` 0.38 g against 0.4 g;
  first_crystal's funnel share + mass in one goal (Stage of puzzle 22).


## The Judge's cut (2026-12-30): the faults are out of this stage
Eight review rounds were spent on the red words; two puzzles (`wait_pour`, `lighter`) were red on their only correct route, which tells a player they are wrong when they are right, and the user asked only for the percent. So this stage tells the percent alone:
- A broken limit reads 0 % (never "too much ..."); there is no `Goal::fault`, no `solid_upper_limit`, no fault words, no "solid " on the card. The fault code, its words, the solid rule and their tests are kept whole on the branch `stage-1758-faults` (pushed) for the faults' own stage; its known costs are in that branch's TDD.
- The layout: the bar, its box and the word "lost" stand exactly where main has them (bar from x 262, box at 306); the percent stands to their right, in the 40 px the row gains (`GOAL_CHIP_W` 352, the row's tail 110 px). Lost goals say "lost" as on main.
- `test_puzzle_2a.cpp` is main's text, word for word (it needs no change now that the bar has not moved). `test_goal_strip.cpp`'s one number moved with the width (the row's centre 156 to 176 from its left).
- Cases that spoke of faults are rewritten for the percent: a broken limit reads 0 % on the row and the card ("#2: 0 %"), no red words anywhere; a solid's broken limit too (too_much_salt with the salt tipped in, chalk in nothing_takes' water). The sweep keeps its card rules and the table writer its kinds ("held (began within its limit: 0 % when broken)").
