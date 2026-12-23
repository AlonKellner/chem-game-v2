# TDD 861: the slots self-test apart from the recheck's SLOTS_FIRST

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 00:22)

A direct land's recheck (Stage 795) runs the branch's scripts with SLOTS_FIRST=1, and slots_self_test's runs inherited it. Its free_cores test then took what was free, where a test waits for its whole width: `ask("test", 1)[0] == 75` failed.

Five rechecks failed on it on 2026-12-22 and 23 (421aa691c, b9775b13e, 279748cf5, 968155c8b, 28692501e), each said as "failed here on main". At 00:21 that held Dev's 856 off its direct land.

Reproduced: `SLOTS_FIRST=1 python3 tools/slots.py --self-test` fails, and passes after the fix.

| Phase | What | Test |
|---|---|---|
| 1 | slots.py's self_test drops the caller's SLOTS_FIRST and SLOTS_WAIT_MOST_S first | slots_self_test under SLOTS_FIRST=1 SLOTS_WAIT_MOST_S=60 |
