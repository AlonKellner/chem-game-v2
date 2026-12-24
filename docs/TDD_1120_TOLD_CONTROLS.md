# TDD 1120: what a control is for, told (Stage 1120)

GAME_SPEC §13.18 ("What a control is for, in words"); D28, D35. From Playtest's hand-play findings, through the inbox
(q991, q1013; main cebfd40d3), made one stage after 779 and 1028.

## 1. Why

A text player could not finish three experiments without seeing the screen:

| Found | Journal | Cause |
|---|---|---|
| The report can't be filled in: its fields have no name; the question, unit and instruction are told nowhere | h2-calorimeter, h2-titration | a field's label was what is drawn inside it (empty, then the typed number), else its internal name ("report 0") |
| galvanic_cell step 2: a lead in the hand or laid is only drawn, so a click on a clip answers "Nothing on the screen changed"; the jacks have no name | galv2 | jacks and clips were labelled by their internal names; nothing in the tree held a lead's state |
| galvanic_cell step 5: a click on a record button with the meter in hand puts the meter down | g6 | the button was drawn and told while a hand carried the thing; its press was the carry's (put down) by design |
| electroplating: "a lead off: it reads nothing" above "on its mA input: 201.80 mA" | e3 | the volts row was drawn whatever input the meter read on |
| henry: "+ T" told as "plunger at 78.78 mL, free + T" | h3 | a record button's label was every text drawn in its rectangle, a readout row's among them |
| "notebook" and "notices" told as regions, though pressed; a monitor's two ports have no name | dilution | `role_of`; internal names |

(The clock's name, the third finding, is Stage 779's.)

## 2. What changes

- `elements_now` labels by purpose: a report's field by its question and unit, its value what is typed (or the choices
  picked) and the check's words; a choice by its question; `report:check` valued by the report's instruction. Jacks by
  instrument and name (`a` read as mA), clips by electrode, each valued by the lead on it or the lead begun and in the
  hand; `port:`/`sense:` as a monitor's signal port and sensor; `record:` by `record_name`.
- `report_says(k)`: the check's words, one function for the drawing and the tree.
- `record_buttons()` is empty while a hand carries (`carrying && drag >= 0`): no button drawn or told whose press does
  something else.
- `readout_meter`: on its mA input with no volts, the volts row is not drawn.
- `role_of`: the notebook and the notices are buttons.

## 3. Tests (`native/tests/game/test_told_controls.cpp`; each fails on main first)

1. galvanic_cell: jacks and clips named; the lead begun at the com jack told at the jack and at every end it can go to; once
   laid, told at both ends; the report's field, choice and check told; the field a text field.
2. The notebook and the notices are buttons.
3. The meter chosen shows its record button; picked up, none.
4. electroplating: the mA reading never drawn with "a lead off".
5. henry: `record:co2:celsius` labelled "+ T"; dilution: the monitor's port and sensor named.

Stage 1054's lists (`test_a11y_gaps.cpp`) fall by what this stage tells: the report's rows, the jacks and clips, the
notebook and the notices; "not told: #:#" moves from the list of everywhere into the three tutorials that still find it
(galvanic_cell no longer does). Nothing is added.

## 4. Records

No behaviour of the lab changes: no record moves. The screen draws no record button while a hand carries, and the
multimeter's volts row is gone on its mA input; no screen record holds either.
