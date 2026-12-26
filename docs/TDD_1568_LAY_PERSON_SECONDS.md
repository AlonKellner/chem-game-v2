# Stage 1568: lay.10's person given back Stage 1326's seconds

## The request

Main's run on 8bd176c49 (51943772300, Watch, 2026-12-26) fails `lab_tests.lay.10` ("lay: two tubes freezing in a bath of
ice and salt, seen close ...", test_lay.cpp): `CHECK(c.dry > 0)` reads 0, no frame has a tube frozen through. It passed
before Stage 1326 landed (11:37).

## The cause

The test plays freezing_point's tutorial at a person's pace for a fixed time (`close_up(..., person_s)`), then views the
tubes close. Stage 679 (inbox q472 A) set 72 s: the 22 gestures took a person 58 s once the panels were behind their
booknotes, the 10 s over the travel. Stage 1326 makes a booknote open only after the pointer rests on it 0.15 s and slides
Supplies and Storage 0.2 s: freezing_point's person screen time went from 71.1 to 81.6 s (data/times.json, made again by
1326). At 72 s the person has not reached where the tubes freeze through.

## Measured (runners, run 51946412852; a probe, not kept)

| person s | held of read | frames with a tube frozen through |
|---|---|---|
| 72 | 9469 of 15450 | 0 |
| 78 | 10728 of 14540 | 432 |
| 82 | 9876 of 14442 | 432 |
| 86 | 9876 of 14442 | 432 |
| 90 | 9876 of 14442 | 432 |

## The change

82 s: the travel given back, as 679 did (72 + 1326's 10 s); from 82 s the reading no longer changes (the gestures are
done). Only the test's person time changes; nothing of the game. It changes what the test runs, so it waits for the user's
word through the Inbox (as q472 did).

## Records

None move.
