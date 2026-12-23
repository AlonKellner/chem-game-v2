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

## Phases

| Phase | What | Status |
|---|---|---|
| 1031.1 | `--audio-driver Dummy` on every play pass_times starts; self-test | Done |
| 1031.2 | Sign-off | Open |
