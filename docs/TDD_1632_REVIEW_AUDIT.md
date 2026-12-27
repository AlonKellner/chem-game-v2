# Stage 1632: the reviews are audited each day

Tooling only: step 2 of the review gate (Stage 1591). The user, 2026-12-26: "randomly sample some of the reviews each day, and inspect
them with ... Fable, whose goal will be to improve the review process and ensure that the review quality and eventual resulting features
and code are of the highest possible standard, and the cost effectiveness of the feature and review combined for the land." 2026-12-27, of
the ideas the Inbox wrote down: "make sure that the daily Fable efficiency review knows about it. Fable will decide which should be
implemented and how to maximize the efficiency."

And, the same day: "Fable should have complete freedom. It may decide to build something completely different or explore things that were
not planned for it. The Fable audit should prioritize the non-fix game landings per week above all, it should not adhere to your [the
Inbox's] preferences if it decides against them."

## An audit (`make review-audit`, `tools/review_audit.py`)

1. **The sample**: landings of the last 48 h, none twice, in an order drawn by a seed that is kept. First those that must be looked at:
   one an alarm of main named as what broke it, one signed over its review, a change of over 300 lines passed with no finding. Then by
   turns one passed by its first review, one blocked on its way, and one a trusted model wrote with no review, to compare with.
2. **Blind, then beside**: Fable judges a stage by its change alone, told nothing of its reviews. Only then, in the same session, is it
   shown them and what main did since: what they missed, what they got wrong, a grade.
3. **The day's decisions**, with one objective: non-fix game landings a week. Fable is given the scorecard, every block not judged yet, the
   stages it looked at and the ideas' file whole (`inbox/review_efficiency_ideas.md`: an input of every audit, and none is made where it
   cannot be read), as suggestions. It reads what else it wants: main's whole tree, and beside it `AUDIT/`, copies of the records: every
   landing of 14 days with its kind, cost and hours from ask to land; spending by session and model; the reviews and their runs; the
   efficiency log; the trains' log; every verdict. It decides whatever it finds worth deciding, in the reviews or outside them: implement
   and how, try beside, reject, or wait, with the numbers. For each block: confirmed, refuted, petty, or not to be told.
4. **It carries itself on**: it may name landed stages it wants to look at next time, which come first, and it leaves itself a note.
5. **What it leaves**: its decisions written under each idea in that file, its own at the list's end, and one request to the Inbox that
   holds everything. **It changes no rule by itself**: each change is a stage. Two decisions alone go to the user, at once: one that would
   let a cheaper model's stage land without a passing Opus or Fable review, and one that would change `required.json`. The tool marks the
   second by itself.

## What is recorded

In `inbox/reviews/`: `outcomes.jsonl`, each block's outcome and why (idea 7); `audits.jsonl`, each audit whole, its seed and cost;
`scorecard.jsonl`. `make review-card` prints the scorecard with no model asked:

- **Dollars a game landing by the model that wrote it**: what the sessions that landed game stages spent, at list prices, each answer
  once, with those stages' reviews. It counts from the first request that keeps its author (Stage 1591), so no landing is set against
  spending from before. The prices give back two runs of `runs.jsonl` to six places.
- **What each block led to**: whether the next reviewed commit changed the files it named, the rounds and dollars to a pass, and the
  most the author can have spent on it (all its session's answers meanwhile, its other work included).

First reading, 2026-12-27, over 16 h: Opus 0.40 % of a week's use a game landing (15 landings), Sonnet with its reviews 0.29 % (11).

## Its own cost

$15 for each of the first three audits, then what the last one asked for, between $5 and about 2 % of a week's use over seven days (the
Inbox, request 1776; Stage 1635). $5 of it is kept for the decisions (Stage 1638). Fable's whole reviews have cost $2 to $9 each, so that looks at about
four stages. The order puts the ones that must be seen first, and the request says how many were left. One audit runs at a time. `IF_DUE=1` runs at most once in 20 h, a failed audit counted.

## Tests

`review_audit.py --self-test`, on a repository, reviews and sessions of its own, Fable played by the test: an answer counted once at its
model's price; what follows a block; the sample's order, the same for the same seed; an auditor not told of the reviews before it has
judged; no audit without the ideas' file; the records
it is given; its note and the stages it asked for, brought back the next day; marks under the right idea and nothing else changed; a failed audit changes nothing and is
not tried again that day. Tried once on Stage 1625 with Haiku in Fable's place ($0.02).

## Left out

- An alarm names a stage only where one alone can have broken main. A fault found later by a person or another session is not counted
  as an escape yet.
- A session that works on several stages at once has its spending counted whole: right for a model's landings together, not for one stage.
