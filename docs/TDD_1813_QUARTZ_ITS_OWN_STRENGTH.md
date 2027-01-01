# Stage 1813: quartz glass breaks at its own strength

The user, 2027-01-01 (the playtest of "A little tells all"): "Still too easy to accidentally crack the dish." Stage 1795 made that dish clear
quartz, and its test turned the flame off once the dish was dry. Left on for 5 to 10 minutes, the next cup's cold drops took the dry dish to
142 to 167 % of what cracks it (the Judge's runs).

## The cause

`data/walls.json` gave fused silica borosilicate's strength, 13.5 MPa, as a stand-in (Stage 714). That number is what DURAN's rated step of 100 K
works out to. Fused silica has a strength of its own, and its makers give it.

| Read | What it says |
|---|---|
| Momentive, *Mechanical properties of fused quartz* (read 2027-01-01) | design tensile strength 4.8 × 10⁷ Pa; flaws in the surface lower it; recommended design stress 0.68 × 10⁷ Pa |
| Tosoh, *Optical silica glass*, ES and ED-H (2011.11), 25 °C | tensile 49 MPa, bending 65 to 95 MPa; affected by the surface's condition |

The lower tensile figure is taken: 48 MPa. It was chosen before anything was run with it.

What it does not say: both figures are of a sound surface. A scratched dish would break sooner, and the lab has no wear. Momentive's 6.8 MPa is the
load it advises working at, with a margin; it is not where the glass breaks, so it is not used. Borosilicate's 13.5 MPa comes from a maker's
rating, which has a margin in it too, so the two glasses are not measured alike: quartz is the stronger here partly for that reason.

## The change

`shock::Material` has a strength of its own (`strength_mpa`), read before a rated step or another material's. Only fused silica has one. No other
material's strength moves.

## What it does

The full flame for 20 minutes under the dry dish, then 2 mL of each cup in turn, all at once, 5 minutes of flame after each, 15 minutes more, and
20 mL at once. The most the dish's glass has held, as the lab keeps it at its every read:

| Puzzle | Its floor as the water lands | The most, of what cracks it |
|---|---|---|
| A little tells all (six cups) | 933 °C the first time, 796 to 799 °C after | 46 % |
| Name five clear cups (five cups) | 933 °C the first two times, 790 to 792 °C after | 46 % |

It does not crack, and at under half its strength it is not warned of either. With the stand-in's strength the same heat would read 164 % (by scaling, not run).

## Tests

- `test_shock.cpp`: fused silica's strength is its maker's, and the step into water that would reach it is about 1945 K. Changed: the case of soda-lime
  glass, fused silica and porcelain no longer holds fused silica to 547 K, which was the stand-in's figure.
- Both new cases fail on main (the fail-first run).
- `test_puzzle_dish_texts.cpp`: the runs of the table above, in both puzzles.

## Owed by Stage 1795

passes on base: puzzle texts: the puzzles that boil several cups dry in one dish say to let the dish cool between them (Stage 1654): salt_from_two had the text already

passes on base: measured: soda-lime glass cracks at about 31 K in water, porcelain at 300 K (Stage 714): main's own case, its fused silica line moved to a case of its own; what is left is as it was
