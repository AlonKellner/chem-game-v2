# TDD 1264: no alarm for a branch renamed to one that is queued

A branch out of the queue for hours raises an alarm at the inbox (`out_alarms` in `tools/alarms.py`). `stage-recfix` was taken out on
2026-12-24 as "renamed stage-1191; queued again by its land", and `stage-1191` was queued. The old name still raised "out 3.1 h".

A branch whose reason for leaving says "renamed stage-N" raises none while stage-N is queued, or once it has landed since. Where stage-N
is neither, the old branch is told as before: a rename that was never queued again is lost work. If stage-N is itself left out, it has
its own state and its own alarm.

Self-test: `tools/alarms.py --self-test`: queued, landed since, never queued, another branch queued whose name begins the same, landed before.
