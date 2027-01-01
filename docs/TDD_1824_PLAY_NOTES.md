# TDD 1824: three notes from the user's play of 2027-01-01

## 1. "What nothing takes" forgives the plain way

"the targets are not forgiving enough. Currently I can't manage to solve the puzzle by simply pouring the chalk mix to acid, the salt mix to
water, and then pouring both through the funnel."

Wet sand keeps 2.9 mL of the last liquid, and what is dissolved in it. So what the goal sees is the strength of that liquid. The acid was the
trouble: 1 M, and two and a half times what the chalk needs. Chloride on the paper, in grams, each way played by script (`chem_tool run`):

| way | was: limit 0.04 | now: limit 0.07 |
|---|---|---|
| each pile into its own liquid, water through first, acid last | 0.101 loses | 0.051 wins, 1.4 times |
| the same, acid first, water last | 0.046 loses | 0.037 wins, 1.9 times |
| liquid onto each pile, 120 mL of the water, acid last | | 0.051 wins, 1.4 times |
| liquid onto each pile, 120 mL of the water, water last | | 0.047 wins, 1.5 times |
| the same with 100 mL of the water | | 0.055 wins, 1.3 times |
| the same with 75 mL of the water | | 0.074 loses, until it is rinsed |
| acid alone: both piles in one cup of it | 0.170 loses | 0.130 loses, 1.9 times over |
| acid alone: on the chalk, then that liquid on the salt | 0.174 loses | 0.132 loses, 1.9 times over |
| acid alone: 20 mL on the salt, the rest on the chalk last | | 0.27 g of chalk is left: loses |
| acid alone: 9 mL or less on the salt, the rest on the chalk last | 0.103 loses | 0.052 wins |
| **by hand** (pressed pours, 0.5 mL left in each cup): acid first, water last | | 0.032 wins, 2.2 times |
| **by hand**: water first, acid last | | 0.042 wins, 1.7 times |
| **by hand**: acid alone, both piles in it | | 0.120 loses, 1.7 times over |

The bench: 3.2 g of salt (was 4), 1.5 g of chalk (was 2), 70 mL of 0.5 M acid (was 100 mL of 1 M; the chalk takes 60 of them), 150 g of
water as before. The goal: 3.4 g of sand as before, chloride under 0.07 g (was 0.04). Its label says "under 0.2 g" of salt, chalk and acid
(was 0.1): the three limits together allow at most 0.15 g. With 2.5 g of salt a hand's acid alone was 0.092 g, only 1.3 times over.

**The last line of the table is a way round the rule** that acid alone must lose. It cannot be closed by a limit: the sand ends in the acid the
chalk has used, exactly as in the plain way with the acid last, so whatever passes one passes the other. It needs the salt's 3.2 g taken by
9 mL or less, poured through first, and the rest put on the chalk: 10 mL on the salt leaves 0.018 g of chalk, 14 mL 0.12 g, and loses.

## 2. A funnel with sand on its paper goes back onto a flask

A funnel off its flask with solid on its paper, dropped on a vessel, offered only to scrape the solid in. It now offers "on its mouth" too,
where the mouth is free (`actions.cpp`, `could_return`). The command behind it never refused.

## 3. How a lump comes out of the density jar

"After we pour in a solid, how should we get it out for the next measurement?" The first hint of "The same room", "The same weight" and
"Heavier for its size" ends with one sentence that says it, in the chip's own words, and names the lump's own beaker (a tray of the wrong
metal spoils the bench). Stage 1735, which takes "tip" away, changes that sentence alone.

## Tests

`test_puzzle_nothing_takes_1801.cpp`: the plain way, both piles into the liquids and the liquids onto the piles, in both orders, unrinsed, with a third to
spare on every term, the limits read from the bench; acid alone loses by 1.5 times or more, or on the chalk it leaves, until water rinses it.
**A line of main's tests is turned round**: Stage 1801's case said that the plain way unrinsed loses. The user's words above ask for the opposite.

`test_play_notes_1824.cpp`, by the mouse at a person's pace: a funnel with iron on its paper off one flask, onto another and back by the chip,
and poured through again; in each jar puzzle a lump in, out into its own beaker with the jar's water kept to 1 mL, and the next lump in and read.

passes on base: puzzle nothing_takes: won where water took the salt and acid the chalk, in either order, and where acid took both and water rinsed them (Stage 1801): Stage 1801's rinsed ways, which won before and still must; only their amounts follow the smaller acid
passes on base: puzzle nothing_takes: not won by one cup alone, by the dry piles, by water alone, or with each liquid in the other's cup (Stage 1801): Stage 1801's losing ways, a guard on the wider limit; only their amounts follow the smaller acid
passes on base: puzzle nothing_takes: no clean sand stands anywhere, and no one cup holds what the goal asks (Stage 1801): Stage 1801's guard on the bench; its floor on the acid's share follows the smaller acid
