# Stage 1758: a goal's share on its row (GAME_SPEC §13.5 "A goal's share")

**Why (the user, approved design):** a row said only a bar and a box. It now tells how far the goal has come in percent, and a limit the
goal began within, once broken, reads 0 %. Every goal of every shipped puzzle is in `evidence/designs/goal_share/goals_table.md`
(kind, start, limit, what the row says at the start).

## Rules
1. A term that BEGAN outside its limit (an `at_most` that starts over) is progress: the way from the start to the limit.
2. A term that BEGAN within it has no way to go (met at the start); broken, it reads 0 % (not nearly there, as main's clamp read it); the card and the tree say "0 %", the row draws a percent from the way's first 1 %, so none stands there.
   **The Judge's rule (a solid lying there is not gone yet):** a broken upper limit on a substance that is solid by the kernel's table (`solid_upper_limit`) has not 0 but a way of its own, how much of what came in has gone; the row is the weakest term's, so too_much_salt rises with its ions AND with its salt (0 % until the last grain went would be worse than main). First built as 'left out while another term is unmet': with 12 g tipped in, the ions are met with 2 g still lying, and the row fell from 99 % to 83 % when the solid took over; the weakest of both never falls. The solid's way is how much of what came in has gone, (put - now) / (put - limit), `put` the total that came in (`GoalTerm::put` with the last reading `seen`, saved; emptied slot starts afresh), so salt tipped in two portions does not fall at the second tip: the last grains of a dissolving salt read 99 % and then met (0.17 mol of ions is met with about 0.06 g of 10 g still lying there), chalk that just lies in the salt cup (ions enough) reads 0 % (put = now). Every other broken limit holds the percent at 0. The percent eases in and out over 0.25 s.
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
fails on base: goal share: one rule for every limit; goal share: at a person's pace; goal share: the card tells a line a term; goal share: every goal of every shipped puzzle; goal strip: at a person's pace (its row width moved from 312 to 352 with the tail's room for the percent: the number is changed in place, the old width cannot hold); goal share: every other broken limit holds the percent at 0; goal share: a solid alone unmet is not nearly there.
passes on base: goal share: several measures: the weakest, and a term that has no way counts 0 or 100: A's water half way is held to 0 by the warmth asked beside it, never a hundred while one is open (Stage 1758): main's `goal_progress` already took the least term (and a term with no way counts 0 or 1); the case pins that through the row's value, which the new share function now feeds, so a later change to the share cannot loosen it.

## Review minors folded in
- ARCHITECTURE.md's stale `paint_goals_pill` line says the pill is gone (Stage 1722).
- Left for the stage that changes the data: `lighter` / `without_a_bubble` label terms the label hides; `white_vanishes` 0.38 g against 0.4 g;
  first_crystal's funnel share + mass in one goal (Stage of puzzle 22).


## The Judge's cut (2026-12-30): the faults are out of this stage
Eight review rounds were spent on the red words; two puzzles (`wait_pour`, `lighter`) were red on their only correct route, which tells a player they are wrong when they are right, and the user asked only for the percent. So this stage tells the percent alone:
- A broken limit reads 0 % (never "too much ..."); there is no `Goal::fault`, no fault words, no "solid " on the card (`solid_upper_limit` is back, for the solid's own way: rule 2 above, the Judge's rule of the same day). The fault code, its words, the solid rule and their tests are kept whole on the branch `stage-1758-faults` (pushed) for the faults' own stage; its known costs are in that branch's TDD.
- The layout: the bar, its box and the word "lost" stand exactly where main has them (bar from x 262, box at 306); the percent stands to their right, in the 40 px the row gains (`GOAL_CHIP_W` 352, the row's tail 110 px). Lost goals say "lost" as on main.
- `test_puzzle_2a.cpp` is main's text, word for word (it needs no change now that the bar has not moved). `test_goal_strip.cpp`'s one number moved with the width (the row's centre 156 to 176 from its left).
- Cases that spoke of faults are rewritten for the percent: a broken limit reads 0 % on the row and the card ("#2: 0 %"), no red words anywhere; a solid's broken limit reads how much of what came in has gone (too_much_salt climbs to 99 % and then met; chalk lying in nothing_takes' salt cup, the ions enough, reads 0 %). The sweep keeps its card rules and the table writer its kinds ("held (began within its limit: 0 % when broken)").

## Known: two puzzles read 0 % in the middle of the right play (the Judge asked it said)
- `wait_pour`: the water goes into the pile and about 0.05 mol of sodium ion passes the 0.002 mol limit (a dissolved ion, not a solid): the goal's limit that began within is broken until the brine is poured off, so the row reads 0 % there, and the way of the other terms does not show.
- `lighter`: 6 g of chalk tipped into 54 g makes 60 g over the 58 g limit (a total mass): 0 % until the gas has left.
Both are true readings of a limit broken for a while on the only correct route; the percent cannot say "on the way" there. For the stage that gives the goals' words (the faults, branch `stage-1758-faults`).

passes on base: goal share: a solid lying there is not gone yet: too_much_salt, 10 g and 12 g tipped in, read at every step from the tip to met, the percent never falls (Stage 1758, the Judge's rule): main's clamp read a broken limit as nearly there, so its row followed the ions and never fell; the case is the guard that this stage's 0 % for a broken limit does not make a dissolving salt WORSE than main (it read 0 % until the last grain went in the first build of the stage); it fails on that build and is held by the weakest-term-with-the-solid's-way rule.

## Salt in two portions (the Judge's rule, round 3)
`GoalTerm::put` (the total that came in, every rise of the reading adding to it) and `seen` (the last reading) replace `most`: 5 g dissolved (42 % in the test) and 5 g more tipped in no longer drops the row to 0 % (the largest reading would have equalled the new reading). `put` is not reset when the limit is met again, only when the slot is emptied. The case "salt in two portions" reads every 0.05 s step and holds `falls == 0`.

passes on base: goal share: salt in two portions: 5 g dissolved, then 5 g more, read at every step: the percent never falls at the second tip (Stage 1758, the Judge's rule): main's reading follows the sodium ions in too_much_salt, which only rise, so it never falls there either; the case guards that the solid's way (the stage's `put`) does not read worse than main.

passes on base: goal share: a saved lab with a salt dissolving saves again as the same text once loaded (Stage 1758, review): main has no `put` to move, so its save is stable; the case guards that the load's `goal_progress(g, false)` leaves the history as saved.

Known (review of 862a28a62, left): `put` only grows for a bench-vessel goal, so a heap taken out and tipped in again reads above 0 % (about 50 % at the second tip); and a swap of the slot's item with the clock stopped keeps the first item's `put` until a detection sees the slot empty. Both are rare plays; the way to mend them (what dissolved apart from what was carried out; which item `put` belongs to) is its own change.
