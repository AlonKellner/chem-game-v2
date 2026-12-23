# TDD 920: a landed branch's own gates cancelled by the conductor at its land

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-23; the Inbox's A on q572, split with Gate)

At 06:14 the runners' wait p90 was 5.4 min (0.3 at 01:38), with 16 jobs queued. stage-906's own gate was still running a minute after its land at 06:13.

Gate's Stage 857 cancels landed branches' gates from main.yml's `spent` job, but that job waits for a runner first. Gate asked that the conductor call the same thing (`ci.py cancel-landed SHA`) right after its push; 857 stays the net.

| Phase | What | Test |
|---|---|---|
| 1 | settle: after a land's push, gates_cancelled(tip) calls ci.cancel_landed(tip) on a thread of its own, so the conductor waits for nothing. An error there is logged, never raised. LAND_CANCEL_LANDED=0: 857's job alone. | train self_test_920 |

Not done (Gate's other point): one push for several lanes ready together. Four lands between 06:08 and 06:14 started four main.yml runs, all but the newest replaced (about 69 runner-minutes cancelled over 4 h). It's left until measured worth it.
