# Stage 1031: the census's and pass_times' plays are silent

The user, through the inbox (2026-12-23): Speed's frame-time census (`tools/census.py`) ran hidden Godot plays under
`slots.py gpu`, and their sound reached the speakers at full volume. "An automated run with no player must not reach the
speakers, just as hidden windows don't pop up."

## What

- `tools/pass_times.py` `command_of`: every Godot it starts (and so every one `tools/census.py` starts, through it) is
  given `--audio-driver Dummy`, Godot's silent driver. The mixer still runs; nothing is sent to a device.
- Its self-test holds the flag in the command.
- Dev makes the same the default in `slots.py gpu` for every other GPU run.

A run that needs real audio output for a measurement asks the inbox first.

## Beside it: four pace rows' `owed` taken out (Watch)

The daily hold of 17:24 on main (9f996eba0) said ammine, iodine_clock, activity_series and crystal_violet are "no longer
dearer than their record: make pace-work ONLY=... takes its `owed` out". `make pace-work ONLY="ammine iodine_clock
activity_series crystal_violet"` (on main 33f545248, the Mac's counts) took their `owed` lines ("since Stage 591; Wall
owes the fix") out: 4 ceilings looked at, none refused, none raised. Until then a stage could make them dearer again up to
the old allowance unseen. No reading moves.

## Phases

| Phase | What | Status |
|---|---|---|
| 1031.1 | `--audio-driver Dummy` on every play pass_times starts; self-test | Done |
| 1031.2 | ammine's, iodine_clock's, activity_series' and crystal_violet's `owed` out (`make pace-work`) | Done |
| 1031.3 | Sign-off | Open |
