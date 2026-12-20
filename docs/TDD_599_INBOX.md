# TDD 599: the inbox (Stage 599)

The user's request (2026-12-19), after the dev cycle's pain points were measured: "let's add an inbox session ... it
should go through the sign-off requests, judge them independently and decide whether to bring it to my attention ...
or whether to automatically sign-off, or even automatically reject ... It should also try to learn which things I
care about." T-DEV. **In short:** no behaviour of the lab changes, and no record does. A stage's session asks the
inbox for its sign-off and waits for the verdict; the inbox session signs off, rejects, or brings it to the user.

## 1. What was found

- **The user routes some eight sessions by hand.** Of about 160 of their messages in five days (12-14..19), roughly
  two thirds were "What's the current status?", "Signed off, land it" or "Proceed". 25 questions to the user held their
  sessions about 15 minutes each (6.2 h in four days); the longest waits were overnight.
- Every stage stops for a sign-off, those with nothing to look at too (tooling, refactors, speed with every digest
  kept): those were signed without a look.

## 2. The design

- **A request** (`tools/inbox.py ask`, `make ask SUMMARY='...' [LOOK=] [QUESTION=] [EVIDENCE=]`): the session's
  summary, what to look at, and what the inbox reads of the worktree by git alone: its branch and head, its commits,
  what it changed against main, the CHANGELOG lines it adds, its TDDs, the records and the pictures' records it moved,
  the approvals listed by it (Stage 597), uncommitted changes. One open request a branch: asking again replaces it.
- **The verdict** (`make ask-wait`, in the background): exit 0 signed (then the sign-off commit, `Stage N: signed off
  by the inbox, on the user's behalf (DATE; inbox request R)`, and `make land`), 1 rejected (its why: fixed and asked
  again), 3 still open past `MOST_H` (24 h). Every make in the worktree says the verdict (`_inbox_banner`).
- **The inbox session** (a session of its own, its prompt given to the user): `make inbox` (open requests), `make
  inbox-show ID=`, `make inbox-decide ID= VERDICT=signed|rejected|escalated WHY='...'` (a verdict always says why),
  `make inbox-filtered` (what it brought to the user), `make inbox-user ID= VERDICT=signed|rejected|note NOTE=` (the
  user's own verdict or note, kept), `make inbox-verdicts`.
- **What it learns from:** `verdicts.jsonl` (every verdict, the inbox's and the user's) and `taste.md` (the inbox
  session's notes on what the user cares about: seeded from the user's history, kept by the inbox session after
  each of the user's verdicts and overrulings). Kept on this Mac: `~/Library/Caches/chem-game-v2/inbox/`.
- **The rule** (CLAUDE.md "Stage Workflow" 6 and its last line): a stage's sign-off is asked of the inbox, and is the
  user's or the inbox's on the user's behalf. A question that is not a sign-off is still asked in the session.

## 3. What was checked

- `tools/inbox.py --self-test` (ctest `inbox_self_test`), on a repository of its own: a request's context (stage,
  branch, the CHANGELOG lines added, a record moved); asked again, the same request; a verdict without why refused;
  brought to the user, `wait` says so and goes on waiting; the user's verdict ends it (exit 0); a rejection (exit 1);
  a final verdict not changed by the inbox; every verdict in verdicts.jsonl, by whom.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 599.1 | `tools/inbox.py`: requests, verdicts, the user's kept, the banner; make targets | done |
| 599.2 | CLAUDE.md, WORKFLOW.md: the sign-off asked of the inbox | done |
| 599.3 | taste.md seeded from the user's history; the inbox session's charter, `docs/INBOX_SESSION.md` | done |

## 5. Open

- 599.4 (after the land): the share of requests the inbox signs, rejects and brings, and the user's overrulings, over
  a week (`make inbox-verdicts`).
- 599.5: sessions on older tooling ask in their sessions until they merge main.
