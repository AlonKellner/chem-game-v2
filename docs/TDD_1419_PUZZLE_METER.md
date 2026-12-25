# Stage 1419: the pH meter in puzzles 37, 38 and 41; none in 44 and 45

**Why**: P16 (`docs/roadmap/PUZZLES.md`, the pH shown plainly) left open whether a secret puzzle shows pH. Stage 1362 hid
pH as told on a secret vessel and kept a meter's reading. The user's answer (through the Inbox, 2026-12-25): the pH
meter is allowed in puzzles 37, 38 and 41, and off in 44 and 45, whose lesson is the dye.

**What changes** (data only, `data/puzzles/`):
- `acid_or_water` (37), `acid_water_base` (38), `four_clear_cups` (41): `"readings": "instruments"`. A cup's details read
  "pH meter 1.00" (and the thermometer, and the liquid by its marks), as a bench read by instrument does; what it holds
  stays secret.
- `two_dyes` (44), `one_dye_a_little_base` (45): `"instruments": {"ph": false}`. No pH is read or told; the cabinet has no
  pH tab.

**Tests** (`native/tests/game/test_puzzle_meter.cpp`, failing first): at a person's pace, the hand goes to a cup and
right-clicks it: in 37, 38 and 41 its details read "pH meter N.NN"; in 44 and 45 nothing reads a pH, there or anywhere
on the screen.

**Records**: none moves.
