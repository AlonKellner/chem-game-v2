# TDD 453: `make claim` takes the number of the caller's own stage branch (Stage 453)

The user, 2026-12-14: "Yes, go ahead with the claim fix".

T-DEV. **In short:** no behaviour of the lab changes. A session that makes its `stage-N` worktree before it claims N
can still claim N from inside it. Before, the number's own branch held it, and `make claim` refused it.

## 1. What was found

- Stage 448's registry counts a number as taken where a branch `stage-N` or a worktree `stage-N` exists. After Stage
  451's work, made in that order (a branch first), `make claim N=451` answered "Stage 451 is taken: branch stage-451".
  The branch was the caller's own.

## 2. The design

- **`own_stage(cwd)`**: the stage number of the worktree make runs in, from its branch `stage-N`, else from its
  directory's name.
- **In a `stage-N` worktree, `make claim`** (no `N=`) claims N, and `N=` naming N claims it.
  - What only the caller's own `stage-N` branch (local or origin's) and worktree hold does not count.
  - Anything else that holds N still refuses it: another session's claim, main's history, a TDD on main.
  - A number asked that is not the worktree's own is judged as before.
- **One's own claim again** (the same `who`, or the same directory) stands, and nothing is written twice.
- **The answer** says "claimed for this worktree's branch" where it is the worktree's own number. A refusal names
  the number, also where no `N=` was given.

## 3. What was measured

- **In this worktree** (branch `stage-453`, made after its claim), with a scratch registry:
  - `make claim`: "Stage 453 claimed for this worktree's branch"; again, the same, with one claim kept;
  - `N=452`: "taken: branch stage-452" (another session's).
- **With the real registry**, where 453 was claimed by Dev from another worktree:
  - `--who Dev`: it stands;
  - any other caller: "taken: claimed by Dev".

## 4. Tests

- **`peers_self_test`:**
  - the worktree's own number claimed, with no N given and with it asked, its origin branch included;
  - one's own claim again kept once;
  - refused where another's claim or main's history holds it, or where it is another branch's number.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 453.1 | `own_stage`, `own_held`; a claim again kept; the answers | built |
| 453.2 | The user's look | signed off (2026-12-14) |
