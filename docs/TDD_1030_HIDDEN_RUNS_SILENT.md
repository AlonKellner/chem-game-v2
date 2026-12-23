# Stage 1030: a Godot run with no player plays no sound

The user, 2026-12-23, through the inbox (urgent): Speed's frame-time census (`census.py`, then `pass_times.py`, then
`tools/slots.py gpu`, then Godot) played its audio aloud on the user's machine. A run with no player must not reach the
speakers, just as its window does not come up on the screen (Stage 516).

## What

`tools/quiet_godot.py`'s `godot` is the one every run under `tools/slots.py gpu` finds first on its PATH (and in
`GODOT_BIN`). Since Stage 516 it hides the window; it now also starts the real Godot with `--audio-driver Dummy`, put
first so that a driver the command asks for itself still wins.

- `GPU_AUDIO=1`: the run's sound on the speakers, as before.
- `GPU_WINDOW=1` (a run shown to be watched): window and sound as before.
- `--headless` runs are as they were: Godot's headless mode is silent already (the GUT tests, the imports, the
  headless halves of the plays).
- `make run` and `make prism` (the user's own play) are not GPU runs and keep their sound.
- Where the quiet `godot` cannot be built (off macOS, no compiler) it says so, and the run is as it was before, window
  and sound both.

The shim's text changed, so it is built again once (its key is a hash of its text).

## Self-test

`quiet_godot.py --self-test`: the probe (an application as Godot is one) now prints its whole command line. A quiet launch,
by name through a shell and by its path, starts it with `--audio-driver Dummy --path x`, hidden as before. With
`GPU_AUDIO=1` it starts with `--path x` alone.

Tooling only: no behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The dummy driver in the quiet godot, `GPU_AUDIO=1`, self-test | done |
| 2 | Sign-off (the inbox), land PRIORITY=1 | |
