# TDD 1925: saving the situation has its gesture rows

Main was red from 2027-01-02 05:57Z: `lab_tests.gestures_1.1` to `gestures_4.1` said `"situation" is in no row of data/gestures.json`. Stage 1870 put a control on the screen (the
line in the clock's menu, and F5) and no row in the list of gestures (Stage 1438).

- `data/gestures.json`: `situation` (the line in the clock's menu) and `situation_key` (F5), each with its script in `data/gestures/`. Playtest owes each a play, as any new row.
- `text_player.cpp`: `key report` is F5. The player by text does the host's part and takes what was asked for, so it is told "The situation is handed over to be saved for a report."; it keeps
  no file. `gestures.cpp`: the key is one that a row must have, so that it cannot go unlisted.
- Tests: the scripts are played by `test_gestures_1.cpp` to `_4.cpp`; the sample list in `test_gestures.cpp` has the new key.

## Why Stage 1870's gate did not say so

Its gate (run 53238809102) left out 594 tests for time, the four gesture shares among them, and so did its train (596). Each plays some fifty scripts, so each is over the limit, though what
failed is the list's comparison with the screen. Left out: a fast case of that comparison alone, or the names of the left-out tests at the ask; the second is a tooling stage of 2027-01-06.
