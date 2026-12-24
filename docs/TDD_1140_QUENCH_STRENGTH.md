# TDD 1140: borosilicate's strength from its makers' rated steps, by Manson's quench law (Stage 1140)

T-MISHAP-7 (`docs/roadmap/ROADMAP.md`), R-MISHAP-1. A fix forward of Stage 714's glass that cracks
(`docs/TDD_714_GLASS_CRACKS.md`), after Stage 946 (`docs/TDD_946_FLAME_ON_WALLS.md`).

| Phase | What | Status |
|---|---|---|
| 1140.1 | Why the test tube was warned of: measured (the heat through its glass, not its flame's power) | Done |
| 1140.2 | Manson's quench law and one strength from three rated steps (inbox request 1060: A) | Done |
| 1140.3 | Stage 714's shock tests measured again; two claims' numbers moved (inbox questions 1132 and 1141: the user's A) | Done |
| 1140.4 | `round_floors.3`'s known-wrong mark off (it passes) | Done |

## What was wrong

The row's premise (a test tube takes some 225 W on a low flame) was not it. Measured: the tube's 6 mL went in its first
eight seconds as a boil-over, and its steady boil takes some 80 W. What warned of it was the strain of **the heat through
its glass**: some 60 K across a 1.4 mm wall at a steady boil, 7.8 MPa, against Stage 714's strength of 13.5 MPa (DURAN's
100 K rated step taken as a stress at a sudden contact's share, e1 / (e1 + e2)). A rated step is no contact: the makers
rate a quench into water, and what a quench does to a plate's surface depends on how fast its heat leaves, by its
thickness. So the strength read from one rating was too low, and the thin wall's step too small.

## The change

- **Manson's quench law** (S. S. Manson, NACA TN 2933, 1954; `shock::manson`): a plate's surface stress, as a share of
  E α ΔT / (1 − ν), is ψ(Bi) = 1 / (1.5 + 3.25 / Bi − 0.5 e^(−16 / Bi)), Bi = h (t / 2) / k. A water quench's h is one
  calibrated number, 2500 W/(m² K) (`walls.json` `quench_h_w_m2k`; `data/sources.json` "calibrated"): 2000 to 3000 give
  15 to 19 MPa for all three ratings below.
- **One strength from three rated steps** (`walls.json` glass `rated_steps`; `shock::rated_strength`, their mean):
  Corning 7740 160 K at 3.2 mm; SIMAX 175 K at 3 mm and 303 K at 1 mm. At h 2500 they give 17.3 MPa, each within 5 %;
  under BOROFLOAT 33's bending strength of 25 MPa (SCHOTT, DIN 52292) and over EN 1595's design stress of 7 MPa.
  Porcelain keeps its own rating (300 K at 3.2 mm). Soda-lime and fused silica take glass's strength by their own
  stiffness, as before.
- **A liquid's contact is a quench** (`lab_strain.cpp`): its share of the step is (1 − what solids cover) ×
  ψ(Bi) at the ring's own thickness; a solid's stays a sudden contact's. The pour's warning (`warn_pour_shock`) the same,
  at the floor ring's thickness.
- No special case for a test tube (inbox request 1060's condition): its thin wall takes more because Manson's law says so.

## Tests

- `measured:` Manson's law's values (none at Bi 0, all at ∞, 0.21 at 1, 0.434 at 4); the three ratings each within 5 % of
  the strength's own step, the strength 17 MPa within 6 %; soda-lime, fused silica and porcelain at 3.2 mm (Stage 714's
  measured tests replaced, inbox request 1060's condition: measured in the stage).
- Two Stage 714 claims whose numbers follow the law (asked first, inbox questions 1132 and 1141, the user's A):
  - `shock.14`. **Was:** 20 °C water poured into a 100 °C beaker is warned of (80 % of DURAN's rated step) and does not
    crack; at 50 °C nothing is said. **Now:** into a beaker 0.72 of its floor's quench line over the water (some 150 °C)
    it is warned of and does not crack; at 0.45 of it (some 100 °C) nothing is said. The line is worked out in the test
    from `walls.json` and the floor ring's thickness (2.6 mm: some 179 K). My first numbers (200 °C, 63 %) took the side
    wall's 1.1 mm (286 K); measured on the floor, 200 °C was 100 % and cracked, so it went back to the inbox.
  - `shock.10`. **Was:** a beaker with a copper lump, 30 s on the burner, then water poured, cracks exactly when its floor
    was more than 105 K over the water. **Now:** the line is the floor's own quench line, worked out in the test; heated
    90 s (written before its run) its floor is 313 K over the water, past the 179 K line, and it cracks.
- `round_floors.3` (a test tube boiled on each valve, then its flame off: none cracked, none warned): passes; its
  known-wrong mark (inbox question 1020) is off.

## Records

<!-- made after the land of 946 -->
