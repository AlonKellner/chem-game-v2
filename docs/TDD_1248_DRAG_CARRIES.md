# Stage 1248: a drag carries an item

## The ask

Playtest A (Stage 1228): a beaker dragged onto a cup did nothing and said nothing. Stage 1228 made it say how an item is
carried. Asked whether a drag should carry as well (q1182), the user chose A, 2026-12-24: "a drag carries too": pressed on
an item and dropped onto a vessel, it asks what to pour; dropped onto a square, it places the item. Click to pick up and
click to place still work.

## What changes

- `ui.cpp`, the pointer: an item pressed (no modifier) and moved past a hand's shake (4 px) is chosen and carried, as a
  click's release carries it, with `putting_down` set, as a second press sets it. Its release is then the carried
  item's put-down (Stage 27's branch): `drop` where it is let go (a vessel over a vessel: what to pour asked; a free
  square: placed there; its own place: nothing).
- Held down while carried over a vessel, nothing pours: a pour by hand starts at a press, and this press came before.
- A drag with a modifier (the selection's gesture) moves nothing, as before. Stage 1228's message (`CARRY_HOW`) is gone.

## Tests

- `puzzles: a beaker pressed and carried at a person's pace, held down, onto a cup and let go there asks what to pour,
  and poured by it; onto a free square, it stands there (Stages 1228, 1248)` (`test_puzzles.cpp`). Puzzle 1's acid,
  pressed, carried by `lab::hand::reach` held down, and let go:
  - onto cup A: `panel:pour` is on the screen; pressed at a person's pace, the acid pours into cup A (more than a mL
    each way);
  - onto a free square well away from it (found where nothing would lie under a beaker's footprint): the beaker
    stands on the bench there.
  It fails on main (onto the cup, nothing asked; onto the square, nothing moved).

## Records

None: no journal or play drags an item (the recorder records a carry as its clicks).
