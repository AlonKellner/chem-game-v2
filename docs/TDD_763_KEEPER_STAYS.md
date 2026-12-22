# TDD 763: the remote runs' keeper stays up, on main's code

Tooling only: no behaviour of the lab and no record moves.

## Why

The keeper pushes the remote runs held on this Mac. It ended when nothing was held, and the next held run started one
from the worktree that held it, with that worktree's tools. On 12-22 the keeper came from a worktree older than Stage 729:
it kept runs 3 hours, to six jobs beside a train (twenty runners' rules on forty). Stage 755 has a keeper go on with
main's code when that differs, but an older keeper has no such rule, and 88 worktrees run older tools.

| Phase | What | Test |
|---|---|---|
| 1 | `keep` stays up when nothing is held: a look a minute, nothing asked of GitHub. `alive` (every make's banner, Stage 682) starts one where none runs, held or not. While main's keeper holds the lock, an older worktree's `alive` finds it and starts none. `REMOTE_KEEPER_STAY=0` keeps the old behaviour. On a runner (`GITHUB_ACTIONS`) or with `CHEM_NO_KEEPER`, nothing is started | `remote_hold --self-test`, `remote --self-test`, `train --self-test` start no keeper |
