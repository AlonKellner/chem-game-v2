# Stage 1815: vessel labels name what matters, in everyday words (labelwords)

Rule (the inbox's, request 2194, for the user's 12-31 words): (1) a label names what matters in the vessel for the puzzle, in everyday words; (2) never what a goal or riddle asks for; (3) strong/thin stays where the player chooses between them; (4) no figure the tags show (mL, pH, degrees) unless the figure is the given (ten_times, ten_thousand_times, the density jars); (5) everyday names, not formulas (four_salts stays); (6) fits uncut (40 characters); (7) carry_safely untouched.

## Was / now
| puzzle | was | now |
|---|---|---|
| bead_hangs | full salt water | salt water |
| blue_no_base | vinegar with the dye: yellow below pH 6, green between, blue above 7.6 | vinegar with dye: yellow, green, blue |
| blue_yellow_blue | water with the dye: yellow below pH 6, ... | dye water: yellow, green, blue |
| green | thin acid with the dye: yellow below pH 6, ... | thin acid with dye: yellow, green, blue |
| one_dye_a_little_base, three_metals, too_much, two_dyes | dye: yellow below pH 6, green between, blue above 7.6 | dye water: yellow, green, blue |
| one_dye_a_little_base | caustic soda, by the drop | caustic soda |
| two_dyes | second dye: red or yellow | second dye water: red or yellow |
| chalk_off_rust | vinegar's salt (sodium acetate) | vinegar's salt |
| chalk_with_acid | caustic soda, 5 mL | caustic soda |
| cold_back | saltpetre water, a few grains at the bottom | saltpetre water with grains |
| salt_fire | clear water, a few grains at the bottom | water with grains of salt |
| saltpetre_from_two | Chile saltpetre (sodium nitrate); potash salt (potassium chloride); a pinch of saltpetre (potassium nitrate) | Chile saltpetre; potash salt; a pinch of saltpetre |
| spend_the_acid | white powder: salt and chalk | salt and chalk |
| water_three_ways | ice and salt, −22 °C | ice and salt |
| own_helper | brownish water with copper and iron in it (41 characters) | brownish water with copper and iron |

## Left as they are (and why)
pour_apart / one_cup_short: the dyes named ("hydrochloric acid (bromothymol blue)") are pinned by test_puzzle_labels (Stage 1687), so not touched: the Judge to rule. bead_hangs' "a tall glass" is in the equipment list of ui_labels.cpp. strong/thin acids and bases stay where the player chooses (chalk_off_rust, green, hot_without_fire, clean_chalk, pink_saved). Mystery answers (acid, water, full salt water in full_or_not) are the riddle's own.

## Tests
`test_labelwords_1815.cpp`: every vessel label over all puzzle benches fits 40 characters, says no mL/pH/°C (but the given ones) and no bracketed formula; no hint or explain of the 80 says the words taken out.

## Not covered
Hover title vs label agreement beyond these words (no test reads the title); walk-through texts carry none of the old words (test 2).
