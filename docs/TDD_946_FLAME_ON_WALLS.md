# TDD 946: a flame's heat over the rings it reaches (Stage 946)

A fix forward of Stage 924 (`docs/TDD_924_ROUND_FLOORS.md`), urgent on Watch's ledger: after 924 a test tube of water
boiled on a burner still held its floor's glass at some 600 °C and was warned of as its flame went off, because the
whole of its flame's heat went into its floor ring (`heats`, the burner to `rings.front()`), a bowl of 0.7 cm².

| Phase | What | Status |
|---|---|---|
| 946.1 | `flame::taken_by`: a flame's heat shared over a vessel's floor, wet wall and dry wall by its reach (Stage 538's law, `soot_laid`'s) | Done |
| 946.2 | Two more burner edges (`heats_wet`, `heats_dry`), kept and cut with `heats` (`heat_walls`); saved (`since(946)`) | Done |
| 946.3 | Stage 924's test tube row turned on; the old tests that moved decided (inbox request 620) | Done |
| 946.4 | Records made again; the moved listed | |

## The change

- `flame::taken_by(f, g, tops, wall_k)` (`flame.hpp`): the shares of what a flame gives a vessel, its base and side up to
  the floor ring's top, then each band to the next top (the wet wall to its split, the dry wall to its brim), by the
  reach and stagnation law that lays its soot (Stage 538's `soot_laid`); they sum to one.
- `set_burner` (`lab_burner.cpp`) sets `heats` to the floor ring at its share and `heats_wet`, `heats_dry` from the
  flame's cell to the wet and dry rings at theirs (`heat_walls`); cut wherever `heats` is (unheat, a lift, the step's
  own check). A vessel's boiling stays on its floor ring (`bubbles::floor_through`); its walls take the flame's heat into
  their profile and pass it to what they hold by their own convection (Stage 591).

## What it does now

Water boiled a minute on each valve, then its flame off ten seconds (`test_round_floors.cpp`): the floor's glass at most,
none cracked, none warned.

| glassware | valve 0.15 | 0.5 | 1.0 |
|---|---|---|---|
| round flask, 150 g in 250 mL | 118 °C | 122 °C | 126 °C |
| beaker, 150 g in 250 mL | 138 °C | 148 °C | 158 °C |
| conical flask, 150 g in 250 mL | 127 °C | 135 °C | 142 °C |
| test tube, 12 g in 18 mL | 195 °C, 0.35 | 198 °C, 0.48 | |

## Decided (inbox request 620, the user, 2026-12-23: "Recommendations approved for all four, empty beaker shouldn't crack")

1. **Stage 53's brim** (`test_walls.cpp`): two minutes of a full flame on a beaker of 150 g of water: its floor 146 °C
   (223 before), its water 76 °C, its brim 213 °C (62 before): the flame climbing its side heats its dry wall. Stage 53
   said the brim stands under the water. Its claim is changed only by a measured source for dry glass above a water line
   over a Bunsen: none was found (a search: Andreatta 2006 measured a metal pot's side over a gas flame, some 25–32 % of
   its heat through its side, not a dry glass wall). Held apart as known wrong, its numbers printed.
2. **Stage 538's crucible soot** (`test_soot.cpp`): ten minutes of a blue flame burn 42 % of its soot (57 % before) and
   its floor keeps 31 % of its own (none before): its side takes part of the flame, its floor cooler. Known wrong, its
   limits unchanged; the burn rate a row of its own.
3. **Stage 714's copper lump** (`test_shock.cpp`): after its 30 s its floor stands at 159 °C (some 265 °C before); the
   water poured beside the hot lump takes its heat in its one cell, so what touches the floor is some 53 °C, and its
   strain stops at 0.93, uncracked. Known wrong at its 30 s, its numbers printed; the one mixed cell a row of its own.
4. **Stage 714's empty beaker**: a dry borosilicate beaker on a full flame does not crack (the user's word): its test
   now says so (three minutes: its floor some 583 °C, its wall 566 °C, uncracked, conserved).

## Known wrong after it

- Rows (`docs/roadmap/ROADMAP.md`): T-MISHAP-3 (the brim's source), T-MISHAP-4 (the one mixed cell under a quench),
  T-MISHAP-5 (soot's burn rate on a cooler floor), T-MISHAP-6 (the flame's power into a narrow vessel: a test tube
  boils some 6 mL of its 12 in a minute on a low flame, some 225 W, high by Watch's reading).

## Records

Made again on GitHub's runners: listed when the run is in.
