# TDD 1786: no review before landing; what a stage changes of main's tests is ruled on

Tooling only: no behaviour of the lab, no digest and no golden moves. The user, 2026-12-31T16:22:39Z (`inbox/user_words.md`):

> Yes: from now on, no session's stage needs a review before landing, whichever model wrote it; one review a day after landing, and repairs come first.
> Perhaps a review a day after landing is too much, but maybe a review after the full tests and verification on main is fully reported, that could be in
> less than a day.

It ends their rule of 2026-12-26 (Stage 1591) that a stage Sonnet wrote never lands unread. `tools/review/required.json` is the user's own file: this stage is signed by the
user alone, by the lock that main has.

## What is built

| Phase | What | Test |
|---|---|---|
| 1 | `required.json`: `before_landing: false`; no session named, every Claude model trusted; the user's words in it. The gate reads it from main, as before | `review_gate.py --self-test`, `after_landing`: refused by any hand but the user's; once on main a stage of Sonnet's, of Opus's and of an unknown session's lands with no review |
| 2 | `tools/changed_tests.py`: a program, no model, lists every place where a stage changes what main tests. It does not say which way: a tightened number is listed as a loosened one is | `changed_tests.py` (ctest `changed_tests_self_test`): 16 changes listed, among them a loosened number, a removed CHECK, a case deleted, a shorter loop and a golden made again; 9 not listed |
| 3 | `make ask` puts the places to the Judge in one request, was and now. The sign-off, the land and the train refuse the stage until each place, as it stands on the tip, is ruled on; no override passes it. A place changed after its ruling is asked anew. A sign-off asked before this came to main is not held to it | `after_landing` |
| 4 | A ruling more, `stricter`: a test made tighter. `no_less` is refused where a number changed, so a tightened one had no ruling but the user's own word. The Judge's alone (tightening is theirs by the user's delegation: the Judge, 2026-12-31). Refused: a reason without the old and the new figure and what fails now; a limit seen to go the other way; a comparison changed or a check gone beside it, so what is tighter in one respect and looser in another stays the user's; a record. A list of its own for the daily audit (`AUDIT/stricter.txt`), and in the user's weekly list. A known wrong put in is neither `no_less` nor `stricter`: the user's words alone | the same |

What is listed (`tools/review/places.json`): in a test, any line of code changed or taken out; in other code, one that judges or holds a limit; a skip, a may_fail or a known wrong put
in; an early way out put into a test that stands; a record changed, one place a file. Left out: blank lines, comments, a re-indent, new cases and checks, a new record, documents, and
a whole block moved as it was. A block's move is used up once, so two alike made one is a case gone.

Over the last 34 landings it would have listed 5 places a stage at the median and 33 at most (Stage 1722); 11 stages had none.

## What it does not see

- A test weakened without a line of it changed: a helper outside the tests' folders that judges by no word the program knows, or a tolerance in a data file that is no record. The
  review after landing is what reads for these.
- A new line put in before a check that makes it always true (`x = 0;`), where nothing is changed or taken out.
- An early way out put in together with a new case, in one hunk.

## What stays as it was

`make fail-first`, the gate and the Judge's sign-off are asked as before. `make review` still runs for who wants it. A place an earlier review sent to the Judge is still waited for.

## Not in this stage

The review after landing, its ledger of findings and the refusal of a new stage to an owner with an open blocker are the next stage's. Until it lands, the daily audit is what reads
landed stages.
