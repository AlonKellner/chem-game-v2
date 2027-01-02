# Stage 1900: puzzle 23a, white and white (a mystery)

**Why.** The user's round 3 asks for puzzles that want open testing, "Isolate X from the mysterious liquid" among them. As written after 23 (wait, paper, filter warm)
it repeated 6, 7 and 23. Its new thing (the Judge, request 2318): what looks like one white may be two solids.

**What changes.** The bench `white_and_white`, its catalogue row after "While it is warm", design row, steps and text. The screen's numbers after it move up by one. No
line of the lab changes.

## The bench

A cup of 25 g of water full of saltpetre, with 8 g of saltpetre, 1 g of chalk and 2 g of sand at its foot, told by nothing; 12 mL of acid (30 mmol, the chalk
needs 20); an empty cup; a burner; a funnel with paper and a flask. No clean water: more of it would take the saltpetre cold, and the acid alone would win (with 50 mL
of acid it did).

| What is done | White on the paper | Won |
|---|---|---|
| filtered as it is | 8 g of saltpetre, 1 g of chalk | no |
| warmed to 75 C, filtered | 1 g of chalk | no |
| the acid in, filtered cold | 5.3 g of saltpetre | no |
| the acid in, warmed to 60 C, filtered | none | yes |
| warmed, filtered, the acid over the paper | none | yes |
| filtered cold, the acid over the paper, what came through warmed and poured back | none | yes |

The goal asks for 1.5 g of the 2 g of sand.

**Played by hand gestures** (`chem_tool play`, clicks and a held pour, the lab's clock at 1x): the acid in, 55 s at 30 % of the valve, poured at 65 C: won as the cup ran empty.
Warmed 45 s, poured, the acid over the paper: won. The acid in and poured cold: not won.

## Mistakes told

- "The water has boiled away": under 6 g of water anywhere, for 5 s.
- "The acid has boiled off": under 0.35 g of chloride anywhere with 0.2 g of chalk left, for 5 s.
- All the acid in the wrong cup, or run through the paper, is no lost game: it can be poured back (a test holds it). So nothing says it is.

## The sand keeps its colour

The Judge wished for a white quartz powder. The tables' silicon dioxide is the measured tan sand (Stage 1753) and the clear glass of a dish's wall; a white powder is a new species. The goal asks for
the sand by name and the riddle is the white beside it, so the tan gives nothing away.

## Dropped, and dated

The walk-throughs say why: the salt from a sea water with two unknowns (after 31) is 28, 13 or 31 again; the copper from a water of three metals (after 72) is 76. The
sharp gas in a flask (after 72) waits for the hood, with puzzle 70.

## Tests

`test_white_and_white_1900.cpp`: the three half ways fail, each by its own white; both orders win; the acid through the paper is won back; the two mistakes are told. PZ1
plays the solution. `test_puzzle_mysteries.cpp`: the cup names nothing it holds. Counts of main's tests: `test_labelwords_1815.cpp`, `test_goal_labels_seen.cpp`; the cloudy water is named in `test_tip_slurry_1689.cpp`; its saltpetre, a little short of full, logs its dissolving from the first moment: `test_secret_log.cpp` expects that row once, on this bench alone, and holds it as secret as the chalk's; the
puzzle named in `test_puzzle_labels.cpp`.

## Not covered

No person has played it yet.

## Passes on base

- passes on base: secret log: at a person's pace: on each puzzle that hides anything, the reactions tab names nothing of a reaction run there until the puzzle is done, then names it whole (Stage 1514): what it gained is asked on this puzzle alone, which main does not have; with the puzzle and without the gained lines it fails (run 53241702899)
