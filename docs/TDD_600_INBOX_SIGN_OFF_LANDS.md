# TDD 600: the inbox's sign-off lands (Stage 600, fix forward of Stage 599)

**In short:** `make land` takes the inbox's sign-off. Before this, it refused every stage the inbox signed. No behaviour
of the lab changes, and no record does.

## 1. What was found

Smell's session reported this on stage-593, the first stage the inbox signed (request 1, 2026-12-19):
- the session committed `Stage 593: signed off by the inbox, on the user's behalf (2026-12-19; inbox request 1)`, as
  Stage 599 prescribes;
- `make land` then refused it: "no sign-off on the branch".
`tools/land.py` looked for `Stage N: signed off by the user` alone. Stage 599's self-test covered the inbox and the wait,
but not the land.

## 2. The fix

- `land.signed_off(n, branch, subjects)` takes either:
  - the user's sign-off; or
  - the inbox's, if `inbox.not_signed(R, n, branch)` finds request R in the inbox, **signed**, for that stage and
    branch.
- A session cannot sign itself off by writing the title: the title must name a request the inbox signed for that stage
  and branch.

## 3. What was checked

- `land.py self-test` (`self_test_600`). It takes the user's and the inbox's sign-offs, and refuses:
  - a branch with no sign-off;
  - another stage's request;
  - a rejected request;
  - a request the inbox does not hold.
  On the old rule, the inbox's sign-off fails.
- `inbox.py --self-test`: `not_signed` on signed, rejected and unknown requests.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 600.1 | `land.signed_off`, `inbox.not_signed`, self-tests | done |
