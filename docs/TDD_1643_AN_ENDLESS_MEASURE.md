# Stage 1643: an endless measuring loses no other's

Tooling only. On 2026-12-27 main's shares follow-up (Stage 416) ran twice (runs 52065236954 and 52084927271) for copper_cycle, separate and
yield. The last two were done in 4 minutes. copper_cycle's ran into the job's three hours, the run was cancelled, nothing was brought back
for any of the three, and the only word of it was a line in `land/shares_follow.log`. After two tries an experiment is not tried again.

Where it was: sampled on a Mac, `chem_tool shares copper_cycle` was in `Pupil::watch`: a tutorial step waiting for what a knob put off had
stopped from happening. The lab itself steps as it should; no player meets it. The budget (1200 s of CPU) counts runs by the whole run's
time, and such a run costs many times that before its wait is given up.

- `record_command()`: 45 minutes an experiment at most. One that fails or is ended leaves no file: it began from a copy of
  `data/shares.json`, whose old entry would have been merged as its new one.
- `follow()` says what it did not measure to the error ledger (`tell`).

**(Stage 1660: this was wrong. Every run ends; a search played some 32 runs of four minutes each for nothing: `docs/TDD_1660_THE_FIRST_THAT_PLAYS.md`.)**
**Not mended here**: copper_cycle's own measuring still does not end within its budget. That is `native/game/src/shares.cpp`'s: a run given up
past some times the whole run's CPU, as "does not play". Until then its shares stay pending, as the list says.

Test: `shares.py --self-test`, `self_test_1643()`.
