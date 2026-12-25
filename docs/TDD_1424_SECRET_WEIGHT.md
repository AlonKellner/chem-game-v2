# Stage 1424: a secret vessel tells its weight and keeps its room

**Why**: the user's rule (R-LESSON-2, 2026-12-21: "weight and temperature shown freely", secret or not). A plain
`"secret": true` (Stages 1170, 1362, kept by 1402) hid a vessel's weight with what it holds. Asked of the inbox (q1471):
tell it, provided no secret puzzle becomes trivial. It would have: the details told the room to 0.01 mL, and weight to
0.01 g beside it is density to 0.001 g/mL. Salt water (about 1.04), 1 M acid (1.016), caustic soda (1.04 to 1.08) and
water (0.998) would be told apart by two numbers, in 27, 37, 38, 41 and 44: puzzle 18's lesson for nothing. The inbox's
answer (q1472, (a1)): tell the weight and keep the room, as 18 does; density stays a road (18's method, a measuring
glass's rise), as PUZZLES.md has it ("a fair second road in 27, because 18 and 19 taught it").

**What changes**
- `Limits::secret_default()`: contents, volume, ph, pressure, conductivity (mass out, volume in).
- `ui_readout.cpp`: "N g in it" on a secret vessel whose weight is told, by instrument too (37, 38 and 41 read by
  instrument after Stage 1419; a cup's marks read "about N mL", not enough for a density).
- Puzzle 18: its glass keeps its weight (a third rule), so it tells its level and nothing to divide it by; its lumps
  and its trays tell their weight and keep their room (a lump tipped into a tray told both: found by the guard).
- `ui_reports.cpp`: the "+ mL" record is not offered where the room is kept (it was the room, recorded).
- R-LESSON-2's row: the room is what a secret keeps.

**Tests**
- `test_secret_walkthroughs.cpp`: for each of the eight secret puzzles, every vessel holding something, chosen by the
  right button: its details never tell both "g in it" and "mL solids and liquids"; some vessel's weight is told. The
  rules' default changed in the rules' test.
- `test_hidden_contents.cpp` (Stage 1170): a secret cup tells "g in it" and not "mL solids and liquids".
- Failing first on Stage 1402's tip.

**Records**: none moves.
