# Stage 1705: a test only moved or reworded may be ruled to judge no less

Tooling, going on from `docs/TDD_1696_RULED_ONCE.md`. The Judge asked the user on 2026-12-28 (14:56): "may I rule 'this change judges no less than
before', with my reason written down and shown to you in a weekly list, when a reviewer flags a test that was only moved? ... A real loosening would
still come to you." The user, 15:12:08Z: "The rule itself: Recommendation approved".

## The rule now

`make inbox-rule ID= PLACE= RULING=no_less WHY='what it checked before, what it checks now, why nothing is lost'` (60 letters or more). It holds
for the place's exact text and is asked again when that changes. The stage may then land.

It is the Judge's alone: the tool takes it from the session that the inbox's own list (`sessions.tsv`) names Judge, by the session id Claude Code
gives each command, and not from the session that asked, nor from one not in the list. The ruling keeps who gave it and in which worktree, and the
week's list says both. (A session that set another's id by hand would pass: the id is a record, not a lock.)

The tool refuses it (`review_rulings.loosens`), whatever the reason, where:

- a line's number or comparison alone changed (`frames(2, x, y)` to `frames(20, x, y)`);
- what something is held to changed: the far side of a comparison, or an argument with a number in it of a tolerance, a wait, a frame count or a
  time limit;
- fewer checks came in than went out. A check that stands elsewhere in the same file at the commit asked of was moved and is not counted.

It does not ask which way a number went: a stricter one is refused too, and then takes the user's words, as before. Comments and the words in strings
are left out. What it cannot see is left to the reason and its readers: an easier case with the same checks, a helper that checks less.

Tried on all 33 rulings on record: 1685's places 1 to 6, 14, 15 and 16 cannot be `no_less`, nor 1689's 1 and 3, nor 1699's 1, 3 and 4. 1699's place 9, the
one the user was asked about, can.

## Who reads them

- The user: from Saturday 00:00 UTC on, the first hourly run of `make review-audit IF_DUE=1` puts the week's rulings at the end of `for_user.md`: place,
  who gave it, before, now, reason (`review_rulings.weekly`; once a week, marked in `reviews/no_less_told/`). A week with none writes nothing.
- The daily audit: `AUDIT/no_less.txt` has the last 7 days' rulings. It reads up to three and says of each whether it holds; the answer stands in its
  request.

A branch whose tools are older than this stage cannot read a rulings file with a `no_less` in it ("were changed since"): it merges main.

## Tests

`review_gate_self_test` (`no_less`): another session, one not known and the one that asked refused; fourteen loosenings refused and six moves or rewordings let through, most from the real rulings; a check moved within
its file; a short reason; a number, whatever the reason; the ruling opens the land and its text changed closes it; the week's list written once, on
Saturday or later, and not again the next week. `review_audit_self_test`: the audit's word on a ruling is told; `audit_records.py` run by its own command.
