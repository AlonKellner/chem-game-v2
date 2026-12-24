# Stage 1105: notices counted by how often they were told (main's controller.4, fixed forward)

Main's run after Stage 1029 (run 51488124086, shard-linux 4) failed `lab_tests.controller.4` twice:
`test_controller.cpp:265: CHECK( tuned_after == tuned_before + 1 )`, 1 == 2. A pour makes the controller tune again and
say "controller1 tuned ..." a second time; since Stage 1029 a notice told again of one item at one level in the same
words, its figures aside, folds into the one before ("(2 times)"), so counting the lines found one. The controller did
tune again (its gain 0.0470 to 0.0875; that check passed). Found by Watch; left to main's verification as a long entry,
by design.

## What changes

Tests only; no behaviour of the lab and no record moves. A count of notices is a count of how often each was told
(`lab::notice_times` summed over the notices found), not of their lines; each claim stays as strict:

- `test_controller.cpp`: one tuning more after the pour; and "the controller writes no notice each step", where an
  equality of line counts would pass falsely if a notice folded into an earlier one.
- `test_ideal_volumes.cpp`, `test_instant_reactions.cpp`, `test_volumes_mixing.cpp`: their `warnings` helpers, whose
  equalities expecting none would pass falsely the same way.

## Design

A second tuning, with its new figures, stays news for the player as Stage 1029 shows it: last in the list, its latest
figures, "(2 times)" (Watch's reading; no question to the user).
