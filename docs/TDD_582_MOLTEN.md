# TDD 582: molten iodine and molten metals (Stage 582)

T-GEN-2 part 2 (`docs/roadmap/GENERAL_LAWS.md` §3.2); R-GEN-1. GAME_SPEC §8 "A substance's phases". On Stage 575. **In
progress.**

## 1. Why

Stage 532 gave every liquid its solid and its vapour. It left out the other way: a solid with no liquid. Iodine heated past
114 °C, and lead, zinc, magnesium and aluminium past 327, 420, 650 and 660 °C, stay solid in the game, all within a
burner's reach. They waited on a table's eight liquids (`docs/TDD_532_PHASE_SIBLINGS.md` §4), which Stage 575 lifted.

## 2. Scope

**In:**

1. **A solid's liquid, made with the table** (`native/tables/src/phases.cpp`): a solid's row may say `"melts"` (the
   temperature, the heat of fusion, the liquid's density and heat capacity), and its liquid is made as Stage 532 makes a
   liquid's solid: its enthalpy and entropy from those, so it melts exactly there; its freezing and melting by the
   family's law. A listed liquid overrides it.
2. **Each molten liquid a liquid of its own** (`data/liquids.json`): its density, viscosity, heat transport (convection
   and conduction), compressibility and surface tension by temperature, measured. Iodine, lead, zinc, aluminium.
3. **Its look:** a molten metal as mercury is seen (a liquid metal, its own reflectance); molten iodine dark, by its
   own absorption.
4. **The cost:** the built-in table goes from 6 liquid groups to 10, past the 8 held in place (Stage 575). The in-place
   count goes to 12, and what that costs is measured.

**Out:**

| What | Why |
|---|---|
| Molten salts | Ions with no solvent: another model |
| Other metals (tin, copper, iron) | Not in the table as solids yet |
| A metal's vapour | Its boiling point is past a bench's reach (zinc 907 °C is the nearest) |
| Molten magnesium | `magnesium_oxide`'s ribbon goes from 600 °C to 2,808 °C in its flare: molten, it would stop burning, since its reactions (`magnesium_oxidation`, `magnesium_nitridation`) name the solid. It waits for a liquid that takes its solid's surface reactions, a general law of its own (Open) |

## 3. Data (each row in `docs/DATA_SOURCES.md` and `data/sources.json`, a gate test at its source's conditions)

| Liquid | Melts | Fusion | Density, viscosity | Tension | Heat transport |
|---|---|---|---|---|---|
| iodine | | | | | |
| lead | | | | | |
| zinc | | | | | |
| aluminium | | | | | |

## 4. Tests

- Each solid melts at its measured point at one atmosphere, by Clapeyron's slope under pressure, and its heat of fusion
  is taken (a calorimeter's reading).
- Each liquid's density, viscosity and tension at its source's temperatures.
- A crucible of each heated past its point: it melts, flows when poured, freezes again as it cools; every invariant held.
- The experiments that heat them: their readings before and after, for the user's approval where any moves.

## 5. Found

## Open

- **A liquid takes its solid's surface reactions** (molten magnesium waits for it): a reaction listed with a solid
  holds for its molten sibling too, its surface the liquid's own. Proposed as a stage of its own.

- **Walking only the liquid groups a cell holds.** What is kept by liquid is walked whole, a loop of the in-place
  count: its cost grows with the table's groups, not a cell's. Measured on today's 6 groups before the rows went in
  (instructions, `chem_tool pace`, against Stage 575's build):

  | In place | standard | yield | emulsion |
  |---|---|---|---|
  | 16, `Sealed::at` zero-filling each group's record | +0.13 % | +0.29 % | +2.8 % |
  | 16, each record set only where its group holds any | +0.01 % | +0.17 % | +2.7 % |
  | 12, so | −0.05 % | +0.05 % | +1.4 % |

  12 holds the 10 groups with room for two. A walk of the groups present (as `SparseCounts` walks species) is a
  change of its own.

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | Scope; the data surveyed | |
| B | A solid's liquid in the tables | |
| C | The five liquids' rows, sourced and gated | |
| D | The look | |
| E | The cost; the experiments that move; records | |
| F | The user's look | |
