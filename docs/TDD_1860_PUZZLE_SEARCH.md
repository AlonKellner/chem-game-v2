# TDD 1860: the puzzle search finds what stands on the bench

The user, 2026-12-27: "Which puzzle has a pipette I can use? Please make sure that the puzzle search finds puzzles with things I search,
equipment like pipette or funnel, compounds like saltpetre, instruments like spectrophotometer, etc."

The list was searched by a puzzle's title, summary and id alone. Now also by its section's title and by what stands on its bench:

| what | by which words |
|---|---|
| each thing | its label, what is written on it, its kind, its glassware, and the other names a person has for it (a balance: scale; a conical flask: erlenmeyer; a pipette: dropper) |
| what a vessel holds | its everyday and its scientific name (`data/names.json`) and its formula |
| gear, reference tables | their names |

**Nothing secret is told.** Of a vessel whose contents the bench keeps secret, only the label is read. No goal, hint or walk-through is
searched, nor the name a mystery label asks for, nor a thing's id (`tray_al`).

Of two as near, the one whose own words say it goes first. No puzzle has a spectrophotometer yet: the list then says so ("no puzzle has ...").
The experiments' list is searched as before.

Test: `test_puzzle_search_1860.cpp` holds the rows found for each piece of equipment to the puzzles' own files, and takes the secrets out of
every secret bench: its words stay the same.

Found by the test: with the keys' focus on a tab or a row, the space between two words pressed it and was no letter, so nobody at the keys
could search for two words. The focus now goes to the field with the first letter.
