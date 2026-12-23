# TDD 960: a prune takes no worktree still in use

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 11:00)

The Mac's disk was at 48 GB free of 927. 113 worktrees of landed stages held about 164 GB. The Inbox allowed a prune of those with
nothing uncommitted, not fresh, and nobody in them. `tools/worktrees.py prune` was looser: it took a landed stage's tree minutes
after its land, looked only at processes' working directories, and removed on a list some minutes old. 91 trees were removed by a
stricter script instead: 48 to 182 GB free, no process ended. This stage puts that script's rules into the tool.

| Phase | What | Test (`worktrees_self_test`) |
|---|---|---|
| 1 | `fresh` (3 h) holds for a landed stage's tree too | the landed tree a minute after it moved: fresh |
| 2 | Kept: a tree that a session's latest status line, or one of the last 6 h, names; one that a running command names | said_trees: five lines and a torn one; a tree whose name only begins with it: merged |
| 3 | Kept: a tree with ignored files that no build makes ("files of its own") | a build tree: merged; notes: kept |
| 4 | Each judged again just before it is removed | by use |

Git's file watcher (`fsmonitor--daemon`), which a live session leaves in every tree it was in, does not count (the Inbox,
11:03): some 36 trees had nothing else in them. It is not ended either.
