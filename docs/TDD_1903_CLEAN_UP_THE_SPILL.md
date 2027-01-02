# Stage 1903: puzzle 42, clean up the spill

**Why.** The section's show-off was written and never built: it waited for calcium chloride, which does not boil to a dry white salt in the game. With another acid and another
powder it can be built now (the Judge, request 2330, A). The title, the asking and the idea stay.

**What changes.** The bench `clean_up_the_spill`, its catalogue row after "Name five clear cups", design row, steps and text. The screen's numbers after it move up by one. No
line of the lab changes.

## The bench

20 g of sand wet with 10 g of water and 20 mmol of sulfuric acid; 60 g of water, all there is; 8 g of magnesium carbonate (the acid needs 2.8 g), on its plate "powder", and
what it does is said in the first hint; two funnels with paper; a flask; a 250 mL dish of quartz glass; a burner.

Limits: in the sand at most 0.065 g of acid; in the dish at least 2.3 g of magnesium sulfate monohydrate, dry, with at most 0.52 g of magnesium hydroxide (0.365 g of the
oxide), which is what the powder becomes when it is boiled dry.

| What is done | Acid left in the sand (at most 0.065 g) | Salt (at least 2.3 g) | Powder left in it, as hydroxide (at most 0.52 g) | Won |
|---|---|---|---|---|
| three rinses of 20 mL | 0.042 | 2.65 | 0.35 | yes |
| six of 10 mL | 0.016 | 2.69 | 0.35 | yes |
| two of 30 mL | **0.077** | 2.60 | 0.35 | no, and told |
| one of 60 mL | **0.195** | 2.44 | 0.34 | no, and told |
| too little powder (2 g) | 0.042 | **1.28**, in 0.49 g of acid | 0 | no |
| half the powder, the spare not filtered off | 0.042 | 2.71 | **0.54** | no |
| all the powder, the spare not filtered off | 0.042 | over 2.3 once dry | **over 2.2** | no |
| stopped before dry | 0.042 | **0**, in 33 g of water | | no |
| the flame left on full | 0.042 | 2.65 | 0.24 of the oxide | yes: it harms nothing, the dish stands 627 C |

The written way keeps 1.5 times from the acid's and the powder's limits, and 1.15 from the salt's: there is no more salt to be had than the acid gives.

The powder's 0.35 g is no slip: water full of the gas it gave off holds some of it, which no paper stops.

## By hand gestures

`chem_tool play` (clicks and held pours, the clock at 1x). The water pours 55 mL a second by hand, so 20 mL is a hold of about one second; the pour's own panel has a slider for who
wants it exact. Three holds of 1.05 s, 1.05 s and the rest: the sand is won. Uneven ones (0.95 s, 1.25 s, the rest): won. One long and the rest: not won, and "the clean water
is used up" is told. The whole road, the powder, the second paper and the boiling with it: both goals met within 17 minutes of the bench's clock, most of it the boiling, the flame on full; 2.68 g lies in the dish (at most 643 C, whole).

## Mistakes told

"The clean water is used up": under 3 g of it left in its cup with more than 0.065 g of acid in the sand, for 60 s (so that the last rinse has run through).

## Tests

`test_clean_up_the_spill_1903.cpp`: the written way, with its room; one rinse and two; too little powder, half and all of it unfiltered, and stopped early. PZ1 plays the
solution. Counts of main's tests: `test_labelwords_1815.cpp`, `test_goal_labels_seen.cpp`; the puzzle named in `test_puzzle_labels.cpp`, and its wet sand in `test_tip_slurry_1689.cpp`.

## Not covered

No person has played it yet. The salt is the monohydrate however hot the dish gets: the game does not take its last water, which a real one gives up at a high heat.
