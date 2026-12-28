# Stage 1697: a new test is run on main without its stage

Tooling. The review audit of 2026-12-28 (inbox request 1857, order B): 8 of some 25 first reviews that blocked named a test that
cannot fail, or that passes with the mend taken out. A machine can see part of that, and before a review is paid for.

## What it does

`make fail-first`, in the background beside the gate (`tools/fail_first.py`):

1. The branch is merged with main (`git merge-tree`, no worktree touched). A test case is the stage's where main has none of its name in
   that file, or another text (comments and white space aside).
2. A commit of main's tree with the stage's changed files under `native/tests/` alone goes to the runners. Nothing is built on this Mac.
3. There each case runs alone, sampled as the gates sample, 600 s at most each. It ends as `failed`, `passed`, `not compiled`, `too long`
   or `not run` (that one alone is asked again).
4. A case that does not compile is taken out by the lines the compiler names, and the others of its file run. An error outside every
   case takes the whole file out. A build that died of anything else is an error of the run, not an answer about a test.
5. The answers are kept by the case's own text (`inbox/fail_first/`): only what changed since is run again.

`make review` and `make ask` want an answer for each case. One that passes on main is mended, or has a line of its own in the TDD:
`passes on base: <the case's whole name>: <the reason>`. `not compiled` (the test uses what the stage adds) and
`too long` stand in nobody's way. The reviewer is told each outcome as a fact, those two apart from `failed`, since nothing was seen to fail. `WITHOUT_GATE='why'` goes
past it for a review, `INCOMPLETE='why'` for an ask, as for a gate.

## What it does not see

- A helper or a data file changed under a case whose own text is the same: the case is not run again.
- That a failing case fails for the right reason. The first line that failed is kept beside the answer.
- A stage that stands on another not landed yet: its cases run without that one's code too, and may fail for want of it.

## Tried on two open branches

| Branch | Cases | Failed | Passed on main | Does not compile | No answer in 600 s | Runner-minutes |
|---|---|---|---|---|---|---|
| 1669 at 9b3013f0c | 13 | 6 | 4 | 3 | 0 | 3 |
| 1689 at 725a5b134 | 8 | 4 | 1 | 2 | 1 | 13 |

Each failure's first line was read: all are checks of the stages' own subject. The five that pass are of what must stay as it was
(grains dry are tipped as before; the point under the pointer stays): each needs its line. With whole files taken out, as first
built, one of 1669's thirteen could be judged; now ten.

## Tests

`fail_first_self_test`: a comment or a helper changed is no case; the tree sent has main's code and the stage's tests; a changed
case is asked for again; the TDD's line needs the whole name and a reason; the cases an error stands in go and the rest keep their
line numbers; a build killed is not "does not compile". a case with no answer in its time is not asked again. `review_gate_self_test`: no review is spent before the answers are there.
