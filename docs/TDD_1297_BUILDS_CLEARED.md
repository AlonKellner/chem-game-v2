# TDD 1297: the build output of worktrees nobody has touched for a day is cleared

The Mac's disk (the Inbox, 2026-12-25: trace the 40 GB). Measured with `du` at 00:42 and 01:41: free space fell 17 GB in the hour, nearly all of it
build output, 2 to 4 GB for each worktree under way; the compiler cache grew 1.5 GB (44 of the 80 GB it may hold, Stage 1005). At 00:41
`tools/worktrees.py prune` had freed 45 GB, and two landed trees were left for it. It takes landed trees only: 45 trees not landed and
untouched for over a day held 62 GB.

**`tools/worktrees.py clear`** clears their build output, by the Inbox's conditions of 01:50:

| Condition | How it is held |
|---|---|
| Only inside `native/build*`, only what git ignores | `git clean -X` on those folders alone (`cleared`); a folder there that cmake did not make, or a link, is left (`builds_of`) |
| Not where a process works, a lock, a name in a live session's status or a command, nor a peer's worktree | `describe`'s own judgement, as a prune's; a peer session is a process, found by its folder |
| Nothing touched in the last 24 h | `touched_at`: its HEAD's last move, any file changed and not committed, the newest of what lies in its build folders |
| A dry run; a line for each tree with what it freed | without `--yes` it only says; with it, each tree is judged again just before |
| A changed source and a tree with a live process stay | `self_test_1297`, with a real process |

The tree, its branch and its work stay. The price is that the next build in it starts afresh, mostly from the compiler cache.

**When.** Under the 50 GB rule (`docs/TDD_1138_DATED_BY_ITS_LAST_MOVE.md`): Watch runs `prune --yes`, then `clear --yes`, and tells the Inbox how
many and how much. Neither runs by itself.

**Tried** on the Mac at the stage's making, dry: 27 trees, 56 GB, in 20 s.

Self-test: `tools/worktrees.py --self-test`; it fails with `-X` made `-x`, with the processes not asked, with a link followed, and with the day
judged by commits alone.
