# TDD 867: a boil-over's warning for less (Stage 867)

A fix forward of Stage 768 (T-MISHAP-2): main's pace hold turned red with 768 (Watch, 2026-12-23). At 100x, beer, salts_ph
and kc cost 25-29 % over their record of instructions (beer 0.83 to 1.05 G, salts_ph 0.83 to 1.07, kc 0.50 to 0.63), each
step dearer, the step counts the same. GAME_SPEC §11 "Boiling over"; `src/lab_boilover.cpp`. No behaviour changes.

**Status: built.**

| Phase | What | Status |
|---|---|---|
| 867.1 | The cause: `swell_liquids`' look at a cool vessel (Watch's proof: with it off, the old cost) | Done |
| 867.2 | The warning read from the heat coming in, its floor not read | Done |
| 867.3 | The pace hold, every experiment; the digests | Done |

## 1. The cause

`swell_liquids` looked at a vessel under 60 C and not swollen once a quarter of a lab-second, for its warning before it
boils ("heated this hard, the flask boils over once it boils"). At 100x a step is a quarter of a lab-second or longer, so
every cool vessel was read at every step, and the read was the whole floor (`floor_now`: its fill, its pressure, its
water's activity) when the warning wants only the heat coming in and how much liquid it holds.

## 2. What was built

- `floor_heat_w` (what `floor_now` summed into `heat_w`: its floor's contacts, then a burner's), `walls_heat_in` (with its
  walls' contacts, the warning's own sum) and `warn_boil_over` (768's warning and its search for the most it may hold),
  each taken out whole, the same sums in the same order.
- A cool vessel not swollen: its heat in read first; none (none at or under nought), nothing else read; some, its fill
  and the warning, with no `floor_now`. The conditions `floor_now` asked (on the bench, upright, not pouring, water in
  it) asked here.
- Checked: watch's first guess, skipping a vessel no heat enters through any contact, saved nothing (these benches'
  vessels take a little from the room); the floor's read was the cost.

## 3. The records

`make pace-hold ONLY='beer salts_ph kc'`: before (main) 1.28, 1.27, 1.29 of the record; after, all three within it. The
full `make pace-hold`: 58 of 58 held (specific_heat and vapour known, Wall's, as before). Digests: beer, kc, boiling and
heating_curve verified the same (`chem_tool verify ID --check bench/verify`); the boil-over and bumping tests pass (51).
