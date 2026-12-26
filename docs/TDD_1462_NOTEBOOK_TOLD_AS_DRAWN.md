# Stage 1462: the notebook tells only the buttons it draws

Playtest, writing Stage 1438's gesture scripts: the notebook told "button (no name)" four times, and "submit" and
"merge" at 6,6. Reproduced (fizz, freshly opened, the notebook opened by hand): every one was a control told where
nothing is painted (GAME_SPEC §13.18: the tree tells what the screen shows).

## What changed

- `notebook:submit` and `notebook:merge`: names left in `ui_names.cpp` since Stage 234 with no place on the notebook
  (`notebook_rect` has none), told at a corner. Taken out of the screen's names.
- `notebook:log:1`, `:5`, `:30` and `notebook:unlog`: drawn only once a reading is recorded (ui_aids), and their press
  leaves at once with none (ui_notebook). Their locate now asks the same: with no reading they are nowhere, so not told.
  With a reading they are told by their painted words ("1 s", "5 s", "30 s", "stop"), as before.

## Tests

- `test_ui_notebook_named.cpp`, at a person's pace (a `HandPlayer` opens the notebook):
  - with a reading recorded (fizz's flask's temperature): every notebook button is named by its painted words, pointing
    at the 5 s button tells "5 s", and no submit or merge is told. Failed on a scratch revert of the names' removal
    (submit and merge told at -12,-12, nameless).
  - with no reading: no button without a name, and no log button told. Fails on the commit before the mend.

No record moves.
