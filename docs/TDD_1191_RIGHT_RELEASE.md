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

## Mend: Stage 1028's own rule, kept everywhere

Stage 1028 says the details the right button opens are held "until the pointer has been in them, or a press falls
anywhere but on them", and that a press "anywhere else, even on what lies under them, shuts them and goes on to what is
there". The code took the pointer's first point inside their rectangle as "in them", so a press under them never came.

- The pointer has gone to them once it is over something they hold (`right_holds`: a name of theirs at that point), not
  merely within their rectangle; and not at the point the right button opened them, within a press's own wobble
  (4 px, as a drag's: `right_x`, `right_y`, `at_right_press`), so that press's release is the item's.
- While they are held, a point under them where they hold nothing is the bench's (`to_panel(..., through_right)` in the
  pointer), named so (`name_at` through `name_through`), and found so (`locate_screen`: covered only where they hold
  something, `right_holds`).

- The room's own point (`room_at`, which takes a press on a zoomed view into the room's layout) the same: under them
  where they hold nothing, the room's. It counted them as covering everywhere, so a right press on a tube under them, in a
  zoomed bench, went unzoomed to no item at all, the details shut and nothing chosen (emulsion's step 8, soap's step 6).

Versions that did less or more, each run against `recorder.1`: passing them wholly named the bench under their own rows (115
names not found back); the release alone, with the rest as before, left 7 tutorials' clicks and drags that start under
them, and 5 names (`locate` passing where `name_at` found their rows); a hand passed over them and off, to shut them before what lay under them, shut them too when what it went to was one of their own controls (spectra's lamp's valve: an extra click recorded), and did not reach the zoomed press.

## Tests

`test_recorder.cpp`, "an item chosen by the right button, whose press opens the details over it, is recorded as that
click" (Stage 1191): seed played to gesture 8 while recorded. On main: "recorded 7 of 8", the last the panel's tip.
On the branch, the click is recorded. `recorder.1` (every tutorial) is the whole check.

## Its own gate (the first land, 3d004d8fe)

Seven entries failed on the train and passed on main:
- `inspector.3` and `unknowns.2/.3/.5/.8/.9`. The author's inspector's fields and buttons (`inspect:*`) are pressed
  where they stand, but `name_at` does not name them, so the held details counted as holding nothing there, and a press
  on a field went through to the bench. Mend: `right_holds` also counts the inspector's named widgets.
- `spun_emulsion.2`. tube_b's middle lay under tube_a's held details' temperature row (`record:tube_a:celsius`); the rest
  of it was seen. Mend: `locate` gives, for an item whose middle the held details cover where they show something, the
  nearest of a 7×7 of its points that they leave seen and that `name_at` names as it (none: not on the screen), as a
  hand goes for the part it sees.

Run after: inspector, unknowns, spun_emulsion, recorder, right, booknotes, hand_player, text_player, told, a11y, ui and
reach: 175 of 175 passed (main merged in).

No record moves: the lab is not touched, and a pointer's path changes only where the right button opened the details.
