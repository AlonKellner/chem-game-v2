# Stage 1758: a goal's share on its row, a fault in its place (GAME_SPEC §13.5 "A goal's share")

**Why (the user, approved design):** a row said only a bar and a box. It now tells how far the goal has come in percent, and where a limit the
goal began within is broken, says so in the percent's place. Every goal of every shipped puzzle is in `evidence/designs/goal_share/goals_table.md`
(kind, start, limit, what the row says at the start).

## Rules
1. A term that BEGAN outside its limit (an `at_most` that starts over) is progress: the way from the start to the limit.
2. A term that BEGAN within it has no way to go (met at the start); broken, the goal has a FAULT (`Goal::fault`): no percent, words in its place
   ("too much water", "too little water"); the percent returns when the fault is gone. Both ease over 0.25 s.
3. Several terms: the weakest; a term with no percent (gear, box) counts 0 or 100, so a row never says 100 % while one is open.
4. Secret benches: decided by the goal's own hidden mark (`goal_counted`, the bench's classes), not a list of files; the twelve secret benches tell none.
5. `goal_share(goal)` decides whether a percent is told (the row eases toward it; the card and tree read `goal_state`); the card is a line a term ("water: at most 8 g, now 10 g"), the unit
   once, the everyday name where names.json has one, a limit on a solid saying "solid" ("solid table salt: at most 0.02 g, now 3.10 g"), no phase mark; a "now" that does not fit goes on its own line (no comma at a line's end).

## Parts
| part | what | test |
|---|---|---|
| 1 | `term_progress` one rule; `Goal::fault` | `goal share: one rule for every limit` |
| 2 | several measures: the weakest | `goal share: several measures` |
| 3 | percent/fault eased, nothing on the row moves | `goal share: at a person's pace` |
| 4 | the card a line a term | `goal share: the card tells a line a term` |
| 5 | every shipped goal worded whole; no 100 % open; secret benches tell no % | `goal share: every goal of every shipped puzzle` |

## Fail-first
fails on base: goal share: one rule for every limit; goal share: at a person's pace; goal share: the card tells a line a term; goal share: every goal of every shipped puzzle; goal strip: at a person's pace (its row width moved from 312 to 352 with the tail's room for the percent: the number is changed in place, the old width cannot hold).
passes on base: goal share: several measures: the weakest, and a term that has no way counts 0 or 100: A's water half way is held to 0 by the warmth asked beside it, never a hundred while one is open (Stage 1758): main's `goal_progress` already took the least term (and a term with no way counts 0 or 1); the case pins that through the row's value, which the new share function now feeds, so a later change to the share cannot loosen it.

## Review minors folded in
- ARCHITECTURE.md's stale `paint_goals_pill` line says the pill is gone (Stage 1722).
- Left for the stage that changes the data: `lighter` / `without_a_bubble` label terms the label hides; `white_vanishes` 0.38 g against 0.4 g;
  first_crystal's funnel share + mass in one goal (Stage of puzzle 22).

## Review round 1 (Opus, d96633ae0), mended
- The fault eases out (the chip keeps its last words, `said`); share and fault count in `goal_strip_moving`; the percent eases in from the way's first 1 % (`chip_share_to`); tests follow the percent in and the fault out.
- A limit on an undissolved solid says "undissolved" ("too much undissolved table salt"): true while the salt is still dissolving. The transient red words while salt dissolves are put to Judge in the ask.
- Words: no " amount" after a mol term; "too hot/too cold", "too heavy/too light" for temperature and total mass.
- The "player's name setting" claim is out (none exists); `goal_share` decides whether a percent is told, the card and tree read `goal_state`.
- A new case holds the card's whole line; the goals table's last column is named for what it is (the element tree's value).
- The row's tail is 126 px (room for the percent or the fault's side words); `goal strip: at a person's pace`'s width number moves with it (see Fail-first).

## Review round 2 (Opus, 720da44d5), mended
- "undissolved" is said only of an upper limit in grams in a goal that also asks for a `*_ion` amount, at least, in mol (`dissolving_toward`): ice, copper, iron, nylon are not "undissolved". The sweep fails on the word anywhere else.
- Such an upper limit (the solid on its way into the water) is no fault while the goal asks for its ions: pouring the 10 g of salt into the cup of `too_much_salt` shows no red "too much".
- `lighter`'s "too heavy/too light" compared the label, not `mass_g`: mended. A broken pH reads "too basic/too acidic" (the row keeps two words).
- A case heats a cup past its 30 C limit: "too hot", never "too much". The comment in ui_impl.hpp says what `goal_share` does. Not tested alone: the mass and pH words.

## Review round 3 (Opus, 6df581b82), mended as the Judge ruled (a cut, no predicate on ions)
- **A solid that lies there is not a broken limit, it is not gone yet** (it can still dissolve, burn or be filtered off). An upper limit (at most, below) on a substance whose phase is solid by the kernel's own table (`solid_upper_limit`, not the measure, not a name's ending) is never a fault: broken, its way counts 0, no percent and no red words. `dissolving_toward` and "undissolved" are gone.
- The card's line for such a limit begins "solid ...": "solid table salt: at most 0.02 g, now 3.10 g".
- Everything else keeps its fault: oil or water in the acid cup, a total mass, ions, heat, pH, gear.
- `goal_progress` notes WHICH term broke (`Goal::fault_term`, derived with `fault`); the words read that term and never look for one, so they cannot name an excused one.
- **What it costs:** a solid in the wrong cup (iodine in the dry salt, chalk in the salt) is not red on the row; its card still tells it.
- Tests, expected answers by hand: `too_much_salt` with the salt tipped in shows no red and its card says "solid table salt"; pour_apart's acid cup with oil reads "too much oil" (the everyday name of cyclohexane); a total mass over its limit "too heavy"; chalk lying in nothing_takes' water (0.999 g over its 0.025 g: card "solid chalk ... #1: 0 %", no fault; the case reads the chalk's grams first: an earlier version put it in the acid, where it dissolves, and judged nothing) with salt tipped in the acid (the words name the sodium); the sweep holds the cards' "solid ..." lines to `solid_limits()`, 62 goals written by hand from species.json's phase "s" (read outside the code; secret benches and cards the pointer did not reach are not counted: 93 of 124 goals read).
- Not played: one_cup_short's water at 45 g (the acid meeting the water spoils that bench, its own card says so; the water fault is the pair bench's "too much water" of the first case) and lighter's 49 g (no case: the mass fault is the total-mass case above).
- The gate on ab3a8bc28 found `lab_tests.puzzle_2a.17` ("a lost goal's bar stays empty", Stage 1644) red: it reads the row's "lost" inside a window x < 300, and the corner list is 40 px wider since this stage (352, the room for a percent or a fault), so the bar starts at x 302 (was 262) and the word 6 px beyond. Main passes it; the word is now looked for in the goal row's own rectangle (`locate` of its row, the right half, 22 high: the Judge's ruling on request 2036), so no fixed window moves again when the list grows, and a second count holds the bar in its own span. Nothing else of the case moved.
- passes on base: at a person's pace: a lost goal's bar stays empty while its bars heal (Stage 1644): it is a Stage 1644 case that this stage moved only in its x window (the corner list is 40 px wider); it passes on main as it stood and fails on this branch without the window's mend, so it guards the lost word, not the percent.

## Review round 7 (Opus, 9771744f5): known costs, named
- **Two puzzles are red on their only correct route** (the review's major): in `wait_pour` the water goes into the pile and about 0.05 mol of sodium ion passes the 0.002 mol limit ("too much sodium ion" until the brine is poured off); in `lighter`, 6 g of chalk tipped into 54 g makes 60 g over the 58 g limit ("too heavy" until the gas has left). Both are true readings of a limit that began within its bound and is broken for a while, the same harm the solid exemption removed for too_much_salt. Not mended here: a general mend (plain words while a goal has not yet been met) is a design of its own and the Judge's ruling was to give the faults their own stage if they keep blocking; they are recorded for that stage. The percent rule (what the user asked for) is unaffected.
- A fault's words are never blank on the card: where the screen's measure and the lab's reading differ at a limit (`limits.sensing`) the card falls back to the percent. "no longer gloves on" was an example no shipped goal can show (carry_safely's gear goal has no item): dropped from the spec and the TDD.
- Not mended, for the faults' own stage: volume quantities' words ("too much solids" for blue_no_acid's `solid_ml`, make_solids' `free_ml`); the pH words and a broken lower limit are not exercised by a test (mass's are, by the total-mass case).
