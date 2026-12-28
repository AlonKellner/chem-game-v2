# Stage 1696: a place that judges less is ruled on once

Tooling. The review audit of 2026-12-28 (inbox request 1857, order A): 18 of 89 blocked reviews, about $40 in 37 h, said nothing
new. The user's rule is that a test or a limit is loosened by the user's own recorded word alone. The reviewer cannot see that
record, so it blocked the same place at every round (six repeated on 1575, five on 1665).

The rule stays. Who holds the record checks it, once.

## What happens now

1. The reviewer answers for each changed place that judges, as before (`judged`). A `less` is no blocker any more: the place is kept as
   `pending` in `reviews/rulings/<branch>.json`, and the inbox is asked once (a request of kind `judge`, all the run's places in it).
2. The inbox rules on each: `make inbox-rule ID= PLACE= RULING=allowed WORDS='...'`, or `RULING=refused WHY='...'`. The last ruling
   answers the request; it cannot be answered with a place left.
3. `allowed` is refused by the tool unless the words are found letter for letter (white space aside, 12 letters at least) in what the user
   said: in an entry of `user_words.md`, which the Front alone writes (its quoted words, or its indented lines where it says "verbatim below";
   not the topic, nor the Front's remark), or in a verdict of `verdicts.jsonl` given by the user. Not in `taste.md`: the inbox writes that
   itself. An older word found there alone is first put in `user_words.md` by the Front. The ruling keeps the words and names the place.
4. The stage neither is signed nor lands while a place stands pending or refused, an override or not (`review_gate.lock`, asked by the inbox
   and by the train). The user's own signature stands over it, as over a review.
5. A ruling is of the place's exact text: the hunk of the branch against main, by its hash. Changed since, it is asked of again; what
   judged put back, it is gone. A limit of the stage's own that main never had is held by its own lines.
6. No review is spent on a branch with a place refused. One with nothing changed and nothing answered was refused already (Stage 1639).
7. A review from before this stage that blocked a place so: the next `make review` turns that finding into a place.
8. The reviewer is told (prompt v5) not to write a finding for a listed place as well, nor to raise one marked `ruled`.

At a branch's third blocked round (rounds blocked by such places alone left out) `make review` says to send the Judge the list of its
blockers: the Judge chooses Opus on it, a cut, or parking. A trial over six branches (order D); no code beyond the line.

The shadow, which reads stages landed already, asks no ruling: its findings are as they were (`as_findings`).

## The audit (its idea 7)

A block that only repeats an earlier one of its branch (each blocker of the same file and category, the lines about it unchanged)
gets `repeat_of`, is counted as `repeats` and is not judged again; `pending_ruling` counts the places asked of. `landings.tsv` has the
session beside the model. A run keeps the session that made it, so that a branch not asked for yet has its author's dollars.
Those "not known" in the scorecard are landings from before Stage 1591 kept an author; they leave its window by themselves.

## Tried on the records as they are (a copy)

- 1430: its row in `known_wrongs.json` becomes one place, asked once; its three other blockers stay.
- The repeats found: 12 (1575 six, 1665 five, 1430 one). The audit counted 18: the rest had one new finding beside the repeated.
- 25e1fd4 (1647) was blocked for a case of the stage's own although Stage 1668 exempts those: it was reviewed at 16:58, and 1668
  landed at 18:04.

## Tests

`review_gate_self_test`: pending, then an override, refused by both locks; wordings that the user is not on record with refused
(words in `taste.md` alone, the Front's remark beside a quote, a topic, the inbox's verdict, a changed number among them); a file changed by hand refused;
allowed, lands; its text changed, asked again; refused, neither lands nor is reviewed; put back, free. An older review's finding becomes a
place once. `review_audit_self_test`: what is a repeat.
