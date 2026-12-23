# TDD 937: a gate's merge that died is tried again, and never called a conflict

Tooling only: no behaviour of the lab, no limit and no record moves.

A branch's gate runs on the branch merged with main (Stage 372). `actions/merge-main` called every `git merge` that failed a
conflict, and gated the branch alone. Watch found three gates (2026-12-23: runs 51264885851, 51277318740, 51259357341) whose
merge had died on a fetch: `upload-pack: not our ref <blob>`, then no `MERGE_HEAD` to abort.

**The cause.** The runner's checkout is a partial clone (`--filter=blob:none`): git fetches the files it lacks when it needs
them. The blob GitHub did not know was `lab.hpp` as the merge itself had just written it, in neither parent and in no commit;
git listed it with the files to fetch, and one unknown name fails the whole fetch. A second `git merge` finds it on the disk.

| Phase | What | Test |
|---|---|---|
| 1 | a merge that stops with no `MERGE_HEAD` is tried again, three times at most; a conflict is said at once, as before | the action's own text on a runner, below |
| 2 | one that never gets through is said to be a fetch that failed, not a conflict; the branch is gated alone, as before | (not met) |

**On runners** (git 2.56.1; runs 51284189981, 51284195239, 51284200826), three pairs of commits each: 839's merge died at its
first try in all three and met its real conflict at the second; 773's merged cleanly at once, though it had died in its gate;
800's met its real conflict at once. A merge that dies and then merges cleanly was not met there. This Mac's git (2.54) does
not die on any of them.

Its own gate passed (run 51284559871).
