# TDD 292: a landed worktree is its branch, files and all (Stage 292)

Found while cleaning the worktrees up at the user's request (2026-12-07), after Stages 283 to 286. The user approved
the stage: "Yes, claim 292 and fix the land bug".

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What was found

- **A landed worktree's files lag its branch.** Since Stage 276, the train lands a branch at its merge: main merged
  into it, then its version commit. It then moved the branch's ref to that commit with `git update-ref`, which leaves
  the branch's worktree alone. The tree's files stayed at the sign-off while its branch stood past it, so `git status`
  showed main's changes as the session's own: 2 files (CHANGELOG, GAME_SPEC) where main had not moved, and 38 to 44
  in 283's and 284's, where main had. Every such tree's files were exactly its sign-off commit, so nothing was lost.
  But a session that went on in it and ran `git commit -a` would have committed the undoing of main's version lines,
  and of every change main had brought.
- **Trees left over.** The same "changes" made `tools/worktrees.py prune` call those trees "uncommitted work" and keep
  them. A pre-land's own tree (`<worktree>.land`, Stage 119) was never removed: its HEAD is a merge main never had.
  On 2026-12-07 there were 193 worktrees, 431 GB. The user asked for them to be cleaned up: 171 were removed by hand
  (381 GB), each checked again just before it went.
- **Worktrees on old tools.** In the three hours after Stage 283 landed, 12 of its 13 refusals came after a five-minute
  wait, which 283 was meant to end. Their worktrees (`stage-281`, `pass-base`) ran tools from before 283, and nothing
  told them.

## 2. The design

- **The worktree moves with its branch** (`land.advance`). The train brings each landed branch to its merge by `git
  merge --ff-only` in the branch's own worktree. The merge descends from the queued tip, so it is always a
  fast-forward.
  - **No worktree holds the branch:** the ref moves alone, as before.
  - **The branch moved on since it was queued:** nothing changes, as before.
  - **The session's own uncommitted changes are in the way:** git refuses and the branch stays at its tip (the
    remote has the landed commit). The banner's "landed" line says to commit or set the changes aside, then
    `git merge --ff-only <commit>`. Changes elsewhere in the tree stay where they are.
- **The pre-land's tree goes at the land** (`land.drop_scratch`, in the train and in `LAND_TRAIN=0`'s land). It is
  never used again; a later pre-land of another branch makes its own. It is skipped while a process works in it
  (lsof).
- **`tools/worktrees.py`** names each tree, and `prune` removes the "merged" ones:
  - **merged:** a tree on main with nothing uncommitted. Also a landed stage's tree whose files are a commit of its own
    history with nothing untracked (what a land before 292 left), and a pre-land tree whose stage landed. The land
    forgets a branch's state, so that tree's branch comes from its state if any, else from the tree it was made
    from (`stage-242` holds `stage-287`), else from its name.
  - **fresh:** made or moved in the last three hours and not a landed stage's, such as a session's new tree from main
    or a comparison's base. Not touched.
  - **elsewhere:** outside `.claude/worktrees/`, in a session's own scratch. Never touched.
  - **the train's, the verifier's, the main checkout, in use, open, uncommitted work:** not touched, as before.
- **A worktree on old shared tools is told** (`train.tools_banner`, at every make on a branch). If main has changed
  the tools every worktree shares a state with (`SHARED_TOOLS`: the slots, the land and its train, the gate queue and
  cache, the verifier, the GPU's snapshots, `worktrees.py`) and the first change is an hour old, it prints: `!! the
  shared tools on main changed since this branch's (N commits, Stages ...): merge main`. It costs one `git log`
  (about 0.06 s a make).
  - **Limit:** a worktree hears it only once its branch has this stage. Today's old ones were told by message.

## 3. Tests

- **`land_refresh`** (`tools/land.py self-test`), on a repository of its own:
  - a landed branch's tree is brought to its commit and comes out clean, and a second move says "moved on";
  - one with the session's own change in a file the land brings keeps the change and its branch;
  - a branch no tree holds moves by its ref;
  - a pre-land tree is removed, and a branch's own tree never is.
- **`worktrees_self_test`** (new), on a repository of its own, checks what each kind of tree is called:
  - merged: a landed tree left at its sign-off's files; a landed stage's pre-land tree, with its state and without
    it (branch gone);
  - uncommitted work: a landed tree with the session's own change;
  - fresh: a new tree from main; three hours on, merged;
  - open: a tree holding another stage than its name, and its pre-land tree;
  - elsewhere, the train's, in use.
- **`train_self_test`**: the tools line is said an hour after main's first change and not before, naming the stages.

## 4. Measured

- **`tools/worktrees.py list` on this machine** after the cleanup:
  - merged: the pre-land trees of the landed 268, 269, 280 and 281, and a landed `stage-172` (15 GB). Before this
    stage, the four pre-land trees were "open".
  - kept: a session's base in its scratch (elsewhere), the pre-land trees from the last hours (fresh), every open
    stage, and those in use.
- **Old branches:** `stage-171`'s branch would be told `the shared tools on main changed since this branch's (29
  commits, Stages 283, 284, 285, 286): merge main`.
- **The first land after this one is the end-to-end check**, not this stage's own. The train runs from the main
  checkout's tools, which are main's until 292 lands, so `stage-292` itself is left as before and is brought along
  by hand. After the next land, that branch's `git status` is clean and its `.land` tree is gone.

## Open

- The worktrees from before 292 are told only by message (§2).
