# Stage 1642: the shadow

Tooling only. The first audit's own idea (2026-12-27); the Inbox's yes, request 1778: "a full Opus review of the next 20 unreviewed Opus
game stages, blocking nothing, about $35. It changes no rule; only a later recommendation about required.json goes to the user."

- **Which**: main's landings from 2026-12-27 11:00 UTC on, the oldest first: a game stage by the scorecard's own word, that changes a file
  of the game, written by an Opus session, with no review. Three a call at most, none past 20 read or $35.
- **How**: the landed commit against the main it landed on, with the reviewer's own instructions, by the `full` route (Opus, high) whatever
  its files: it asks what a review of these stages would find, not what Fable would.
- **It blocks nothing.** Its records are in `reviews/shadow.jsonl`; the review gate reads `reviews/<sha>.json`, and `runs.jsonl` is not added to.
  It reads after the land rather than before the ask, so no stage waits for it.
- **What it finds is acted on**: a blocker is a row in the error ledger, Watch's until it is read in the code, so no session is sent a
  finding nobody checked. The day's audit is given each to judge (confirmed, refuted, petty), and says how far the shadow is.
- **Its end**: 6 or more stages with a confirmed blocker, and the audit recommends their review to the user; 2 or fewer, it is dropped.

**The user's word shown to it (Stage 1656; the Inbox, 2026-12-27)**: ten of the thirteen blockers on Stage 890 were false, most of them checks
the user had allowed, which the reviewer could not see. It is given the stage's last signed ask and the answered questions that the stage
asked, or that its ask or TDDs cite, each with who answered. It judges as before and lists what it finds; one that it says a question of
the user's allows, by number, is kept as minor (`was`, `word`) if that answer is the user's and was given to it. The Inbox's own
answers allow nothing. The row's `words` are the user's answers it was given. The review gate's own message is not changed. The end rule
counts stages, not blockers.

Also (the Inbox, request 1780): the scorecard names each review made before a gate had passed, and the reason given (`WITHOUT_GATE`).

Run by `make review-shadow`, hourly from the Inbox's wake.sh, in the background; `SHOW=1` prints the findings.

Test: `review_shadow.py --self-test` (the audit's bench, `shadowed()`).
