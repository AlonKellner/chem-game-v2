# Stage 1582: `stand_fill` keeps no reference into the view across `act()` (ASan, main's run 51947755070)

Main's memory check (AddressSanitizer, run 51947755070 on 7621f87e3) failed `lab_tests.ui_tap_stand.3`: heap-use-after-free in
`Ui::Impl::stand_fill` (`ui_tap.cpp`:298), reached from `Ui::key` (`ui.cpp`:2227): the keys' Enter on a running tap's stop. In the game,
not the test: a player who stops a running tap could read a stale number, at worst crash (Watch).

## Cause

`stand_fill` held `const ItemView &v` and `&t` into `view.items`, then called `act(...)`, which makes the view again and
frees the list; after it, `v.print_scale`, `v.held_ml()` and `bar_ml = v.held_ml()` read the old one (Stage 1400's code).

## What changes

`stand_fill` takes what it needs before `act`: the tap's id and cap, the vessel's held volume, its liquid and its print's
scale, as plain values. The spoken "The tap stopped: N mL in ..." and `bar_ml` are the volume **as the tap was shut** (what it
held when the key was pressed: the same reads as before, now from memory that is still there). The other functions in
`ui_tap.cpp` that call `act` after taking a reference (`tap_fill_frame` for a hand's fill, `end_tap_fill`,
`tap_stand_frame`'s watch) were read for the same shape: each builds its command's arguments (`t.id`, `v.id`, `to_ml`) before
the call and reads nothing of the reference after it; nothing else changes.

## Tests

The test is the existing one under the sanitizer: `test_ui_tap_stand.cpp`'s case 3 (`tap stand: by the keys, Enter on its
stop while it fills stops it short of the line, said once`) on ASan: `make remote-check AREA=lab ASAN=1 RE=...` on the branch.
No record moves.
