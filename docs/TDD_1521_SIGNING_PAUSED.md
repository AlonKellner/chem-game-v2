# TDD Stage 1521: the signing by rule, paused for all

Tooling; Watch; the Inbox's gap, 2026-12-25 23:50 UTC.

## What was wrong

A routine tooling ask is signed by rule and queued at once (Stage 1020), and lands alone within minutes. That night Stage
1504 had to land before 01:00, and each tooling land that changed `native/CMakeLists.txt` made its train start again. The
Inbox could hold its own signatures; the rule's had no stop but `AUTO_SIGN=0` in the asking session's environment, so
every session had to be told.

## What changes

`inbox/sign_pause.json`: until its time, `auto_sign.consider` answers "hand" with the reason, and logs it.

- `make sign-pause MINUTES=60 WHY='...'`; `make sign-pause OFF=1`; `make sign-pause` says whether one holds.
- 180 minutes at most, so a forgotten one ends by itself.
- A file that can't be read holds (the hand is the safe side) and says how to remove it.
- It reaches every session: a branch whose `auto_sign.py` isn't main's own signs nothing by rule already (`rules_live`).
- It stops signatures, not lands: what is signed and queued goes on.

## Tests

`auto_sign.py --self-test`: held, over at its time, capped, ended by hand, unreadable, refused without a reason.
