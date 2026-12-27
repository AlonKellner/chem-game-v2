# Stage 1619: a review goes on from the last one

Tooling only, step 2a of the review gate (Stage 1591). The Inbox, 2026-12-27: build the second-review rule now; the audit and the
scorecard come later.

## Why

50 reviews in the gate's first eight hours cost $103.56 at API prices, 34 of them repeats on a branch already reviewed. A re-review
was to read only what is new, but 13 of the 34 started over ($44.01): where main did not merge into the reviewed commit by itself, the
gate gave up. GAME_SPEC.md's version line conflicts at nearly every merge. The other 21 cost $0.86 each on average.

## The rule (the Inbox's, 2026-12-27)

A review goes on from the branch's last review that counts, on a commit the tip contains. The reviewer reads:

1. every line the branch changed since then, a small fix too;
2. how each conflict with main was settled, both sides shown. `git merge-tree` writes the tree with its conflicts marked, and the
   branch is read against that tree (`merged`);
3. what main changed since then in any file the stage touches.

It takes the route the changed files need: native/core, tables and data/*.json go to Fable.

The stage is read whole again (`whole_for`) where the change is over 300 lines, records aside; where it touches `known_wrongs.json`
or the review's own rules; after five re-reviews; and where the earlier review cannot be read or does not count. The lock asks the
same, so a record that went on where it might not is refused. Records made under prompt v1 are not held to the new limits.

**What judges** (`judging`): each place where a CHECK, a REQUIRE or a limit was changed or taken out, or a skip put in, is listed, and
the reviewer calls it stricter, the same, less strict, or cannot tell. Less strict is a blocker whatever the reason (`weighed`): it is
the user's to allow. One that is not answered for, or cannot be told, has the stage read whole in the same run.

**After a block** the next review is handed the blockers, says of each whether it is mended, and gives its own verdict, as before.

`reviews/runs.jsonl` now has each run's `files`, `lines`, `judging`, `unsure`, and in `whole` why it did not go on.

## Tests

`review_gate.py --self-test`: a merge with two conflicts, read as those two files with both sides shown; over 300 lines, and
`known_wrongs.json`, refused by both locks until read whole; the places that judge; and `make review` itself with a stand-in for the
reviewer: it goes on, reads whole where the reviewer cannot tell, and blocks where a limit was widened.

Tried on Stage 1613's own history: its four repeats read 168, 98, 256 and 47 lines, and none starts over; two did.

## Left out

- The lines that judge are found by their words, and in tests by their numbers. A test weakened in another way is for the reviewer to
  find; the instructions (`prompt_v2.md`) ask for it.
- A whole review still lets a widened limit pass where a reason is given (prompt v1's words, kept). Mended by Stage 1620.
