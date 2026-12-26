# Stage 1576: a merge that leaves lines out on purpose says so

Tooling; no behaviour of the game, no record, no limit moves. Found by Watch on 2026-12-26.

## What happened

`merges_keep_lines` (Stage 1516) names every line a merge lost with no conflict, and passes once the branch holds the line again. Stage 773's merge
with 1167 (3946db129, 2026-12-24) wrote its own rule for what a bed keeps anew as 1167's, inside the merge, and its message says so. Two days
later the check named 11 lines of it in 1345's train: 7 in `lab_impl.hpp` (`pores_m3` and two more, now `bed_keeps_m3` and `cake_keeps_m3`), a row
of `DATA_SOURCES.md` since reworded, and 3 of the spec's that 773 makes untrue. The only ways past it were to put the old rule back, or
to rewrite the branch's history, which no stage may.

## The change

- A commit of the branch says it: `Merge-Meant: HASH why`, a line of its message (nine digits of the merge's hash at least, ten letters of a reason).
- The check then prints every line that merge left out, with the reason, each time it runs, and does not fail on them. It holds for
  that one merge: another merge's losses fail as before, and so does one with no reason.
- It is for the branch's author, who has looked at each line. A line dropped by a driver is still put back by hand.

## Tests

`land.py self-test`: another hash, a hash with no reason (both fail), and the merge's own with one (passes). On stage-1345's tip: 11 lines named, exit 1;
with the word, the 11 printed as meant, exit 0.

## Beside it: separate's shares

Main failed `shares_drift` from Stage 1393's land (12:33) on, found by Playtest: `separate`'s golden record moved with 1393, and "the copper oxide in
the mixture" kept in `data/shares.json` (0.000033) is no longer the record's (0.000133, within 0.000095). It is listed in
`bench/verify/shares_pending.txt`, Stage 416's way: the conductor measures it on main after the land and takes the line out.
