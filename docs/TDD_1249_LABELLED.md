# Stage 1249: a goal by the player's own label

Puzzle systems 2 (goals and judging) and 3 (secret vessels, Stage 1170, session Puzzle). The inbox's answer to q1088:
the goal term that reads Stage 1170's second label goes to Flow's goals schema. Stacked on Stage 1170 (the label) and
Stage 1223 (the colour term, beside which it is written).

## What it does

- A quantity `"labelled"` (GAME_SPEC §13.5) whose measure is the words a label may be, `|` between them
  (`"acid|hydrochloric acid"`). Its value is 1 where the player's own label on the vessel (`ItemView::second_label`) is
  one of them, their case and the spaces round them aside (`lab::labelled_as`: " Acid " is "acid"), and 0 where it is
  not, or where the vessel has none. An empty word ("acid||hcl", " ") is refused.
- A goal asks it with `at_least 1`. Its slot says `is labelled "acid"` (the first word), and where a vessel is in the
  slot, its label now (or "unlabelled").
- A secret bench's goal can so ask the player to name a vessel for what it holds; the goal is the author's, so it may say
  the word.

## Tests

`native/tests/game/test_goals.cpp`: on a secret cup of acid, "water" and "acid?" do not meet "acid|hydrochloric acid",
" Acid " and "hydrochloric ACID" do, an empty label does not; the quantity shown as `labelled "acid"` or not; four empty
words refused. At a person's pace (`lab::Pupil`): the cup chosen by the right button, its readout's label button
pressed, "Acid" typed eight keys a second, not met before Enter, met after, the slot drawn "met".

## Records

No record moves and no schema moves (a quantity's what and measure are free strings).
