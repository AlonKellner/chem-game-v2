# TDD 1905: Parts as large as instruments, and one look

The user, 2026-12-31: "The implementation of parts is quite outdated by now, they look old, they are tiny when compared to the
current sizes of stuff, and they behave differently from other intruments. For example when picked up from the supplies, they
look different from their image, and then they change appearance again when placed. I want parts to occupy a 2x2 square on the
grid, and I want them to be more similar to other instruments and supplies, they should not have unique handling."

## What was wrong

- A part stood on one square of 3.4 cm, beside a beaker of two by three.
- It was drawn four ways: a coloured tile in the supplies and on the bench, a dark square with one letter in the hand
  (`ui_paint.cpp`, `making`), and a panel's box inside an open circuit.

## What it does now

- **Two squares by two** (`PART_SQUARES`, `lab/signals.hpp`), on the bench and inside a circuit; a closed circuit too.
- **One look** (`part_look.hpp`), read by the supplies, the hand, the bench and an open circuit. Look C of the three put to
  the user (q2329): built provisionally on the inbox's word, until the user picks. A is the case without signs, B the case in
  its kind's colour: each a change in that one file and its one caller.
- **A display** on a timer (time left), a monitor (the value it reads), a controller (the value it holds) and a closed circuit (how many parts it has): five places. Dashes
  where there is nothing to show, or where a secret bench hides that value.
- **Old saves** (`Lab::Impl::lay_out_parts`, as a save is loaded). A part that fits stays; one that does not goes to the nearest
  free place, and one notice names them. A circuit's inside is doubled where it is smaller than any made now, or where two
  parts in it meet. There is no new save format: a save whose parts fit is left alone, so loading twice moves nothing.
- A part's place is in no digest (Stage 14), so no session's or lesson's record moves.

## What is not done

- Picking up, putting down and stowing: a part still has its own branch in `Ui::Impl::drop` (`ui_press.cpp`), since it has no
  Item in the lab. What the player sees is the same press and the same drop; one code path is a later step.
- A part cannot be put in Storage, which holds items of the lab only: it goes back to the supplies, as before. So where an old
  save's bench has no free place for a part, it is kept in the trash, where a part keeps its settings, wires and rigs
  (Stage 34, 38); the notice says so, and put back on the bench it is joined again. (The question to the inbox said "Storage".)

## Tests

`test_parts_1905.cpp`: the footprint and its refusals; an old save opened, apart, wires kept, told once, and stable when saved
again; an old circuit doubled, on the bench and out of the trash, and one made now left alone.

Main's tests changed, all for the footprint alone: parts set side by side are set two squares apart (`test_signals`,
`test_notices`, `test_trash`, `test_goals`, `test_sensing`, `test_debug`, `test_a11y_spectra`, `test_tables`, `test_controller`,
`test_centrifuge`, `test_clock`, `test_view`, `test_wall_pixels`); a circuit's inside reads 12 by 8 where it read 6 by 4; the
bench of four squares by one on which a circuit does not fit is eight by two.

## What a zoom reads again (view: O20, its limits unchanged)
A tenth closer, at least 90 % of the bodies' pixels must keep their history and at most 30 % of a fresh start's points be read. The first drawing
kept 88.8 % and read 30.9 %. Counted by place: the display's row gave up 24 %, where the same row of a part with no display gives up 8 %. Not its
three primaries (1, 2, 4 or 12 to a pixel: 88.4 to 89.2 %) but the edges of its digits. What was mended is the rest of the drawing: the kind's strip is
the whole foot of the case, one edge of its own, not four; outlines and rings are bold, so that a ring's inner edge is short; a timer's sign is a
plain clock's face. Now 90.04 % and 28.1 %, the same count on Linux and here. All strokes bold kept 90.4 %, but the eye, the clock and the dial closed up: not taken.
At 1.6x the same scene keeps 73 % (76 % with no digits at all): the limit is held at the zoom it was written for.

## A part's stored picture
Its key had a number raised by hand; a changed look showed the old picture in the supplies. `part_look::look()`, the look told in numbers, is in the key now.

## Lines of main's tests, and why
Places alone, for a part is two squares by two: signals, trash, notices, sensing, goals, controller, clock, centrifuge, debug, tables, a11y_spectra, view.
- `test_wall_pixels` (Stage 26): three rows of two, they were two of three; read at each part's dark strip, for its case is light.
- `test_cabinet_tabs` (Stage 246): the box's part was asked over twice the bench's 14 px face; it is asked the same 28 px, and larger than on the bench (it is 60 px, the bench's 34).
- `test_tables_round3` (Stage 1712): a part in the hand is its own bodies, no lines of the screen: three or more about the pointer, none once let go.
- `tests/capi/smoke.c` (found by the gate, run 53262332020): its screen was a `chem-bench/1` grid of four cells in one row, with no room for a part two squares high. Now six by two, the alarm at column 4. Such a file is read by tests alone; GAME_SPEC §13 says a part is two by two on it too.
- `test_ui.cpp` (found by the gate, run 53269539030), four cases:
  - a part's bodies: each of the two parts has one slab more, its strip, the monitor its display, and each part a print, its sign: 20 slabs are 23, 1 print is 3.
  - each kind its own colour: it was the face's, it is the strip's; the cases are alike. Found at 34 px, not 14.
  - a timer's time left was a strip of light that shrank; it is figures on its display. The case holds that they stand still with the clock, change as it
    runs, and that five of ten seconds left show what five whole seconds show. It no longer measures a length: there is none.
  - the alarm let go at column 21 stands at 20 and 21, its middle at the pointer.
