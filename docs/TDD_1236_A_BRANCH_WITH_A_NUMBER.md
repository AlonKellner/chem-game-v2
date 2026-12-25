# TDD 1236: a sign-off is asked from a branch with a stage number

On 2026-12-24 Stage 1191, the mend of main's one failure, was asked from the branch `stage-recfix`. The number of a stage is read
from its branch's name, by the request (`tools/inbox.py`), the sign-off's commit, `tools/land.py` and the train. So request 1175 was
"Stage None"'s, its commit "Stage None: signed off by the inbox", and it was queued to be merged as "Merge Stage None", which has no
CHANGELOG entry and which nothing that counts lands or traces a failure to its stage would read. It was seen before it boarded.

`make ask` refuses such a branch, and `make land` does, each with the way on: rename it, push, ask. A question (`KIND=question`)
is asked from any branch, as before.

Self-test: `tools/inbox.py --self-test` (`unnumbered`).
