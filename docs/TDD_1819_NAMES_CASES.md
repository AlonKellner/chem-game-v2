# TDD 1819: compositions and the names common sense gives them

The user, 2026-12-31: the vessels' titles are to be tested "on reasonable day to day cases, where common sense follows a
particular name", on "a dataset of compositions and their names" from sources, the puzzles and plain reasoning; "the
classification logic is as good as its accuracy". The titles' logic is Screen's stage; the data is made here, so that its
author is not its judge. Nothing in the game changes.

| Part | What it is |
|---|---|
| `data/names_cases.json` | 362 rows: a composition, its right title, the others as right |
| `data/names_cases_held.json` | 122 rows, a quarter of every kind, drawn by a fixed seed. Whoever tunes the names does not open it; the tool gives its totals alone |
| `tools/names_cases.py` | the rows' rules (ctest `names_cases`), the split, and the score of a file of answers |

## The rows

- **sourced** (54): labels, safety sheets, recipes, each with its words and address. Percent by mass as it stands. A range is
  its two ends. Grams in 100 mL: the water is what the solutes' own volumes leave (the USP's syrup comes to 46.4 g of water in
  100 mL). Recipes' blue crystals bring their own water. The ethanol and the isopropanol at 70 % by volume, by their densities.
- **near_miss**: beside a name's edge and not it: too thin, too strong, a second substance. Each says which name it is beside.
- **reasoned**: a plain case of a name. **game**: the benches' different compositions, five at most of one set of
  substances; none from a bench with a secret, whose answer a row would tell.

The titles of the last three were given by a reader shown the amounts alone, never the game's logic, then checked row by row.
Changed in the check: water so thin in something that it is plainly water may not also be called by that something's name;
"spirit" is no name of its own but another word for ethanol solution. `taste` marks a row where sensible people differ.
A title carries no "dilute" or "concentrated": the share before it says so (agreed with Screen).

## The rules the gate holds

A name with a logic of its own (`names`) has five rows at least and a near miss beside it; a sourced row has its source; no
composition stands twice; no row stands on a bench with a secret; a near miss that may be called by the name it is beside tests nothing and is refused, but for a taste.
The self-test breaks each.

## The tastes, settled (the Judge, 2027-01-01, request 2215)

The first name: "copper ammonia solution"; the plain salt's where an acid only keeps it clear ("silver nitrate solution");
"water with chalk", "water with clay" (the user's example), stirred or settled; "wet copper sulfate crystals" where the crystals
are a third of the mass or more, the solution below that; brine from about 22 % salt; "isopropanol" for the pure one. "Mixture"
is for what has no name of its own, and is right beside another name only as a taste: it must not win by saying nothing. The
score gives the share right by the first name beside the share right by any accepted one; the limit is on the second.

## The limits, set before any number was read (the Judge, 2026-12-31)

No sourced row named wrongly; 95 % of the held rows right. `--score SAID --gate` fails under them; held more than five points
under the open rows is said as learnt by heart. They go live with the titles' own logic, which answers `--ask`. `--before`
prints what a new name brings to every other, before and after.

## Left

- The ends of the puzzles' written solutions: Stage 1821 (`docs/TDD_1821_NAMES_ENDS.md`).
- No source opened gave brine or baryta water a composition: their rows are the benches' and reasoned.
