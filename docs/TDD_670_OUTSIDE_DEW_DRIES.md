# TDD 670: dew on a vessel's outside dries (Stage 670)

The user (2026-12-21): "I expect liquid hanging on glass to evaporate realistically over time, but it just stays forever."
Asked which, they had seen dew on a vessel's outside. The inbox, on their behalf: each face gives back what lies on its
own side, a test that a wet wall dries in the room's air at a sourced rate, the sanitizers before the land, a look.

**Status: in work.**

| Phase | What | Status |
|---|---|---|
| 670.1 | A face read at its knots gives back its own side's (kernel, `deposit_on_walls`) | Done (§2) |
| 670.2 | The rate, held to a weighed wetted wall's; a beaker's dew dries at it and is gone | Done (§3) |
| 670.3 | `chem_tests` under the sanitizers; records | In work |

## 1. Why it stayed

A ring is one cell: its glass and what lies on both its faces. Stage 441 could not say which face its dew was on, so it
gave the dew back to one side alone, the side whose gas holds the larger fraction of the vapour (its wet face). Stage 591
then kept what lies inside and outside apart at each of a wall's 32 knots, but a face still gave back only if it was
its ring's wet face too.

A beaker of ice water takes dew from the room while the air over its water is the drier. Its ice melted and its water
warming, the air inside passes the room's 45 %: the wet face turns to the inside, and the outside, still holding dew that
its own knots say is its, may give none. A beaker of 20 g of ice and 60 g of water in the room held 1.5157 mg on its dry
wall's outside from 140 to 240 minutes, unchanged.

## 2. The law

A face read at its knots gives back wherever something of its own side lies at the knot and its gas is under saturation
there; the wet face's rule is not asked. A face read as one (a floor, which has no knots) keeps it: its cell still cannot
say. What a face takes, and every rate, are as they were.

## 3. Tests

`test_condensation_lab.cpp`:

- **The rate** ("measured: a wet wall dries into still air ..."): a wall as high as a strip of the weighed wetted wall
  (`docs/DATA_SOURCES.md`, "A wet wall dries") gives 11.5 g/(m² h mmHg) at -4.75 K (measured 13.2) and 13.4 at +9 K
  (15.2): 12 to 13 % under, held within a quarter.
- **The beaker** ("condensation: the dew ice water drew onto a beaker's outside ..."): 20 g of ice and 60 g of water in
  the room draw 234 mg onto its outside in an hour. At 85 minutes its wall loses 2.74 mg in a minute, where the measured
  strip's coefficient over the glass that holds dew, at its own temperatures, gives 2.47; held within a fifth. What
  lies under the floor (70 mg then) is left out of that sum, being no standing wall's. By 161 minutes it is gone (under
  2e-8 mg).

## 6. Open

- **A floor's outside** is still by the wet face (a vessel held off the bench, its underside dewed): it has no knots.
- **Dew inside a vessel, over its own liquid**, stays (a 90 C beaker, four hours on, 1.5 g): the air in a vessel is one
  cell, held at saturation by the liquid under it, where a real one's dries toward its mouth. A humidity profile up a
  vessel's air is its own later stage (the inbox).
- **The vapour's own lightness** does not drive the air (`docs/DATA_SOURCES.md`, "A wet wall dries"): within a
  kelvin or two of the room the rate is off, either way (their computed wall nearly stops at -1.5 K, where the two
  cancel; the law here falls only as the difference's fourth root, and to diffusion's at none).
