# TDD 1771: a known failure said again by hand holds past main's own hours

Tooling only: no behaviour of the lab, no digest and no golden moves.

## The fault

A train forgives a test that main itself fails for 24 hours from main's first failing it (Stage 337); after that a person may say it again by hand
(`train.py known`, Stage 932), for 24 hours more. `main_known` passed over the word said by hand wherever main's own record had the same test, so the word never
counted for a test that main's runs were seen to fail: the one case in which it is needed.

Seen on 2026-12-31: the user allows `lab_tests.rekey.2` to stay red until 2027-01-05. Main's own record of it was past its hours at 02:44Z; the Judge had said it
again at 02:36Z, and `make land-status` still printed "past its hours, trains fail on it again". Four trains read around it had not run the test; the next to run it would have failed.

## What is built

| Phase | What | Test (`train.py`, `self_test_932`) |
|---|---|---|
| 1 | Main's own record past its hours and a person's word within its own: the word's time counts | forgiven; without the word, not; with the word past its hours too, not |
| 2 | It is forgiven in the trees main fails it in, no other, and that test alone; main's first failing it is kept, commit and time (`again_at` has the word's), so the alarms and the ledger go on telling the failure's true age | the time is main's; failing in `asan` where main fails it in `core`: not; a second test beside it: not |
| 3 | The conductor's own word (Stage 1580: what a train's search found main alone to fail) renews nothing | not forgiven |
| 4 | A train's search that finds main alone to fail the test leaves a person's word that is within its hours; before, it wrote the conductor's over it | the person's stands; one past its hours is replaced |

## What stays as it was

The 24 hours of each, main's record within its hours, and a word by hand for a test main's runs have not been seen to fail. Main's own run passing the test ends both.
Nobody's word lasts longer than a day: a test allowed for a week is said again each day.
