# Stage 1573: a hand on the tap's bar is named `fill:<id>@<mark>` (fix forward of Stage 1412)

Main's run on 8bd176c49 (51943772300) failed `lab_tests.recorder.1.4`, "every tutorial played while recorded: each name its
gestures use is the name found where it is" (`test_recorder.cpp`:233), on Stage 1412's lesson: the first gesture played was
"click fill:beaker_1000ml@500" and was recorded as "click square:19,19". `locate` had the bar's marks (Stage 1412) but
`name_at`, its inverse, did not: only the keys' stop `fill:<id>` named the bar, and not under a pointer. A player's
recorded session (or anything that names what is under the hand) lost the mark the same way. The recorder test plays every
lesson, so a new lesson is all it takes (Watch).

## What changes

- `Ui::Impl::name_through` (`ui_names.cpp`): while a vessel stands under the tap and no fill is running, a hand inside its fill
  bar (its ends, mark 0 and the brim, included) is named `fill:<vessel>@<mark>`, the mark rounded to a mL by the
  vessel's print (`ml_at(y) * scale`): the inverse of `locate("fill:<id>@<mark>")`. Nothing else is named differently.
- `test_ui_tap_stand.cpp`: both ways (Screen's): each mark `locate` finds (0, 50, 100, 175, 250) is named as asked, and a
  pixel on the bar is named a mark whose `locate` point is within half a mark's height of it; off the bar no fill name.
- The recorder test (`recorder: every tutorial*`, long) is run on the branch's remote gate.

No record moves (a name, no behaviour of the lab).
