# Stage 485: floating and banding (T-SEP-11)

`docs/roadmap/SEPARATION.md` T-SEP-11; GAME_SPEC §6 A settling suspension, Floating and banding; R-SEP-3, R-SEP-6.

The user's choices (2026-12-14):

- **Float + band + column:**
  - light fine grains rise by Stage 316's law, mirrored, so a cream gathers at the surface;
  - each set of grains, and each lump, rests at its isopycnic layer;
  - floating lumps are drawn where they float;
  - the year-1 experiment `density_column`.

  A sol's atmosphere (the Brownian counter-flux, year 3 `atmosphere`) is left to a later stage.
- **Plastic beads:** PP, HDPE, PS, nylon 6,6, PMMA and PET, with sourced densities; a few large beads each, so lumps.
- **Layers of NaCl solutions,** tinted so the bands are seen.

Built on Stages 473 and 476 (the sediment kept as strata, each stratum's own solids), merged once they land. A
stratum's stack is given a base (Solid's suggestion, 2026-12-14): 0 on the floor, the liquid under an interface, the
liquid less the cream's own under the surface.

## Phases

| Phase | What | Status |
|---|---|---|
| 485.1 | Spec (GAME_SPEC §6 Floating and banding, §18 FL1); the plastics' data and sources | In progress |
| 485.2 | The rising set: Kynch's zones mirrored for grains lighter than their liquid; saved | Planned |
| 485.3 | Each set at its band: its bed at its isopycnic interface, its law reading the liquid it crosses; FL1 | Planned |
| 485.4 | The picture: a cream under the surface, lumps where they float (the stack's base) | Planned |
| 485.5 | `density_column` (year 1): its bench, tutorial, golden record; a solid's height read | Planned |
| 485.6 | Records, docs, the user's look | Planned |

## 1. What there was

- **The game's settling (Stage 316, `Lab::Impl::settle`):**
  - It holds one zone set a vessel, for its sinking solids only. A solid lighter than the column's mean liquid is
    skipped ("what floats is no part of what settles"), so a fine light powder never rises.
  - It is counted in `suspended`'s denominator as lying.
- **The kernel (`Simulation::stratify`):**
  - It moves a solid at once into the layer whose liquid is lighter than it while the one under it is denser. In
    layered liquids a solid already rests at its interface, in cells.
  - In one layer, a floating solid and the liquid share the cell.
- **The picture** draws every solid on the floor (TDD 71's Open: ice).

## 2. Data

`docs/DATA_SOURCES.md` "Floating and banding (Stage 485)".

**The plastics' densities** are each chosen within the RSC's, AmesWeb's and LibreTexts' ranges.

**Their heat capacities** come from the ATHAS data bank:
- Gaur and Wunderlich's recommended tables at 298.15 K.
- The crystallinity of HDPE and PP is design.

**Their formation terms** are 0: no reaction names them, as a wall's.

## Open

- A sol's atmosphere (the Brownian counter-flux of fine grains); year 3 `atmosphere`.
- A band inside one layer's profile (a self-formed CsCl gradient's isopycnic band): T-SEP-10.
