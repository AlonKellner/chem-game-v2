# TDD 1363: a valve's gesture named, and Not now says what is left

Two Playtest findings (GAME_SPEC §13.2). `native/tests/game/test_tutorial_steps.cpp`.

## 1. A step that opens a valve names the gesture that shows it

The demo's step 30 said "Choose the burner and open its valve all the way." Three players could not find the valve: it
shows only in the burner's details, which the right button on the burner opens (`ui_press.cpp`, Stage 1028: a right
click chooses the item and holds its details open until the hand has been in them).

- Every step whose `play` opens an item's valve (`"valve:<id>@<share>"`, the share above 0) now says "right-click" and,
  in the same clause, a word of the item's id ("burner" of `burner_a`, "lamp" of `lamp_h`). Thirteen steps in eight
  tutorials were reworded: demo (steps 14 and 30), dumas 6, flames 2, heating_curve 8, magnesium_oxide 6 and 16,
  oxygen_chlorate 9, 10 and 13, specific_heat 11, vacuum 12 and 14. The other 30 such steps said it already.
- Steps that shut a valve are not held to it (the finding was of opening; a valve once found is found again).
- **The gesture is written once**: `SHOWS_VALVE` in the test. Screen's Stage 779 turns the valve into a knob on the
  burner's card, shown by resting the hand on it; Screen then rewords the tutorials in a stage of its own, and the check
  changes by that one constant (and, if the knob is not named after its item, the clause rule beside it).
- **The button each step names** (Stage 691's `name_buttons`, "pick up", then the first "right-click"/"click" after it):
  every "right-click the burner" was put after the carry's own click, so each carry keeps its button. dumas 6 and
  specific_heat 11 keep "click the water bath" (left); magnesium_oxide 6 and oxygen_chlorate 9 keep "click a free square"
  and "click the crucible"; magnesium_oxide 16 and oxygen_chlorate 13 named no click for their carries and still name
  none (a "right-click" before any "pick up" is no carry's).

## 2. Not now says what is left of a step

oxygen_chlorate's step 2, "Pick up the crucible, lid and all, and click the balance. Right-click the balance and click
"+ mass": the first weighing.": with the crucible already on the balance, "Not now" said the whole step again, and a
player weighed it again until they gave up.

The card can tell which parts are done: each check holds or not, and each part of the text can be matched to the checks
it asks for by their words. No data changes.

- `parts_of`: a step's text in its sentences, and the clauses a ";" ends (a stop is one a space follows, so "0.5 g" is
  none).
- `told_words`: the words that tell what a part or a check is of: none under three letters, nor a gesture's ("click",
  "pick", "right"), nor a plural's "s".
- `parts_asked` (at open): each check is asked for by the part, or the parts, sharing the most of its words; a check
  sharing none is asked for by no part.
- `left_of` (each fill): a part is done where it asks for a check and all it asks for hold. `TutorialView::left` is the
  text without its done parts, its first letter capitalised and a last ";" made a stop; the whole text where none is
  done (or all are). The card itself keeps the whole step.
- Said by `asks_still` (`ui_impl.hpp`): "Not now. Still to do: ..." where a part is done, "Not now. The tutorial asks:
  ..." as before where none is; the same in a square taken (Stage 1047) and a thing cleared out of the way (Stage 689).
  "Not that: ..." (the editor, typing) and "The clock waits for you: ..." say `left`.

What it leaves alone, and why it errs that way: a part that no check names stays (a sentence of context, "Keep it so
for 8 minutes"), and a check that names two parts as much keeps both while it is open. So a part is left out only where
its words tie it to checks that all hold.

## Tests

- `cards: a step that opens an item's valve names the gesture that shows the valve (Stage 1363)`: the rule on the demo's
  old text (fires), then every tutorial (43 steps open a valve).
- `oxygen_chlorate: the crucible put on the balance, Not now says only what is left, the "+ mass" (Stage 1363)`: at a
  person's pace (`Pupil::person`), the lid on, the crucible on the balance, then the manganese dioxide set on a free
  square: refused, the message names "+ mass" and not the carry.
- `a step's parts: what is left leaves out a part only where every check it asks for holds (Stage 1363)`: three parts
  and their checks in each combination; a part with no check, and a check tied to two parts.

## Records

Card text moves `data/times.json`'s `reading_s` (words at 120 a minute), no `minutes`:

| Experiment | reading_s | Moved |
|---|---|---|
| dumas | 181.0 -> 182.5 | +0.83 % |
| flames | 761.0 -> 763.0 | +0.26 % |
| magnesium_oxide | 215.0 -> 217.0 | +0.93 % |
| oxygen_chlorate | 277.5 -> 282.5 | +1.80 % |
| specific_heat | 175.5 -> 177.0 | +0.85 % |
| vacuum | 221.5 -> 223.0 | +0.68 % |

demo and heating_curve keep their word counts. All six are made again here (`make times-record
ID='dumas,flames,magnesium_oxide,specific_heat,vacuum,oxygen_chlorate'`); oxygen_chlorate's moves beyond the 1 % its
test allows, so it is listed for the user (`make approvals`: land first, approve after).
