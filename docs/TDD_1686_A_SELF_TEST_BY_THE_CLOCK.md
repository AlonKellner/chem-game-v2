# TDD 1686: the audit's self-test passes at any hour

Every night from 01:00:00 to 01:23:20 UTC `review_audit_self_test` and `review_shadow_self_test` (one test, both run
`tools/review_audit_test.py`) failed, and with them every gate and every train: on 2026-12-28 the train that carried 1663 and
the gates of 1681 and 1677. None of those stages was at fault. Found by Watch in the ledger.

## The cause

The test writes two answers of one session, 5,000 s and 90,000 s old, and expects the newer one's dollars alone on its day in
`spending.tsv`, which sums by day (UTC). In those 23 minutes 5,000 s ago is still yesterday and 90,000 s ago is already yesterday,
so the two are on one day and the sum is 20 dollars, not 10. The tool itself is right.

## The mend

The older answer is two whole days before the newer one, so they are never on one day. It is still older than the first author
kept, which is what it stands for, and still inside the 72 h that `spending.tsv` reads.

## Test

The self-test itself, run with its clock set to other minutes of a day (a probe, not kept): main's version fails in that window and
the mended one passes at every minute of it.
