# TDD 1151: what lies under an open panel is not told as there to press (Stage 1151)

A haiku player of `triiodide` (2026-12-24, main 0ee99898c) opened the notices at step 3 and left them open. At step 19
stopper 2 stood under them. `look` told the stopper as any other thing, `click item:stopper_2` pressed the panel, and the answer
was that nothing that can be told changed: the player gave the step up as broken. Replayed line for line, it stood
there again; with the panel shut, or the whole bench in view, the same click took the stopper.

**Cause.** `Ui::Impl::elements_now` meant to leave out what an open panel covers, by comparing the panel's region with
the element's group. `a11y_group` gives a covered thing that same region as its group, so the two were always equal and
nothing was ever left out. A screen reader was told the same.

**Change.**
- `covered_by`: a thing of the room (`room_name`) whose middle lies in the open notices, notebook, debug view, scan or editor is
  not in the tree. The bench's grid stays, what is in hand stays, and the chips of the pour menu cover nothing: they stand
  about the thing they are of.
- `Ui::covered(name)` names the panel; the text player answers "... is under the open notices ..." and presses nothing.
- The keyboard (found by the inbox's question at the sign-off): the arrows step over the bench a square at a time, and came
  to the squares under the panel, where Enter pressed the panel. They now pass over covered squares and stay where none is
  past them, and Tab comes back to the bench on a square in sight.

Not done: Stage 779's clock menu also opens over the room. Whichever of the two lands second adds it to the regions.

Test: `test_text_player.cpp`, `galvanic_cell` with the notices open over its meter, and shut again; and at a person's pace, frame by
frame through `Ui::locate`, a stopper in a flask's neck: the keys, a click, the text player's answer, and all again with the notices shut. `lab_tests.a11y*` as before.
No behaviour of the lab, no record and nothing drawn changes.
