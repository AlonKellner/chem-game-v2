# Stage 1815: vessel labels name what matters, in everyday words (labelwords)

Rule (the inbox's, request 2194, for the user's 12-31 words): (1) a label names what matters in the vessel for the puzzle, in everyday words; (2) never what a goal or riddle asks for; (3) strong/thin stays where the player chooses between them; (4) no figure the tags show (mL, pH, degrees) unless the figure is the given (ten_times, ten_thousand_times, the density jars); (5) everyday names, not formulas (four_salts stays); (6) fits uncut (40 characters); (7) carry_safely untouched.

## Was / now
| puzzle | was | now |
|---|---|---|
| bead_hangs | full salt water | salt water |
| blue_no_base | vinegar with the dye: yellow below pH 6, green between, blue above 7.6 | vinegar with dye, blue in base |
| blue_yellow_blue | water with the dye: yellow below pH 6, ... | dye: yellow in acid, blue in base (its explain said "blue is above 7.6": now "blue in base, yellow in acid") |
| green | thin acid with the dye: yellow below pH 6, ... | thin acid with dye, blue in base |
| one_dye_a_little_base, three_metals, too_much, two_dyes | dye: yellow below pH 6, green between, blue above 7.6 | dye: yellow in acid, blue in base (the Judge, request 2202: the dye's two colours are what the player needs) |
| one_dye_a_little_base | caustic soda, by the drop | caustic soda |
| two_dyes | second dye: red or yellow | second dye: red in acid, else yellow (methyl orange: yellow in plain water too, Stage 1945 F16) |
| chalk_off_rust | vinegar's salt (sodium acetate) | vinegar's salt |
| chalk_with_acid | caustic soda, 5 mL | caustic soda |
| cold_back | saltpetre water, a few grains at the bottom | saltpetre water with grains |
| salt_fire | clear water, a few grains at the bottom | water with grains of salt |
| saltpetre_from_two | Chile saltpetre (sodium nitrate); potash salt (potassium chloride); a pinch of saltpetre (potassium nitrate) | Chile saltpetre; potash salt; a pinch of saltpetre |
| spend_the_acid | white powder: salt and chalk | salt and chalk |
| water_three_ways | (left as it is: Stage 1816 of Year1 gives it new labels) | |
| own_helper | brownish water with copper and iron in it | brownish water with copper and iron |

## Left as they are (and why)
| pour_apart, one_cup_short | hydrochloric acid (bromothymol blue); oil (iodine) on water (bromothymol blue); water (bromothymol blue, bicarbonate); oil (iodine) | hydrochloric acid, dyed; dyed oil on dyed water; dyed water with baking soda; oil with iodine |

Pins changed in `test_puzzle_labels.cpp` (for the Judge, the Stage 1687 pins, as places): the `label:acid:given` and `label:layers:given` checks of the pour_apart case, and the `label:cup_a`, `cup_b`, `cup_c` `:given` checks of the one_cup_short case (7 lines, each the new words of the table above), and two lines of `test_puzzle_dyes_1687.cpp` ("the first puzzles' dyed liquids are named on their labels": a dyed cup's label says "dyed" instead of "bromothymol blue"; an iodine cup's says "iodine" or "dyed").

**Cut plates.** `test_labelwords_1815.cpp` opens every puzzle as the game does (choose), draws it and reads the drawn texts: a plate shows as its head ("dye" for "dye: yellow in acid, blue in base") or as words and "...", where the crowding rule of ui_labels has no tier left for it. Words shortened here: three_metals "water with three metals", make_solids "brown water with iron". Still cut at the opening view, named in the test (10 plates: the dyes of one_dye_a_little_base, three_metals and two_dyes, "strong caustic soda", "strong hydrochloric acid", "caustic soda" of one_dye_a_little_base, "quartz dish", "brown water with iron", and water_three_ways, Year1's 1816): the whole line shows on the pointer. At the room's whole view the plates keep their size while the vessels draw small and near: 59 puzzles cut some (listed in the test). At the opening the dyes' plates of 'Two questions, one answer' still read "dye" and "second...". Both sets are CEILINGS in the test (request 2211): a cut plate not on the list fails; a listed one no longer cut is only printed. Neither is mended here: it is ui_labels' layout (a tier for every plate, or a plate of two lines), a stage of Screen's, and the Judge's request 2202 asks it uncut: this stage does not meet that, and says so.

bead_hangs' "a tall glass" is in the equipment list of ui_labels.cpp. strong/thin acids and bases stay where the player chooses (chalk_off_rust, green, hot_without_fire, clean_chalk, pink_saved). Mystery answers (acid, water, full salt water in full_or_not) are the riddle's own.

## Tests
`test_labelwords_1815.cpp`: every vessel label over all puzzle benches fits 40 characters, says no mL/pH/°C (but the given ones) and no bracketed formula; no hint or explain of the 80 says the words taken out.

## Not covered
Hover title vs label agreement beyond these words (no test reads the title); walk-through texts carry none of the old words (test 2).
