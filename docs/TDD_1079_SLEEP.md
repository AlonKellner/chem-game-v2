# Stage 1079: the game sleeps when left

The user, 2026-12-23 (through the inbox): "a stage which puts the game into sleep mode and saves resources, this will
allow me to be AFK but not put pressure on the host resources". The design asked and answered (inbox question 941, on
the user's behalf): as proposed, with two changes: not Ctrl+Z (undo's, the rewind track's), and waking measured, under
100 ms, by Godot's low-processor mode rather than a frame rate's cap. GAME_SPEC §13.23.

| Phase | What | Status |
|---|---|---|
| 1079.1 | Native: the idle count, Z, the settings' minutes and "sleep now"; dozing (veil, sound out), asleep (frames do nothing), waking (the input only wakes) | Done |
| 1079.2 | C API: `cg_ui_watch_idle`, `cg_ui_sleep`, `cg_ui_asleep` | Done |
| 1079.3 | Godot host: rests in low-processor mode while asleep; a minimised window sleeps; `--sleep-probe` | Done |
| 1079.4 | Measured: `make sleep-cost` (CPU, frames, waking) | Done |
| 1079.5 | Sign-off | Open |

## The design

- **Native first.** `Ui` counts the screen's seconds since the last input while watched (`watch_idle`: the C API's
  `cg_ui_watch_idle`, which the Godot host sets for its window; never while a play runs, so no census or pass_times play
  falls asleep, and a test's or a tool's screen never does). At the settings' `sleep_min` (default 5; 0 never), at Z, or
  at the settings' "sleep now", it dozes: half a second in which a veil comes over the screen and the sound's scene is
  empty (the mixer glides to silence, as paused). Then asleep: `Ui::frame` returns at once, so the lab's clock stands,
  nothing runs beside it, no frame is recorded for a replay.
- **Any input wakes it, and does nothing else.** `pointer`, `key`, `zoom`, `pan` ask `woken` first, before anything
  (before a command running beside the frames keeps them for later: asleep it does not run, so they would wait for
  ever). A press that woke it is held, with every pointer event, until its button is let go: so a returning hand clicking
  on a beaker does not take it up. The veil lifts over a fifth of a second; the bench is as it was (SM1), and the clock
  as it was left (a paused clock stays paused: sleep is not the pause button, and no tutorial's "pause" step is met by it).
- **The host rests.** While `cg_ui_asleep`, the Godot host's `_process` makes nothing (no scene, no pass, no draw) and
  sets Godot's low-processor mode (a frame drawn only where something changed: nothing does), its loop sleeping 20 ms
  between turns so an input is taken within 20 ms. It feeds the sound until what rang has rung out to exact silence
  (AU1), then nothing. A minimised window sleeps; shown again, it wakes.
- **Z**: no common convention uses a bare Z (Ctrl+Z and Cmd+Z are undo's, which the host takes first); shown in the
  settings beside the minutes, and on the settings' "sleep now (Z)".

## Measured

`make sleep-cost` on the M3 Pro (the default bench in a window, silent, alone on the GPU; the project's own frame
rate, not capped by vsync here): CPU as a share of one core, from ps's CPU time read four times a second.

| phase | s | frames drawn | frames/s | CPU % | waking |
|---|---|---|---|---|---|
| awake | 15.0 | 6247 | 416.5 | 153.3 | |
| dozing | 0.5 | 356 | 714.9 | 71.0 | |
| asleep | 20.0 | 0 | 0.0 | 0.5 | |
| woken by a key | | 1 | | | 21.2 ms |
| after | 5.0 | 3720 | 743.9 | 64.2 | |

Asleep: no frame drawn in 20 s (so the GPU does nothing), 0.5 % of a core (the inbox's target: under 2 %); a key wakes
it in 21 ms (target: under 100 ms): within the loop's 20 ms rest and a frame.

## Tests

- `test_sleep.cpp`: at a person's pace (1/60 s frames): left a minute (its setting), dozing, the veil coming, the roar
  gliding to exact silence, asleep, the clock standing ten seconds, a pointer's move waking it, the bench unmoved, the
  clock running, the veil lifting, the roar back; a click that wakes it does not choose the beaker under it, the next one
  does; M wakes it and does not mute; a wheel wakes it and does not zoom; "sleep now"; never unwatched, at 0, or with
  input every half minute; `sleep_min` kept in the settings.
- `test_host_smoke.gd` (GUT): Z, the host asleep and in low-processor mode; a key, awake, the host as it was.
- `sleep_cost_self_test`: the probe's lines and ps's times read.

## Records

No behaviour of the lab moves and no digest: sleep is the screen's alone, and no play, test or tool watches for it.
