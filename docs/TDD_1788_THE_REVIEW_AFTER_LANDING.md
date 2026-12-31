# TDD 1788: the review after landing

Tooling only: no behaviour of the lab, no digest and no golden moves. It is the second half of the user's order of 2026-12-31T16:22:39Z (`inbox/user_words.md`; the first
half is Stage 1786):

> Yes: from now on, no session's stage needs a review before landing, whichever model wrote it; one review a day after landing, and repairs come first.
> Perhaps a review a day after landing is too much, but maybe a review after the full tests and verification on main is fully reported, that could be in
> less than a day.

and of their word on request 2129, 17:20:12Z:

> One small note - the Judge may approve test becoming looser if they think it is obviously reasonable and does not require my attention. Otherwise, approval required.

`tools/review/required.json`, the user's file, is not touched.

## What is built

| Phase | What | Test |
|---|---|---|
| 1 | `tools/review_landed.py run` (`make review-landed`): due when `main.yml` and `verify-main.yml` have both finished, passed or failed, on a main that holds stages not yet read; at most one round in 6 h (the Judge). It reads what landed from Stage 1786 on, a session's stages together, 8 stages or 6,000 lines to a read, by Opus with the reviewer's instructions as they are | `review_landed.py --self-test` (ctest `review_landed_self_test`): a run cancelled or under way is no report; the older of the two commits counts; nothing is read twice |
| 2 | The ledger, `reviews/landed_findings.jsonl`, added to alone: each finding with its stage, owner, file and line, when it was found, when mended and by which stage. Blockers and majors become a row of the error ledger for the owner, whom Watch tells | the same |
| 3 | `make claim` gives no new number to a session with an open blocker, and prints the finding. `REPAIR=F12` passes, and that stage's landing closes the finding; the next round is told what it said it mends. `KIND=tooling` passes. Watch or the Judge refutes a finding that is no fault, with why | the same, by `peers.py claim` itself |
| 4 | `make review-landed NUMBERS=1`: what the trial is judged by on 2027-01-09, with the stops the Judge set before the first read: over 10 blockers and majors open for 2 days, over 12 h of main red by a landed fault, any save lost | the same: each stop at its limit and one past it |
| 5 | The ruling `reasonable` (`make inbox-rule`): a test made looser, the Judge's alone, with the old and the new figure, what no longer fails and why that is plain. A list of its own for the daily audit (`AUDIT/reasonable.txt`) and in the user's weekly list | `review_gate.py --self-test`, `looser` |
| 6 | The shadow of Stage 1642 ends at 17 stages read, not 20 (audit 2026-12-31, line 28): every stage is read now | `review_shadow.py --self-test` |

`reasonable` is refused, so that the user's own words are needed, for: a record or a golden; a known wrong; a skip or a `may_fail` put in; a test of measured data or of an invariant,
told by its name (`measured:`, `reference body:`, `invariants:`, `sweeps:`, `smooth:`, `carry:`, `pace:`, `golden:`, `digest:`), by its file, by a `check_ID` in its lines, or by its being named in
GAME_SPEC.md or docs/DATA_SOURCES.md; and any place whose test cannot be told. A line outside every test case counts as each of the file's.

## What it does not do

- A tool cannot send a session a message. The owner hears from Watch, by the error ledger's row, and from `make claim`, which prints the finding.
- A blocker holds its owner before anyone has checked it. Of the shadow's 5 stages with a blocker, 3 were confirmed, so some will be wrong: Watch refutes those in the code.
- A session with no name in the inbox's list (`sessions.tsv`) and no `WHO=` is not held. Where the ledger cannot be read the claim passes and says so.
- `KIND=tooling` is the claimer's own word.
- The hours main was red by a landed fault, and a save lost, are noted by hand (`review_landed.py red`, `save`): no record says which stage a red hour is owed to.
- A stage whose read gives no answer three times stays unread, and Watch is told.
- The program that bounds `reasonable` goes by names. A limit in the game's own code that an invariant leans on, in a file whose name does not say so, is left to the Judge where the file has
  a test in it, and refused where it has none.

## After the land

The inbox's hourly `wake.sh` runs `make review-landed` in the background in place of `make review-shadow`: the Judge's file, so theirs to change.
