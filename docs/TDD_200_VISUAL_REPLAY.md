# TDD 200: The journal's screen layer, and the visual replay (Stage 200)

The roadmap's T-EXP-4 (`docs/roadmap/EXPORTS_AND_REPLAY.md` §2.3, §2.5; R-EXP-3). Stage 186's journal holds the lab
layer, replayed headless bit for bit (D5). This stage adds the screen's layer (what the hand did and each frame's
length) so a session is watched again on the screen as it was played, with seeking. **A behaviour change** (the
user's choice): a session's journal is kept only where the player says so.

## 1. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| When the screen layer is recorded | **Always written; kept only with the player's approval, asked as the game closes** (not at the start). No session is kept without it |
| How a replay is opened | **A list of the kept journals in the experiments' menu**; one chosen plays on the screen with a replay bar (play, pause, speed, a scrub bar that seeks by checkpoints, back to the lab); live input is ignored meanwhile |
| The hand in a replay | **A drawn cursor**, pressed shown |

## 2. Design

### 2.1 The screen layer (`chem-journal/1`, its records)

The screen tells its journal of every input as it is given, and of its frames:

| Record | Holds |
|---|---|
| `in` | one input: `p` (pointer: x, y, down, mods), `k` (key, code point), `z` (zoom: x, y, factor), `v` (pan: dx, dy), `o` (the view reset) |
| `f` | frames: each frame's length in microseconds, in order; a run of equal lengths as the length and a count; a frame the budget cut short with the ticks it ran |

Frames with nothing between are one record (as runs are, D1), written when anything else is. **The host gives whole
microseconds** (its frame's length rounded), so the length kept is the length the screen ran. **A frame the budget cut
short** (or the stepping thread's most) is written with the ticks it ran: a replay runs those, not what its own budget
allows. Every other frame runs what it is owed, the same on any machine.

The `open` record a screen writes carries its screen's work (`screen`, chem-screen/1), as checkpoints do (Stage 196):
a replay starts from it. **A checkpoint waits for a quiet moment**: no button down, nothing in hand, no pour by hand, no
field being typed into, so what the screen's work does not keep (a gesture in progress) is never under one. With it
go the frame's debt (`owed`, the speed it was owed at) and the screen's clock: what a frame runs next depends on them.

### 2.2 The visual replay (`lab::ScreenReplay`)

A screen opened on a journal: its first `open` placed as a resume point (save and screen's work), then each record in
order, the inputs given to the screen and the frames run at their lengths (the cut ones to their ticks), every
budget off. The replaying screen records a journal of its own; **each of its lab records is the recorded one, line for
line** (D8). A difference stops the replay, named (the record, the last that agreed).

- **Seeking:** to a frame, from the last `open` or checkpoint at or before it (placed as a resume point), then forward.
- **The clock it is played at:** paused, 1x, 2x, 4x, 8x of the frames' own lengths; a frame of the host's runs the
  recorded frames its length holds.
- **The wall clock** the screen reads (the probe's rays, whether the view is moving) is the replay's own clock in a
  replay, so what is shown is the same each time.

### 2.3 Kept with the player's approval

- The host writes the journal as it plays to `user://journals/<date>_<time>.jsonl.part`.
- **As the game closes** (the window's close asked), the screen asks "Keep this session's journal, to replay it?"
  (Keep, Discard); the host renames it to `.jsonl` or deletes it, then closes. A journal is not asked about when
  nothing was done in it (no command).
- **A `.part` left by a run that ended without the question** (a crash): the next launch asks about it the same way.
- **Kept journals** are listed in the menu's "replays" (date, length of play, the bench or experiment); the host reads
  the one chosen (as it reads an experiment's files).

### 2.4 On the screen

- The experiments' menu gains "replays": the kept journals, newest first.
- A replay shows the recorded screen, a cursor where the hand was (filled while pressed), and a bar along the bottom:
  play/pause, the speed, a scrub bar (the checkpoints marked; a click seeks), the time, "back to the lab" (the lab as it
  was before the replay opened, from a resume point taken then).
- Live input in a replay is the bar's alone.

## 3. Invariant

**D8 (Stage 200): a screen replay reproduces its lab layer.** A journal a screen recorded, replayed through a screen
from its inputs and frames, gives the recorded lab records line for line (commands, runs, labs placed, checkpoints,
the mark), and from any checkpoint as from the start. Its self-test: an input moved by a pixel, a frame a microsecond
longer, a budget-cut frame's ticks changed, each found at the first lab record that differs.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 200.1 | The screen layer recorded: `in`, `f` (run-length, cut frames' ticks), the starting screen, quiet checkpoints with the frame's debt; the selection and the cabinet's and Storage's scroll and search kept with the screen's work; schema | Done |
| 200.2 | `lab::ScreenReplay`: open, step, seek (by copies made as it plays past each checkpoint; by the journal's saves once D2 holds); D8 and its self-test (`lab_tests.screen_replay`); `chem_tool replay --screen` | Done but the tool |
| 200.3 | Kept with approval: the closing question, `.part`, the leftover asked at launch; the C API; the host | |
| 200.4 | The replays' list, the replay bar, the cursor, back to the lab; the host's journal reading | |
| 200.5 | GAME_SPEC §13.9, §14, §18; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## Open

- **D2 while a rated reaction runs** (found here, 2026-12-05; taken by the kernel's session, 8d): a lab loaded from a
  save made mid-play (the cost play's malachite decomposing) steps otherwise than the lab it was saved from, from its
  first step (the same length, another digest); a copy steps as the lab does. So a replay seeks back by the copies it
  made as it played past each checkpoint, and forward by playing on: exact. Seeking straight to a checkpoint by the
  journal's own save (`seek_by_saves`) waits on the fix: its test, and the repro, are skipped until then
  (`lab_tests.screen_replay`, `--no-skip`). A resume (Stage 196) mid-reaction continues as near, not exactly.
