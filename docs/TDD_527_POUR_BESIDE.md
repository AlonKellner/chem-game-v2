# TDD 527: the pour panel's pour runs beside the frames

Stage 527 (GAME_SPEC §13.1 "A command that runs the lab's time itself"; R-GPU-5, the 8.33 ms frame; the user's goal of
2026-12-08, "120 fps if possible"). The heaviest frames the survey found after Stage 518: not slow ones, but the screen
standing still for up to 2 s.

| Phase | What | Status |
|---|---|---|
| 527.1 | The survey on Stage 518's build (§1) and the cause (§2) | Done |
| 527.2 | The command on the stepping thread, the screen's inputs kept in order (§3) | Done |
| 527.3 | The pour seen as it runs (§4) | Done |
| 527.4 | Recorded and replayed (§5); the tests (§6) | Done |
| 527.5 | The A/B (§7) | Done |
| 527.6 | The user's look | Signed off (2026-12-16) |

## 1. The survey

`make census CENSUS_S=60` on Stage 518's build (M3 Pro): 79 experiments, a person's play of a minute each, 501,589
frames but for the openings and restarts: mean 3.25 ms, 95.4 % within 8.33 ms, 0.09 % over 16.7. Two kinds of frames
over 8.33 ms were left: waits whose bodies move at every step (fizz 7.5 ms on average, boiling_point 8.4), and single
frames of 60 ms to 2.1 s in the titrations, the calorimeters and the dilutions.

## 2. The cause

A stack sampled at one such frame: `Ui::pointer` -> the pour panel's press -> `Lab::command` -> `cmd_pour`, which runs
every step of the pour (`step_once`, at 1/60 s of the lab, up to a minute of it) before the press returns. 45 % of it
was the kernel's steps and 40 % the check of every invariant after each, which a command's steps have always had. The
checks stay: this stage moves the work off the screen's time, and takes none away.

## 3. The command on the stepping thread

The pour stays one command, run by the same code, on the thread that runs a frame's steps (Stage 164). Splitting it
into the frames' own steps was the other way, and not taken: the journal, the replays and the records hold a pour as one
command, whose steps are its own.

While it runs, the screen's thread may not touch the lab. So:

- **What would touch it is kept** (`kept_for_later`): a pointer, a key, the wheel, a pan, the view's resets, in their
  order. When the command has ended, the screen is put back as the press found it, the press does what it does next (the
  panel closed, the vessel set back; or, refused, the panel as it was and why), and then each kept thing is done. One of
  them may be another pour: the rest is then kept for after that one.
- **Frames are drawn** from the view on the screen. Once the pour has ended, the frames between one kept thing and the
  next are one frame of their seconds and no steps.
- **Anything else asked of the screen waits** for the whole command, as it always waited for a frame's steps, so nothing
  can find a lab half poured. The Godot host therefore leaves its housekeeping out meanwhile (exports, the resume file,
  the screen reader's tree), by `cg_ui_command_running`, and a play holds its next gesture.

Only where the thread has a most of its own, which only a host that draws to a display gives: a script's or a test's
press still returns with the pour done, so a person's play through `chem_tool` is the same, to the bit.

## 4. The pour seen as it runs

`Lab::command` calls back after each step of a pour. Where a frame has drawn the last view, the stepping thread makes
another there. The vessel in hand is drawn at its pouring place, tilted as the lab has it, its stream with it: what a
script's pour has always looked like between steps. The pour runs as fast as the machine runs it, some tenths of a second
for what takes seconds of the lab's clock.

Before, the level jumped from one frame to the next; now it rises between them. The vessel itself still goes to its pouring
place and back in one frame each way (Stage 526's invariant, everything smooth on a slow enough scale, will list it).

With a pair (Stage 300) the real lab's pour is drawn first and the ideal lab's after it, as the command runs them.

## 5. Recorded and replayed

A journal holds the press, the command, then the frames. A frame of no steps is recorded as one cut short at 0 ticks, and
owes none: otherwise the frame after a pour of 0.7 s would run 0.7 s of the lab at once. No earlier recording has such a
frame but where a tutorial's clock stood, which owed none either. A replay runs the pour in its press, as before.

## 6. Tests

- `threaded: the pour panel's pour runs beside the frames...`: two pours, the second given while the first runs, with
  keys and the wheel between them, against a screen with no thread: the same lab to the digest, message, selection and
  every word drawn; the scene seen to change on the way; nothing waited for.
- `threaded: a pour the lab refuses...`: the panel open and the reason said; the panel's own Enter; a screen closed with
  a pour in flight.
- `screen replay: the pour panel's pours run beside the frames...` (D9): three pours with the pointer and the speed moved
  during them, replayed to every record.

## 7. The A/B

`tools/census.py`, the experiments that had a frame over 60 ms, a minute of a person's play each, governed, on the M3 Pro:
every frame over 60 ms but the openings', before (Stage 518 with Stage 441) and after (the same with this stage).

| Experiment | Frames over 60 ms before (ms) | After |
|---|---|---|
| specific_heat | 2,066, 362, 230, 170 | none |
| redox_titration | 817 | none |
| calorimeter | 737, 575, 277, 110 | none |
| ksp | 546, 540 | none |
| titration_curve | 497 | none |
| yield | 244 | none |
| ammine | 224, 197, 162 | none |
| standardise | 213, 110 | none |
| titration | 203 | none |
| oil_and_water | 200, 130 | none |
| alum | 187 | none |
| peroxide | 154, 117, 92 | none |
| standard, prepare, carbonate_curve, neutralisation, sulfate, gravimetric, crystal_violet, demo | 140 to 62, one each | none |
| separate | 110, 61 | none |

What is left over 60 ms is an experiment's opening (flames 104 ms, spectra 94: the scene composed for the first time).

## 8. Open

- A replay watched still stops at a pour: its frames are the recorded ones, and its presses wait.
- An experiment's first frame composes its whole scene at once (flames, spectra: 90 to 100 ms).
