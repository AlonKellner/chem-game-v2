# Stage 1769 — a play may hold the room whole as its farthest view

Watch's alarm (main's GPU carry hold failing at 17cc04ca5) and the inbox's diagnosis (q2067): Stage 1669 made the farthest zoom out the
level's grid (`view_least`, `Ui::Impl::view_limit`). `data/plays/carried.json` zooms 1.25 a frame for four frames from the room whole;
since 1669 a zoom in lands at the grid's 1.587x at least, so the carry marks (upright, close, to_pour) were seen at other scales and
O50's `carried_gpu` record failed.

## Behaviour

- A play may say `"whole_room": true` (the schema's new play key): its farthest zoom out is the room whole, as before 1669, for that
  play alone. `Play::next` sets it on the Ui at its first step (`Ui::set_whole_room`; `view_limit()` returns the open room then).
  Nothing else changes: the player's own view keeps 1669's limits.
- Set on `carried.json`, `carried_over.json`, `carried_opaque.json` and `poured.json` (the plays whose records stand at the room's scales).
  The inbox found `poured.json` did not move; it carries the field as well as a guard.

## Tests

- `test_play_whole_room.cpp`: each mark of carried.json at its first frame stands at the scale its zoom steps give from the room whole
  (clamped to 1..16); the same play without the field ("close" mark) does not.
- Proof, GPU: `make carry-gpu` on this branch holds `bench/carry/carried_gpu.json` unchanged (7 marks, torn 4.2 % in the mean); no record
  made again, no limit moved.

fails on base (the key is not in the schema; the play is not read): play whole_room: the carry plays' marks stand at the scales their zooms make from the room whole; without the field they stand elsewhere, at a person's pace (Stage 1769)
- Puzzle 4's test (Stage 1724, `lab_tests.puzzle_no_room_layer_1724.1`), red on main since 1669's fit, is not in this stage: the line above the chalk on cup A's bar
  is at y 530 in the new first view, and 0.0207 g of chalk came over there, past the puzzle's 0.02 g; that may be a real fault for a player who follows the hint,
  and it is open as a stage of its own (Flow's). The test file is main's, letter for letter, and stays main's known red until then.
- The flag is the play's own: `Play::next` clears it when the play is over (the case below holds a person to the level's bounds after it), and `chem_tool record`
  refuses a play with it (a journal holds a zoom as point and factor, not the limit it was clamped by).

Run on this branch (the runners, `make remote`, ctest): carry_record (429 s), carry_record_over (640 s) and carry_record_poured (92 s) pass; on the Mac `make carry-gpu` holds carried_gpu. Not run: carried_over_gpu and carried_opaque_gpu, and the table of the other zooming plays' marks (left, named in the ask).

## The other zooming plays

38 plays have "zoom"; 4 carry the field. The table of the rest (each one's final scale with the level's bounds and with the room whole,
a throwaway case run on the runners, not kept: it would pass on base) is made on the runners and follows this stage in its own commit; those that differ,
and the long tier's carry_record, carry_record_over and carry_record_poured, are named there, not mended quietly.

No digest moves.
