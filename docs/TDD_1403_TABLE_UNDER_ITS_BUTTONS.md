# Stage 1403: the notebook's table begins under its erase and export buttons

Playtest on main a01ebe8a8 (the inbox, 2026-12-25), standard_addition: with "Fe = 0.05" written, the notebook's
"export" button was told "export 0.05 (written)": the table's first row was drawn over it.

## Why

The table began at `NOTEBOOK.y + 80` (a text's baseline), and its value column at `NOTEBOOK.x + 360`; "erase" and
"export" stand at `NOTEBOOK.y + 52` to `+ 82`, "export" from `NOTEBOOK.x + 340`. The first row's value was drawn inside
"export", and the tree, which tells a button by what is painted in it, told both.

## The mend

`ui_aids.cpp`: the table begins at `NOTEBOOK.y + 100`, under the buttons; its ten rows end by `NOTEBOOK.y + 289`, over the
plot's axis buttons (`NOTEBOOK.y + 316`).

Not repeated: Playtest's other sighting in the same play (the spectrophotometer's "cell" took text typed into the report,
"0.109"); seen once, with no way to it found. Left to Playtest to repeat.

## Tests

`a11y: at a person's pace, a notebook entry is not drawn over its erase and export buttons: each is told by its own word (Stage 1403)`
(`native/tests/game/test_a11y.cpp`): two entries written, the notebook opened by a hand moved to its button over 0.6 s and clicked; on main it fails as Playtest
found (`notebook:export reads "export 0.05 (written)"`), with the mend it passes, with test_notebook, test_notebook_answer
and test_export.

## Records

None is expected to move (the notebook's table is no digest's); the branch gate holds it.
