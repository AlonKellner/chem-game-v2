# TDD 1116: a queued tip whose branch moved on by its empty sign-off commit alone is asked and carried at that commit

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 04:33)

The inbox's sign-off queues a stage at the commit it asked about (land.py queue-signed). The owner's ask-wait COMMIT=1 then pushes the sign-off on top, as an empty commit. The conductor asked the stage's own gate on the queued commit and heard "origin/stage-N is at X, not Y: push it, then ask". It logged that 713 times tonight (1027, 1070, 1098, 1111 and others). Each stage was held until its owner's land got through some ten pace-holds on the Mac.

| Phase | What | Test |
|---|---|---|
| 1 | train signed_on: where commit_gate.ask says the branch is at X, not the queued Y, and X holds Y with Y's very tree (the sign-off alone, or any empty commits), the queue's entry moves to X and the gate is asked there, which is what the owner's land would have queued. A head that changes any file is left as before. LAND_SIGNED_ON=0: as before. | train self_test_1116 |
