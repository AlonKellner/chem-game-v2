# Stage 1591: the review gate, step 1

Watch, 2026-12-26; the Inbox's brief, approved by the user. The user's words: cheaper models only behind "reviews by stronger
models as a strictly enforced gate/requirement, either Opus or Fable. I am not trusting Sonnet with landing things
independently."

## What it does

A stage written by a cheaper model lands only with a review that passes, made by Opus or Fable, of the very commit asked.

`make review`, in the stage's worktree, committed: a run of `claude -p` of its own. It has fresh context (no CLAUDE.md, no memory,
no hooks, nothing of the session that starts it), may only read (Read, Grep, Glob), and works in a copy of the commit made for it,
so what the session edits meanwhile is not seen. It is given the change against main, the list of files, and the names of the
stage's TDDs, and answers in a fixed form: `pass` or `block`, and findings (blocker, major, minor; category; file and line; text). A
blocker blocks whatever verdict stands beside it. The record is kept in the inbox's folder, `reviews/<commit>.json`.

| File in `tools/review/` | Whose | What |
| --- | --- | --- |
| `required.json` | the user's: a change to it is signed by the user alone, which both locks hold | who needs a review |
| `routing.json` | the Inbox's to tighten, the user's to loosen | which model, effort and most cost a kind of file has |
| `prompt_vN.md` | the same | what the reviewer is told; the highest N |

All three are read from `origin/main`, never from the branch under review.

Routes: words, puzzles' data and records alone, `light` (Opus, medium effort); the kernel, the tables and the physics data, `science`
(Fable); all else `full` (Opus, high). A change takes the strongest route any of its files needs.

## Who wrote it

Three things are asked, and one is enough to need a review:

1. the name of the session that asks (`sessions.tsv`): Flow, Puzzle, Year1 and Speed today;
2. the models that answered that session since the stage's first commit, from the session's own record on this Mac: what ran, not
   what it says it is. Kept in the request as it is asked;
3. the `Co-Authored-By` lines of the branch's commits, read again at each lock. A commit that names no model needs one.

Not known is needed. A stage of Opus made on a Sonnet stage not yet landed carries its commits, and so needs one too.

## The two locks

Both ask one question, `review_gate.lock`:

1. `tools/inbox.py decide`: no `signed`, and no provisional go-ahead, by the inbox or by rule.
2. `tools/train.py`: the stage does not board, and is asked again at the push to main, the one place every lane goes through.
   `make land` says the same before it queues.

Refused: no review; one that blocks; one of another commit, unless all that follows is main merged, generated files made again or
the sign-off's own commit (`tools/follow.py`, as for a signed tip); one corrupted or changed by hand; one by another model or a
weaker route than its files need; one told another prompt than main has; one with no run of that model on that commit among this
Mac's session records; and whatever cannot be read. A sign-off asked before the gate came to main is not held to it.

Past it: the user's own signature, and the Inbox's override with a written reason (`REVIEW_OVERRIDE='...'`), kept in the request
and in `verdicts.jsonl`, for that commit alone. The Inbox tells the user of each.

`make ask` puts the review into the request, and refuses to ask where one is needed and missing (`INCOMPLETE='why'` as for the rest).

A re-review reads what is new since the last one, main's changes left out, with that one's findings to be settled; five at most on
one whole review.

## Tests

`review_gate.py --self-test` (ctest `review_gate_self_test`), a repository, an inbox and sessions' records of its own: each refusal
above through both locks, the override, the user's signature and the user's file. With the signing lock, the train's, the land's or
the stale check taken out, it fails.

## Trials

Two stages in flight on 2026-12-26, their records kept apart and binding nobody:

| Stage | Route | Took | Cost (API prices) | Said |
| --- | --- | --- | --- | --- |
| 1585, Flow (Sonnet): puzzle 55a, data and a test | full, claude-opus-5-5 | 2.8 min | $1.13 | pass; 1 major, 3 minor: a test that checks nothing over an open question, a TDD not filled in, a beaker too small. Flow: all four real |
| 1577, Speed: the equilibrium's secant | science, claude-fable-5-2 | 3.2 min | $1.55 | pass; 4 major, 2 minor: the threshold's argument, no test of its own, the general mend put off, the long tier not run. With Speed and Chem |

The first was shown the sessions' shared memory in spite of the settings turned off. It is off now, and a review whose run was shown
a memory or a CLAUDE.md does not count (`not_fresh`). A blocking review and a re-review have run in the tests alone.

Each run's cost, tokens, time, route and prompt are in its record, and in `reviews/runs.jsonl` with the runs that gave no review.

## Left out

- It is a lock against haste and mistakes, not against a session that sets out to forge a run's record on this Mac.
- What a cheaper subagent writes inside an Opus session is known only by its commit's `Co-Authored-By`.
- Step 2 of the brief: the daily audit, the scorecard, `docs/REVIEW_LESSONS.md`.

## Stage 1601: a request that names no author

A branch asks with its own copy of `tools/inbox.py`, and one that has not merged main since 1591 writes no author. The lock took
that for an author not known, so 1597 (Screen) and 1598 (Watch), both of Opus sessions and both signed, were put out of the queue
on 2026-12-26. The author of such a request is now the session that claimed the stage's number (`tools/peers.py`), by its name in
the inbox's list, and its models are read from its own record as before. A name the list does not have is still not known: a
review, or main merged and asked again. What needs a review is unchanged.
