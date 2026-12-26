# Stage 1614: a slow run of main is judged as the commit it is

Tooling (inbox requests 1728 and 1729). No game code, no data.

## 1. The false alarm

`references` holds that the list of entries whose works are not cited yet only shrinks: a key that main's list lacks is refused. It
reads main's list when it runs. Main's verification of ad435623d began at 18:13 UTC on 2026-12-26 and reached the test after 21:45
(run 51989627978). Stage 1293 had landed at 19:58 and taken three entries off the list, so the older commit was failed for them. Main
had no fault: its own runs on 3012e0e76, 0c78c71a2 and 1056d7199 pass.

Stage 1184 already warns, and does not fail, where a branch is behind main and main has cited the entry's data since. It took every
run named `main` for main's newest commit.

## 2. The change

`behind_main` (tools/references.py): a run of `main` is behind where its commit is not `origin/main`'s. What stays as it was:

- main's newest commit, and every train (`land/...`): held in full;
- an entry whose data main has not cited: refused, behind or not;
- where git cannot name either commit: held in full.

## 3. `make review-check B=stage-N` names what it judged

It judges the commit last asked about, which is what a sign-off is of, and said only "nothing in the way". On 2026-12-26 that was read
twice as a word on the branch's newer tip. It now names the request and its commit, and says so where the branch has moved on. The lock
at the sign-off, the land and the train is not changed.

## 4. Landed within another stage is landed

The alarms of a branch out of the queue, and of one signed and not queued, ask whether its tip is on main (Stage 1457). Stage 1173
landed within 1514 and then had main merged into it three times; 1574 landed within 1513, all but its empty sign-off commit. Neither
tip is on main, and both alarmed (inbox request 1729). `alarms.tips_on_main` now also counts a branch as landed where all it has past
main are merges and commits that change no file. Work done inside a merge commit alone is not seen by this. Tried on the branches of
that night: 1173 and 1574 are landed; 1345, 890, 1438, 1522 and 1584 are not.

## 5. copper_ore's pace ratio

`tools/ci/pace_arm.json` had no ratio for `copper_ore` (Stage 1548), so no behaviour stage's gate counted every short experiment's pace,
and each ask read INCOMPLETE for it. Made again by `tools/pace_arm.py ratios --write` from main's last five tips, as Stage 1598 did:
copper_ore 0.92; the largest move of another is hydrate's, by under 3 %.

## 6. Tests

`references.py --self-test`: main's newest, an older main, a train, and git silent. `review_gate.py --self-test`: the three sentences.
On ad435623d itself, as a run of `main` against main's list of today: failed before, passes with the warning after.
`alarms.py --self-test`: a sign-off alone and a merge alone past main, and work under an empty commit.
