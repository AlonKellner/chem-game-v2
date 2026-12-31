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
- Watch's finding (run 52876403464, main at e51c3b092): `puzzle 4: at a person's pace, the water layer poured off ...` (Stage 1724) failed
  since 1669 as well: the test aimed at fixed pixels (x 1222, y 650) and 1669's fit moved puzzle 4's first view, the boundary line drawn
  at y 893.9 now (the right-hand bar's lines at 441, 530, 630, 894, 953). The test now reads the line off the drawn bar (the second
  lowest of the column's lines, above the chalk's slot at the foot) and aims there; its limits are as they were (0.02 g of chalk in B).
  A person's pointer at that line pours the water and leaves the chalk (500 of 500 assertions); at y 530 0.0207 g came over, so the aim
  is a narrow one in the new view as it was before.

passes on base: puzzle 4: at a person's pace, the water layer poured off by the right-hand bar, aimed at the line above the chalk, leaves the chalk and keeps the water clean (Stage 1724, note 10): a mend of the test alone: it failed on main as it stood (its fixed pixels, since 1669's fit), and it reads the line off the drawn bar now, so it passes on main's code as it did before 1669; the stage's behaviour is the whole_room case above

## The other zooming plays

38 plays have "zoom"; 4 carry the field. The table of the rest (each one's final scale with the level's bounds and with the room whole,
a throwaway case run on the runners, not kept: it would pass on base) is made on the runners and follows this stage in its own commit; those that differ,
and the long tier's carry_record, carry_record_over and carry_record_poured, are named there, not mended quietly.

No digest moves.
