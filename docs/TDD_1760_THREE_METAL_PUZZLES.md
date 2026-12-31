# Stage 1760: three puzzles of the metals: 62b, 63 and 63a

**Why.** The user approved the walk-throughs (iteration 4), and 17 of them were not in the game (the user, 2026-12-29T18:03:44Z and 18:05:44Z). These
are the first three, in the section "Which metals acid takes", between 62 and 64. Each brings one new thing: acid takes black copper and leaves the
red; fire turns the red black; a more willing metal puts a less willing one back out. 62a waits for iron burning in air.

**What changes.** Three benches (`only_red`, `blue_from_red`, `who_goes_first`), their catalogue rows, their design rows in
`data/sources.json`, their steps in `puzzle_solutions.json`. A puzzle's bench is in no record.
One thing on the screen, below.

## Where they differ from the walk-throughs

| Puzzle | Written | Built | Why |
|---|---|---|---|
| 62b | thin acid, a burner | the same, and 50 g of water | the walk-through's "Water: both stay" needs water to try |
| 63 | 1 g of copper on a dish, boil down, the cold bath | 4 g in a porcelain crucible, neither boiled down nor put in ice; 30 g of water stands there | 1 g gives no crystals from 24 g of water at 21 C; a dish of glass is not for a full flame; a beaker put into ice from the boil cracked, and all was lost; the water is for a cup boiled dry |
| 63a | "everything in the dish dissolved, and say what is left" | what acid leaves, on the paper, its name on the funnel's label | together, the red never dissolves |

## The answer was on the screen

63a asks for a name. A goal's slot in Storage said *is labelled "copper"* (Stage 1249's rule), and so did the "counts" chip of the goal's label, on a
secret bench too; both also list copper among the goal's terms. The stage's own test of the screen found it. On a secret bench a goal with a `labelled`
term now tells its name and its state alone in both places (`Ui::Impl::goal_asks_name`; GAME_SPEC §13.5); the goal strip did so already. No shipped
puzzle had such a goal. After a wrong name the screen says "not met" and no more. A name can be tried as often as one likes: it is met only with
the red on the paper.

63a's iron dust is finer than puzzle 62's (17 and not 30 um): the coarser left a fifth of itself in its own cooling cup, and "alone, each goes" was
not what one saw.

## Goals against what the solution reaches

| Puzzle | Goal, on the paper | Scripted solution |
|---|---|---|
| 62b | copper at least 0.8 g; black at most 0.05 g | 1.00 g; 0.00 g |
| 63 | blue crystals at least 2 g | 9.5 g |
| 63a | copper at least 0.14 g; black and iron at most 0.05 g each; labelled copper | 0.28 g; 0.00 and 0.00 g; labelled |

62b's limits were 0.95 g and 0.01 g in the first draft and 63a's 0.10 g and 0.01 g. They were set anew before the game's tests were run, after trial
runs of the chemistry, so that a player has at least twice the room (the Judge, 2026-12-30): both ways, since 63a's copper is asked for more of. With the finer iron dust 0.28 g is left (0.2833 g in the cup, 0.2832 on the paper, on a runner) and not 0.34, so 63a's went from 0.15 to
0.14 g, and its test from 0.30 to twice the goal.

Time of the lab, by script: 62b 18 min, 63 73 min (ten of flame, most of the rest cooling, which the clock speeds up), 63a 20 min. At the clock's 60x stop 63's 73 min are 73 s.

**Waiting too long in 63 loses nothing** (trial runs, `chem_tool`): boiled 8 min and not 3, 15.4 g; boiled 15 min, dry and white at 469 C, the glass
at 77 % of what cracks it, then the bench's water poured on at 60 C: 8.6 g; three hours of growing are only a longer wait. That is over a low flame (valve 0.15). Over a full one the glass cup is warned of at 100 s and
cracks at 149 s, the warning saying why (the heat through its glass); the third hint says to turn the burner low.

## Tests (`native/tests/game/test_puzzles_1760.cpp`)

- 62b: the solution; the paper, dry or with water, keeps both; burnt dry for 15 min first, 0.29 g of red is left and the goal is not met.
- 63: the solution, at least twice the goal; boiled dry, wetted again and filtered, still past the goal; copper as it is in hot acid stays, and the pinch alone does not win.
- 63a: each powder alone goes; together red is left, met once it is named copper, not unnamed, "iron" or "black copper powder"; the powders on the
  paper as they are do not win; the screen never says the name it asks for, nor after a wrong one, nor in the ring of the goal's label ("what counts"). Once the red is there, in the cup and on the paper,
  no line the screen adds names it (the cup, the funnel and the flask rested on and chosen), and a hand names it on the mounted funnel, by its details' "label" button.
- The three are added to `test_puzzle_labels.cpp`'s benches and 63a to `test_puzzle_tools.cpp`'s promised tables, `test_puzzle_mysteries.cpp`
  and `test_secret_walkthroughs.cpp`. PZ1 plays each solution on the
  screen's own bench.
- Stage 1758's sweep counted twelve secret benches; 63a is the thirteenth. It now holds the set it finds to the benches whose own files say `secret`,
  and to thirteen at least.

passes on base: goals: a plain bench's slot says the label it asks for (Stage 1249, Stage 1760): it holds what the stage keeps, an open bench's slot, so that the secret bench's check would see the words were they drawn

## Not covered

- A funnel on a flask shows none of its labels, the goal's among them (`ui_labels.cpp`: a vessel on a mouth wears none on the screen), in every puzzle
  that filters; 63a's name is written by the details' button there. Told to Screen, not mended here.
- Nobody has played them by hand yet: Playtest has them for its round of 2027-01-02.
- In 63, a beaker taken from the boil into ice is no longer possible on the bench (no ice there); the crack itself was seen in a trial run only.
