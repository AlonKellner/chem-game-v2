# Stage 1703: a refused place is asked again when its mend stands elsewhere

Tooling, going on from `docs/TDD_1696_RULED_ONCE.md`; asked by the Judge on 2026-12-28.

A place that judges less and that the inbox refused stayed refused while its text stood. Stage 1699 made the mend that was asked for
in another case of the file: the refused lines were unchanged, `make review` refused, and only a changed line got the place asked again.

## The rule now

`make review-again PLACE=n[,n] MEND=file:line COMMIT=sha WHY='how it answers the refusal'`, in the stage's worktree:

1. The place must be refused and stand at the tip. (One whose text changed is asked of by `make review` itself, as before.)
2. The mend is checked by git: the commit is the branch's own and not main's, it is newer than the refusal, and it wrote that very line as it stands
   at the tip.
3. The inbox gets one request with the places: what was there, what is, each earlier refusal, the line of the mend and the author's words.
4. The place is pending again. It keeps the stage from landing as any pending place does, an override or not. The author cannot clear it.
5. `allowed` still needs the user's own recorded words. Refused again, the same mend cannot be named again: it is older than that refusal.

`make review`, `make ask` and the train now say the place's number and this command where they name a refused place.

Not covered: the tool sees that the line is there, not that it answers the refusal; that is what the inbox reads.

## Tests

`review_gate_self_test` (`asked_again`): refused for a commit that did not write the line, one of main's, one older than the refusal, a line that is not
there, no reason given, a place that does not stand, one that waits already; asked once with all of it in the request; no landing while it
waits, by an override neither; not allowed without the user's words; refused again, and the same mend not taken twice.
