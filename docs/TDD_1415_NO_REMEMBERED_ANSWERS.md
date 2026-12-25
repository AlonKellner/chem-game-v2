# TDD 1415: no remembered answers in the train's merges

Tooling only: `tools/train.py`. No behaviour of the game, no record and no limit changes.

A stage's merge that meets the train in `GAME_SPEC.md`'s Version line alone is settled to the train's line (Stage 492). On
2026-12-25 at 16:45:06 stage-1173 was settled so; at 16:46:31, the train made again on the same main, it was "left out of the
train being made (conflict): GAME_SPEC.md".

**Why**: git keeps the answers to conflicts (`rerere`) wherever the directory `.git/rr-cache` is, and here it has been since
2026-12-08. The first settling was remembered. The second time git wrote that answer into the file and left it unmerged
("Resolved 'GAME_SPEC.md' using previous resolution"): no hunk was there to settle, so `versions_settled` said no. Seen by
making the merge by hand on main b0aba86c9.

**What it cost**: `train.log` has seven stages left out by `GAME_SPEC.md` alone, two on 12-24 and five on 12-25. Not each was
looked at; 1173 was, and what is left out rides the next train on a main that has moved, some 40 minutes later, or its owner
merges main for nothing.

**The change**: the merge of a stage into the train is made with `rerere.enabled=false` (`MERGE`). The repository's setting is
left as it is for the sessions' own merges.

**Test**: `self_test_492` keeps an `rr-cache` in its repository and makes the same merge three times. With git's own setting
it fails at the second.
