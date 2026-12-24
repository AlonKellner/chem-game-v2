# TDD 1191: the release of the right button's press is the item's (Stage 1191)

Main's full run at 69525208b failed `lab_tests.recorder.1.1` and `.1.3` (Watch, 2026-12-24): what was recorded was no
longer what was played. One click on an item was missing in six tutorials (seed 8 `item:stirred`, buffer 5, soap 9,
thermometer 9, ammine 58, specific_heat 30), and soap step 6's `item:tube_b` was named "" where it is.

## Cause (Stage 1028)

An item is chosen by the right button (Stage 27). Since Stage 1028 that press also opens the details, over the bench,
held until the pointer has gone to them (`details_by_right`). The press's own release came at the same point, which
now lay in them: `booknotes_hover` took the pointer there as having gone to them, and `to_panel` moved the release into
the details' space (x 1511 became 13511). The recorder saw a press that moved and ended on nothing, and recorded nothing.
`name_at` also moved points under them into their space, while `locate` (`under_panel(x, y, false)`) found the bench
there: a name not found back where it is.

## Mend

- The details the right button opened are not gone to by the pointer at the point that opened them, within a press's
  own wobble (4 px, as a drag's): its release there is the item's (`right_x`, `right_y`, `at_right_press`), not moved
  into the details' space (`to_panel(..., through_right)` for that point alone).
- `name_at`, the recorder's namer, names what lies under them where they hold nothing at that point (`name_through`,
  `to_panel(..., through_right)`), as a press there shuts them and goes on to it (`press`), and as `locate` finds it
  there. Where they hold something, it is theirs, as before: a first version that passed them wholly named the bench
  under their own rows and controls (`recorder.1`: 30 and 85 names not found back).

## Tests

`test_recorder.cpp`, "an item chosen by the right button, whose press opens the details over it, is recorded as that
click" (Stage 1191): seed played to gesture 8 while recorded. On main: "recorded 7 of 8", the last the panel's tip.
On the branch, the click is recorded. `recorder.1` (every tutorial) is the whole check.

No record moves: the lab is not touched, and a pointer's path changes only where the right button opened the details.
