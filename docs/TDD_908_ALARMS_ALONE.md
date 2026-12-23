# TDD 908: the alarms' self-test reads no real state

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 05:24)

Stage 906's train failed on `alarms_self_test`, which 906 does not touch. Stage 678 made `alarms.gather` read the daily pace hold's
state (`tools/pace_daily.py`, its own folder); the self-test gave a folder of its own to the rest alone. While battery's real
alarm stood on this Mac (since 05:27), the test found five alarms where it wants four: every tooling land checked here would have
failed until battery was mended.

The same alarm (request 555) named six lands of the 32 since the hold last passed, and did not say there were more. The Inbox
took the six for all.

| Phase | What | Test |
|---|---|---|
| 1 | the self-test gives `pace_daily` its folder too | `alarms_self_test`, with battery's alarm standing here: failed before, passes |
| 2 | an alarm of more than six lands says how many it leaves out | `pace_daily.py --self-test`: eight lands, "or 2 more" |
