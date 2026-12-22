# TDD 737: escalated requests go on provisionally

Tooling and workflow only: no behaviour of the lab and no record moves. The user, 2026-12-22, on Flow's proposal A:
"Proceed with your recommendation about Flows proposals".

## Why

In the 48 hours to 2026-12-22 11:00 the inbox decided its own requests in about a minute at the median (p90 3 to 4), but
the 44 it brought to the user waited 16 minutes at the median and 323 at p90: about 64 session-hours, some 32 a day, the
largest wait left once GitHub gave 40 runners.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `inbox.py decide ID escalated --why W --provisional P` (`make inbox-decide ... PROVISIONAL=`): kept on the request and in its history; with any other verdict refused | `inbox.py --self-test` |
| 2 | `wait` (`make ask-wait`) on such a request exits 0 at once: a sign-off "signed PROVISIONALLY", its commit line `Stage N: signed off by the inbox, on the user's behalf (DATE; provisional; inbox request R)`; a question "go on PROVISIONALLY with" P. Without P it waits as before | the same: a question with none still waits |
| 3 | `not_signed` (make land's check) takes an escalated request with P; the user's rejection after makes it not signed (an unlanded branch is stopped; a landed one is fixed forward) | the same |
| 4 | CLAUDE.md step 6 and "Every question...", `docs/INBOX_SESSION.md`: what is never provisional (money; a test or limit loosened or dropped; a slower pace record; new or worse goldens or SM1 rows recorded standing; git history; releases; third-party content) | — |
