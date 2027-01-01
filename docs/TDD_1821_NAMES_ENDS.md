# TDD 1821: the ends of the puzzles' written solutions as rows of the names' cases

Stage 1819 left them out. The benches' rows are what a vessel holds before anyone has touched it; a title is read most once
things have been mixed, filtered and dried. Nothing in the game changes.

| Part | What it is |
|---|---|
| `data/names_cases.json` | 94 rows more (456) |
| `data/names_cases_held.json` | 31 rows more (153), drawn by the same seed |
| `tools/names_cases.py` | a kind of its own, `end`; `--end-rows LOG`, the different ends in a log |

## The rows

- Every written solution was played to its end by the tests that play them (83 plays), with a temporary print, not kept, of
  what each vessel, funnel and heap then held. A puzzle with a secret gives none. Gas over the contents is no part of a
  title, nor is a trace under a millionth.
- 172 compositions differ, to two figures, from each other and from every older row; 125 are kept, two at most of one set of
  main parts.
- **A dissolved salt stands as its ions**, as it does in play (`sodium_ion`, `chloride_ion`). The older rows have it whole
  (`sodium_chloride_aq`), as a label does. So these rows test what the titles really meet: a logic that reads only whole
  salts is right on a label and wrong here.
- The kind is drawn alone, so no older row changed file (compared, row by row).

The names were given by a reader shown the amounts alone, then checked row by row against TDD 1819's "The tastes, settled".
Changed in the check: brine at 24 % salt; "wet ... crystals" and "wet pink rock salt" where the solid is a third of the mass
or more, "water with copper" below that; "copper ammonia solution". Iron(III) hydroxide is "rust", as in `data/names.json`
and in the puzzles' own goals. 49 of the 125 are tastes: mixed solutions and wet residues have fewer settled names than
labels do.

## Said

- While the tool was built, the head of the held file was printed once: its list of names and the start of one row. Its author
  does not tune the names.
- The titles' logic is not scored here: it is Screen's stage.

## Left

- The print that made the log is not in the tree: a new puzzle's ends are added by hand until it is.
