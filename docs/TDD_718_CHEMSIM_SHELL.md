# Stage 718: chemsim shell (T-HEAD-4)

**Stage:** 718 (2026-12-22; R-HEAD-1, T-HEAD-4), stacked on 717. The surface: Stage 710 §4 (approved q195). Line
editing: the inbox's q207, A, on the user's behalf (chemsim's own editor, no dependency; tested through a
pseudo-terminal). No behaviour of the lab and no record moves.

## What it adds

`chemsim shell BENCH|SAVE`: a lab kept open, commands one by one, the clock moved by hand (`wait 60s`, `wait until`).

- **A line** is a lab command in words or JSON (Stage 717's), or the shell's own: `read [ITEM...] [--json]`,
  `show [ITEM...] [--json]`, `export [json|csv|wide]`, `digest`, `clock`, `save FILE`, `undo`, `help`, `quit` (or ^D).
- **Undo by save**: before each command that changes the lab, its save is kept (64 at most, about 0.2 MB each);
  `undo` loads the last.
- **The line editor** (`line_editor.cpp`, on a terminal only): left and right, home and end (^A ^E), backspace and
  delete, ^K ^U ^W, up and down through the history, ^C a fresh line, ^D on an empty line the end; Tab completes the
  word at the cursor from the lab: a command first (the lab's, the phrases', the shell's own), then the lab's items,
  the verb's fields and its phrases' words; as far as the choices agree, a second Tab lists them. Keys typed while a
  command runs are kept (the terminal's modes switched with TCSANOW). Piped input, or Windows for now, plain lines.
- **History**: each line typed at a terminal appended to `CHEMSIM_HISTORY`, else `$XDG_STATE_HOME/chemsim/history`,
  else `~/.local/state/chemsim/history`; the last 1,000 read back at the start.
- **Prompts and what it says** go to stderr (on a terminal only), what the lab reads to stdout. The exit code: the worst
  that happened (3 a law moved, 1 a command refused, 0).

## Evidence

- ctest `chemsim_shell`: piped lines reach `short.json`'s digest; `undo` the lab before (and "nothing to undo" past its
  start); `save` the lab in the shell (`diff`: the same lab); `read`, `show --json`, `export` in the shell; a refused
  line said and the shell going on (exit 1).
- ctest `chemsim_tty` (`chemsim_tty.py`, the inbox's ask): the shell on a pseudo-terminal, keys typed: Tab to `wait`
  (as far as `wait` and `wait_until` agree), Tab again listing both; up recalling `wait 30s`; home and right to mend
  `clck` into `clock`; ^C dropping a line (the clock unmoved); Tab completing an item (`heat fl` to `heat flask`); ^U;
  ^D ending it (exit 0); the history file holding what was run and not what was dropped.
- All 15 `chemsim_*` entries pass.

## Phases

| Phase | Status |
|---|---|
| The shell's core | done |
| The line editor (q207 A) and its pseudo-terminal test | done |
| Sign-off (inbox) | to ask |
