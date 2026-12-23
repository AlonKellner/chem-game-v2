# Stage 1000: `make records` times only what the stage can move

The inbox, 2026-12-23 (the user: "increasing the effective efficiency is always the top priority"): landing is the
bottleneck, and the Mac most of all. Measured from `slots/history.jsonl`, 2026-12-23 00:00 to 17:50 UTC: 3009 runs, 143.6
slot-hours of about 178 (81 % busy), 43 h waited, 429 refused. `times-record`: 17 runs, 11.2 slot-hours (7.8 % of the
Mac), a median of 456 s each on 6 slots, every one `LOCAL=only` from `make records`, and over all 101 experiments.

Since Stage 936 a time is the run's own: the screen's seconds by nominal frames, the reading by the tutorial's text. It
is the same on any machine, and a stage moves only the times its change reaches.

## What

- `tools/records_scope.py times`: the experiments whose times the branch's change (from its merge base with main) can
  move:
  - **every one** where the screen's person run or the catalogue changed (`native/game/src/ui*`, `lab/ui*`, `verify.cpp`
    and `.hpp`, `times.cpp` and `.hpp`, `hosts/headless/verify.cpp`, `data/experiments.json`);
  - else **its own**: those whose digests moved (`own_ids`), and those whose tutorial file changed;
  - else none: nothing timed.
- `make times-record ID=a,b`: those alone (`records_fan.py times --ids`, there since Stage 878; the rest of
  `data/times.json` kept as it is).
- `make records` passes that scope, skips the run where it is empty, and runs all where it says `all`.

## The guard (the inbox's)

What the scope misses is still held, by every land: `verify_golden.ID` (and `.person`) run `--times-check
data/times.json` for every experiment in the train's full gate and in main's verification. A time moved outside the
scope fails the train, naming its branch, before main has it. Nothing new was needed for this.

## The gain

About 10 slot-hours a day on the Mac, and about 7 minutes off each `make records` that moves a few experiments. No
limit and no test changes; the time of every experiment is held as before.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `records_scope.py times` (self-test), Makefile `ID=` and the chain | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
