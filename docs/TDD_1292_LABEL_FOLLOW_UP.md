# TDD 1292: the labels' follow-up

Built on Stages 1245, 1246, 1247 and 1170. GAME_SPEC §13.10; R-LESSON-2.

## What a vessel held at the start

- A solved mystery's "it held ..." (label, element and ring) gives what the vessel held as its bench was opened, not what
  it holds when solved (Stage 1246 told the latter).
- Kept for a vessel with a mystery label alone: its declared contents (every layer and side; `one_of`'s pick), no air,
  species and moles (`Item::started`, saved as `started`, `since(1292)`, not digested; `ItemView::started`).
- Told as the readout tells contents: formula, phase, grams. The phase is as put in (a salt set beside water is told as a
  solid).
- A save of a mystery bench made before this stage has no `started` and tells "nothing"; no bench in `data/` declares a
  mystery.

## A mystery on a bench that is not secret

It never resolves, so as the bench is opened each such vessel gets a warning notice naming it: "ID: its mystery label
will never be checked, as this bench is not secret". The bench opens.

## Puzzles 6, 7, 8 and 10 to 14

As Stage 1247's: what is held is a given label, a place with a letter wears a marker, nothing says what is wanted, ids and
readout names unchanged.

| Bench | Vessel | Labels |
|---|---|---|
| wait_pour (6) | pile; jug | given "salt and chalk"; "water" |
| | empty | none |
| cloud (7) | cloudy | given "cloudy water" |
| | empty, funnel, flask | none |
| swap (8) | salt_in_acid, chalk_in_water | marker "A", "B"; given "salt in acid", "chalk in water" |
| | funnel and flask A, B | marker "A", "B" |
| wrong_kept (10) | jar_1, jar_2 | marker "1", "2"; given "salt and iodine" |
| | water; oil | given "water"; "oil" |
| | funnel, flask | none |
| too_much_salt (11) | salt, cup, more | given "table salt", "water", "more water" |
| two_small_cups (12) | salt, saltpetre | given "table salt", "saltpetre" |
| | cup_1, cup_2 | given "water" |
| pink_washed (13) | powder | given "pink rock salt and saltpetre", "pink: salt with a trace of iron oxide" |
| | water, white | given "water", "white table salt" |
| | funnel, flask | none |
| pink_saved (14) | powder | given "pink rock salt, chalk and saltpetre", "pink: salt with a trace of iron oxide" |
| | acid, white | given "thin acid", "white table salt" |
| | funnel, flask | none |

The pink salt's line was agreed with session Flow as "pink rock salt: salt with a trace of iron oxide" (47 characters);
a label takes 40, so it reads "pink: salt with a trace of iron oxide" under the line naming the mixture's parts (the
second label of a type stands over the first).

## Tests and records

`test_label_actions.cpp` (the contents poured away before solving, saved and loaded; the warning),
`test_puzzle_labels.cpp` (all 13 benches open; no declared label says "want"). No record or golden moves.

## Merged with main

Stage 1240 (on main) has a member `Ui::Impl::shown_text`, which hid `ui_labels.cpp` (Stage 1245) its free function of that
name: the merged tree did not build. The labels' one is `label_text` now.

Added after Flow's Stage 1276 and 1265 landed (2026-12-25): water_three_ways (15: the bath "ice and salt", without the old label's
temperature, which the engine does not yet reach truly), too_little_water (21), no_cold_bath (29) and cold_without_ice (30), each
vessel a given label of its old label's words; the test's list holds all seventeen benches.
