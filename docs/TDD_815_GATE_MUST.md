# TDD 815: the commit tier runs what its train names

Tooling only: no behaviour of the lab and no record moves. On Stage 787 (the tier) and 814 (the train writes the line).

## Why (2026-12-22)

Stage 670 changed alum's golden points and not its pace, and landed on a commit gate, whose limits left alum's entries out:
main's full gates failed on them until Stage 810. A train at the commit tier would have let it through alike.

| Phase | What | Test |
|---|---|---|
| 1 | `gate_cache.must_of`: the message's `Gate-Must: REGEX`; one not understood leaves nothing out | `tools/test_gate_cache.py` |
| 2 | `select`: an entry it names, or that sets up a fixture one of them needs, is over no limit; passed at its key, it is not run again | `tools/test_gate_cache.py` |
| 3 | preland.yml gives gate.yml the merge's message, as data (an environment variable, never a command's text) | `tools/ci.py --self-test` (the workflows parse) |
| 4 | `ci.workflow_faults`: a workflow that parses and that GitHub would refuse (this stage's own first try) fails the self-test | `tools/ci.py --self-test` |

A branch's own commit gate has no such line: a stage that lands alone on it is Stage 811's (a changed record goes by a train).
