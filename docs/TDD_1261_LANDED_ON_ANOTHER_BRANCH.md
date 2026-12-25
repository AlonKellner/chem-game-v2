# TDD 1261: no alarm for a branch whose stage has landed since

A branch out of the queue for hours raises an alarm at the inbox (`out_alarms` in `tools/alarms.py`). It went by the branch's own state alone.
Stage 914 was stopped as `stage-914` on 2026-12-23 17:09, made again as `stage-914-alone`, and landed at 00:00 (47e3516f3); the old
branch stayed "stopped", and the inbox was told of it, "27.2 h out of the queue" (its request 1225).

A branch is not told of when main holds a "Merge Stage N" of its stage made after the branch was left out. One left out after its
stage's land, more work on it that failed, is told as before. The errors ledger knew this already (it reads the lands' news).

Self-test: `tools/alarms.py --self-test`: landed since; landed before; another stage's land; none.
