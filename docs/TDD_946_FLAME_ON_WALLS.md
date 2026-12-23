# TDD 946: a flame's heat over the rings it reaches (Stage 946)

A fix forward of Stage 924 (`docs/TDD_924_ROUND_FLOORS.md`), urgent on Watch's ledger: after 924 a test tube of water
boiled on a burner still held its floor's glass at some 600 °C and was warned of as its flame went off, because the
whole of its flame's heat went into its floor ring (`heats`, the burner to `rings.front()`), a bowl of 0.7 cm².

| Phase | What | Status |
|---|---|---|
| 946.1 | `flame::taken_by`: a flame's heat shared over a vessel's floor, wet wall and dry wall by its reach (Stage 538's law, `soot_laid`'s) | Done |
| 946.2 | Two more burner edges (`heats_wet`, `heats_dry`), kept and cut with `heats` (`heat_walls`); saved (`since(946)`) | Done |
| 946.3 | Stage 924's test tube row turned on; the old tests that moved decided (inbox request 620) | Done |
| 946.3b | A vessel's outside where the flame stands loses nothing to the room's air by convection (`flame::covered_by`; inbox request 654: A) | Done |
| 946.4 | Records made again; the moved listed | Done |

## The change

- `flame::taken_by(f, g, tops, wall_k)` (`flame.hpp`): the shares of what a flame gives a vessel, its base and side up to
  the floor ring's top, then each band to the next top (the wet wall to its split, the dry wall to its brim), by the
  reach and stagnation law that lays its soot (Stage 538's `soot_laid`); they sum to one.
- `set_burner` (`lab_burner.cpp`) sets `heats` to the floor ring at its share and `heats_wet`, `heats_dry` from the
  flame's cell to the wet and dry rings at theirs (`heat_walls`); cut wherever `heats` is (unheat, a lift, the step's
  own check). A vessel's boiling stays on its floor ring (`bubbles::floor_through`); its walls take the flame's heat into
  their profile and pass it to what they hold by their own convection (Stage 591).

- (946.3b; inbox request 654, the inbox on the user's behalf: A, "the general fix") the flame on a crucible's side left
  magnesium_oxide's crucible at 588 °C, never over its step 8's 600 °C: a whole crucible near one temperature, its sides'
  outsides losing to the room's air by convection where the flame's gases stand over them. `flame::covered_by(f, g,
  tops)` gives each band's share of its outside the flame stands over (its reach's area over the band's own, Stage 538's
  law); the burner keeps it (`Item::covers`, derived) and `outside_of(..., covered)` takes the room's convection only
  over the rest, its radiation over all. Since Stage 53 a floor over a burner lost to the room's air under it as if no
  flame stood there; it no longer does. A lidless crucible of 0.25 g of magnesium on a full flame: 611 °C after 20 min
  (588 °C before it; 680 °C with Stage 924 alone, its sides not heated); `magnesium_oxide` strict completes.
- A crucible's temperature over a burner, sought before any limit (a search, 2026-12-23): measured only for platinum
  (USBM Bulletin 22, 1913: a Tirrill burner, 760–890 °C inside a covered crucible) and silica (ISO 501:2003, a shielded
  Teclu or Meker, 800 °C at its base); none for porcelain on a clay triangle, whose emittance (about 0.9 to platinum's
  0.1–0.2) radiates far more. No crucible's limit was set: none measured for what the lab holds.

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
2. **Stage 538's crucible soot** (`test_soot.cpp`): ten minutes of a blue flame burn 59 % of its soot (57 % before 946)
   but its floor keeps 11 % of its own (none before; 31 % before 946.3b): its side takes part of the flame, its floor
   cooler. Known wrong, its limits unchanged; the burn rate a row of its own.
3. **Stage 714's copper lump** (`test_shock.cpp`): after its 30 s its floor stands at 159 °C (some 265 °C before); the
   water poured beside the hot lump takes its heat in its one cell, so what touches the floor is some 53 °C, and its
   strain stops at 0.93, uncracked. Known wrong at its 30 s, its numbers printed; the one mixed cell a row of its own.
4. **Stage 714's empty beaker**: a dry borosilicate beaker on a full flame does not crack (the user's word): its test
   now says so (three minutes: its floor some 583 °C, its wall 566 °C, uncracked, conserved).

## Known wrong after it

- Rows (`docs/roadmap/ROADMAP.md`): T-MISHAP-4 (the brim's source), T-MISHAP-5 (the one mixed cell under a quench),
  T-MISHAP-6 (soot's burn rate on a cooler floor), T-MISHAP-7 (the flame's power into a narrow vessel: a test tube
  boils some 6 mL of its 12 in a minute on a low flame, some 225 W, high by Watch's reading).
- T-MISHAP-8 (a crucible over a full flame): some 611 °C, lidless, against about 800 °C for platinum and silica crucibles
  over a Bunsen (no porcelain measurement found); magnesium_oxide's 52 min on the screen accepted until that crucible
  stage (the user, 2026-12-23, inbox request 676).

## Records

`make records` (2026-12-23, digests on GitHub's runners, on Stage 924's tip; times and sessions here). Every experiment
completes; no report's answer moved beyond its resolution. Golden records made again with readings beyond their
resolution, listed for the user (`make approvals`): alum, boiling, boiling_point, carbonate, copper_cycle, demo, dumas,
heating_curve, hydrate, magnesium_oxide, mixtures, mountain, precipitate, quota, solubility, vacuum. The sessions demo and
pressure made again (the demo's strain warning, Stage 714's: 51 % at 1765.8 s).

- **magnesium_oxide's time**: its crucible red hot at some 611 °C on a lidless probe, just over its step 8's 600 °C, so
  it comes to it slowly: about 52 min on the screen (15 min with Stage 924 alone).
- **Its cost** (inbox request 675): against Stage 924's records alum's drying (part 3) work_most 1.69, its parts 1–2
  work_all 1.26–1.27; solubility's part 1 work_all 1.36; manometer at 100x all_steps 107 (94), most_steps 43 (39),
  work_all 1.25; vapour at 100x most_steps 47 (38), work_most 1.69: the flame on the walls it reaches and its faces
  covered, a heated vessel takes its heat faster, the guide's steps shorter. The cost stage after this one.

hydrate's and boiling_point's pace (the user, inbox request 696, A), recorded at 946's: hydrate 3434 steps, the most 612
in one sample (main 3058 and 255; the dish's dehydration at 583 °C, its rated reaction's heat held by the guide's hidden
heat, which Stage 178 left unforetold), its work 5.4 G instructions; boiling_point at 100x 191 steps (main 166; the
solution's nitrogen a boil sweeps out, Stage 998's case). Both owed to Mishap's cost stage (`work_why`).
