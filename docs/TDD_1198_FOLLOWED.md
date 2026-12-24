# TDD 1198: the queue follows its owner past the signed commit

A signed branch is queued at the commit that was signed. Its owner often pushes past it: main merged for a gate or a pace hold,
records made again on the merged build. The queue kept the older tip. On 2026-12-24 that cost 1177's train a full gate it could
not pass (it rode without its sessions' commit, 1151 and 1188 with it), and 1174's gate could not be asked at all.

**What may be followed** (the inbox's answer to request 1122, on the user's behalf): the signed tip is an ancestor of the new one,
and every commit past it is either

- a merge of main: its second parent is on main, and its tree is the one git and this repository's merge drivers make of the two
  parents again, but for generated files. A hand in it is another tree;
- or a remake of generated files alone: `bench/verify`, `bench/sessions` (the records, not the scripts), `data/CREDITS.md`, the
  shader's budgets, GAME_SPEC §20.

Judged by the files of each commit, never by its message nor by their sum. A schema, a test, code or data is not followed: it is
asked again (a schema is a golden, a mended test can change what is measured). `data/pace.json`, `data/times.json` and
`data/shares.json` are not in the inbox's list and are not followed. What cannot be told is not followed.

**How.** `tools/follow.py` judges, in a scratch git directory over the same objects: the merge drivers leave marks in the git
directory they run in, and those of a trial must not reach the conductor's. `tools/train.py` moves the queue's entry in two places:

- where a branch's gate cannot be asked because origin has moved on (Stage 1116's place, till now for empty commits alone);
- before a branch boards, there only where files were made again. Main merged alone is what the train does anyway; to follow it
  would ask a passed gate afresh.

Each follow names its commits in the train's log, in the branch's state (`make land-status`) and in the history of its inbox
request. A refusal is said once, with its file. The new tip's own gate and the train's full gate run as for any tip.
`LAND_FOLLOW=0`: as before.

**Checked**: `follow.py --self-test` (an empty commit, records, §20; code, a schema, a session's script, §1; a change and its undoing;
main merged, with a hand in it, another stage merged; a branch made anew), `self_test_1198` (the queue moved, told, once; one riding
not touched; off). On the day's own commits: 1177's sessions and 1174's merge are followed; 1177's earlier merge, which also moved
rows of `data/species.json` by hand (their order is the species' own), is refused.
