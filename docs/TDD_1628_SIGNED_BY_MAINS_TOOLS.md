# Stage 1628: a sign-off is signed by main's tools

Tooling only. The Inbox, 2026-12-27: "inbox-decide runs main's own tools, as make review does since 1621, so a stale worktree can never
sign."

The inbox's worktree stood on main as of 01:25 that morning while 1619, 1620, 1621 and 1627 landed: its signatures asked none of what
they had added, and nothing said so. The train, on main's tools, held the review's rules alone.

- **`make inbox-decide` looks at its own tools first** (`on_mains_tools`): main is fetched, and `tools/` as it stands in the worktree is
  compared with main's. A clean, detached checkout of an older main, as the inbox's is, is moved to main, and the command starts again
  there.
- **From any other tree nothing is signed**, provisionally neither: one with changes of its own, on a branch, or on a commit that is
  not main's. It is not moved; the reason and the line that mends it are printed. A rejection or an answer is still taken.
- The user's own verdict (`make inbox-user`) is not held to it.

`make review` unpacks main's tools aside (Stage 1621). Here the worktree is moved instead: a signature starts the land's queueing in the
background from the folder it runs in, which a folder made for one command would take away.

Where GitHub does not answer, the main last fetched is what counts.

Test: `inbox.py --self-test`: an older worktree is moved and main's tool gets the same words; a branch, a tree with changes and a commit
that is not main's stay as they are and sign nothing.
