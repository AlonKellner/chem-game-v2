# Stage 1397: fewer GitHub requests a gate

Tooling; no behaviour, no record moves. After 2026-12-25 14:05 UTC, when GitHub refused the runners' token for some five
minutes and six gates failed (Stage 1394 makes a refusal harmless; this one makes it rarer).

## Measured

GitHub answers the runners' token 1,000 requests an hour for the whole repository (its documentation, "Rate limits for
the REST API"). 41 runs started from 13:11 to 14:06. API requests of one command, counted on the Mac against GitHub
(`GH_DEBUG=api`), 2026-12-25 14:20 to 14:35:

| Command | Before | After |
|---|---|---|
| `ci.py train-states` (a train of 8; its build and its verdict) | 74 | 33 |
| `ci.py branch-states` (a branch's gate; its build and its verdict) | 29 | 14 |
| `ci.py shards` (a branch's plan while a train runs: one a run under way) | 23 | 23 |
| `split_build.py due` (each of a train's three compile jobs) | 13 | 13 |
| `commit_gate.py decide` | 5 | 5 |

Not counted: the remote runs, the build's wait for its compile jobs (a question every 8 s), the total of an hour.

## The change

`newest_runs`: one page of a workflow's 100 newest runs. `trains_ran` takes from it the newest runs of the train refs that
passed or were cancelled; before, each of the refs was asked twice, by status. A stage's own gates are read from
`stage.yml`'s page. What a page does not hold (too few train runs, a stage not on it) or a page not had is asked as before.
One difference: a stage's old pre-land run (`land/stage-N`) past the 100 newest is no longer looked for.
`CI_ONE_PAGE=0`: as before.

What is left is mostly the states themselves: 27 of the 33 are the artifacts' lists and downloads.

## A refusal and the scheduled runs

Two scheduled runs still failed on a refused request in their first step (left open by Stage 1394): the walk (`smooth.yml`)
now goes on, not knowing whether this commit was walked, and the impact map (`impact.yml`) takes main's commit from the
run itself, one request fewer.

## Test

`self_test_1397_scheduled`: the first step of `platforms`, `samples`, `smooth` and `impact`, as written in the workflows, under a `gh`
that refuses: each ends well with go=true and only name=value lines.


`self_test_1397`: over 200 drawn pages, the page gives the runs the separate questions gave, or None; a refusal, or an
empty answer, falls back; `train_states` over three stages, one not on the page, asks 5 questions. On GitHub, both ways
found the same states for the train and for the branch.
