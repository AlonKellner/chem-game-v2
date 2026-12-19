# TDD 582: molten metals (Stage 582)

T-GEN-2 part 2 (`docs/roadmap/GENERAL_LAWS.md` §3.2); R-GEN-1. GAME_SPEC §8 "A substance's phases". On Stage 575. **Signed off
by the user (2026-12-19).**

## 1. Why

Stage 532 gave every liquid its solid and its vapour. It left out the other way: a solid with no liquid. Iodine heated past
114 °C, and lead, zinc, magnesium and aluminium past 327, 420, 650 and 660 °C, stayed solid in the game, all within a
burner's reach. They waited on a table's eight liquids (`docs/TDD_532_PHASE_SIBLINGS.md` §4), which Stage 575 lifted.

## 2. Scope

**In:**

1. **A solid's liquid, made with the table** (`native/tables/src/phases.cpp`): a solid's row may say `"melts"` (the
   temperature, the heat of fusion, the liquid's density and heat capacity), and its liquid is made as Stage 532 makes a
   liquid's solid: its enthalpy and entropy from those, so it melts exactly there; its freezing and melting by the
   family's law. A listed liquid overrides it.
2. **Each molten liquid a liquid of its own** (`data/liquids.json`): its density, viscosity, heat transport (convection
   and conduction), compressibility and surface tension by temperature, measured. Lead, zinc, aluminium.
3. **Its look:** a molten metal as mercury is seen, a liquid metal, by its solid's measured n + ik.
4. **The cost:** the built-in table goes from 6 liquid groups to 9, past the 8 held in place (Stage 575). The in-place
   count goes to 12, and what that costs is measured.

**Out:**

| What | Why |
|---|---|
| Molten salts | Ions with no solvent: another model |
| Other metals (tin, copper, iron) | Not in the table as solids yet |
| A metal's vapour | Its boiling point is past a bench's reach (zinc 907 °C is the nearest) |
| Molten iodine | Its melting, heat, liquid cp (JANAF) and tension (Kim and Chang 1965) are measured; its liquid's density, viscosity and conduction are only in paywalled databases (NIST WTT, DETHERM; Kaiho 2014's chapter unread). The user, 2026-12-19: the metals now, iodine when its rows are found or T-GEN-9 estimates them |
| Molten magnesium | `magnesium_oxide`'s ribbon goes from 600 °C to 2,808 °C in its flare: molten, it would stop burning, since its reactions (`magnesium_oxidation`, `magnesium_nitridation`) name the solid. It waits for a liquid that takes its solid's surface reactions, a general law of its own (Open) |

## 3. Data (`docs/DATA_SOURCES.md` "Molten metals (Stage 582)", `data/sources.json`; `tools/molten_data.py`)

| Liquid | Melts (ITS-90), fusion, cp (JANAF) | Density | Viscosity | Tension | Conduction | Compressibility |
|---|---|---|---|---|---|---|
| lead | 327.462 °C, 4.774 kJ/mol, 30.627 J/mol K | NEA 2015: 11441 − 1.2795 T kg/m³ | NEA: 4.55·10⁻⁴ e^(1069/T) Pa s | NEA: 525.9 − 0.113 T mN/m | NEA: 9.2 + 0.011 T | NEA's sound and the identity: 3.42·10⁻¹¹/Pa |
| zinc | 419.527 °C, 7.322, 31.380 | Assael 2012: 6559 − 0.884 (T − 692.677) | Assael 2012: 10^(−0.3291 + 631.12/T) mPa s | Mills and Su 2006: 789 − 0.21 (T − 693) | Iida and Guthrie: 9.592 + 0.0576 T | Blairs's sound: 2.3·10⁻¹¹ |
| aluminium | 660.323 °C, 10.711, 31.751 | Assael 2006: 2377.23 − 0.311 (T − 933.47) | Assael 2006: 10^(−0.7324 + 803.49/T) | Leitner 2017: 993 − 0.127 T (in air) | Leitner: 33.9 + 0.07892 T − 2.099·10⁻⁵ T² | Blairs's sound: 2.5·10⁻¹¹ |

Each source's equation is written as it is (the density's line in Kell's form exactly; the viscosity at rows 50 K apart
from the melting point, read between them in its logarithm, within 1 %). The isothermal compressibility is the measured
adiabatic one, 1/(ρu²), with T α²/(ρ c_p) added. A row's `melts.density` (the melt's at its point) stands only where
the liquid has no row of its own; with one, its volume at 25 °C is that row's density there, so its density is the
row's at every temperature (a liquid's molar volume is its 25 °C one, scaled by its density's ratio).

## 4. Tests

| What | Where |
|---|---|
| A solid's `"melts"` makes its liquid, melting there with its heat; estimated where the row lacks a density or cp; none where a liquid is listed | `test_phase_family.cpp` "a solid whose row says where it melts has its liquid" |
| What is made stands after all that is listed, eight species and sixteen changes; a set with no estimators makes none | the same file, Stage 532's cases |
| Each metal melts at its ITS-90 point with JANAF's heat; the melt is lighter than its solid | `test_phases.cpp` "measured: each molten metal's solid melts at its fixed point" |
| Density, viscosity, conduction, tension and compressibility at the sources' temperatures, 601 to 1270 K | `test_liquids.cpp` "measured: molten lead is the NEA handbook's" |
| Lead and zinc shot over a burner melt, all of it, and freeze again off the heat; molten aluminium freezes at 660.3 °C; every invariant at every step | `test_molten_lab.cpp` |
| A molten metal's Fresnel reflectance is its solid's measured one at every 20 nm | `test_phase_family.cpp` "a molten metal is seen as a liquid metal" |

## 5. Found

- **A molten metal mixed with water, until it was given pairs.** With no pair to water a liquid mixes with it ideally,
  and a solid metal's melt, made by the family, went into the water: at 80 °C the melt's activity is 0.21 of the solid's
  (ΔG of melting 4.9 kJ/mol), and ideal mixing outweighs that, so 30 g of aluminium under water became "molten aluminium"
  dissolved in it within ten seconds. Three experiments failed so (`specific_heat`'s lump, `alum`'s foil,
  `activity_series`'s zinc), found by the runners' verify and the records' run after the look (the look's report had
  said, too early, that no reading moved). Mercury's own pairs (fitted to its measured solubilities) still sent a trace
  of melt from a solid metal into water, which moved `alum` 0.83 of a resolution. A molten metal and each molecular
  liquid are now apart by design, NRTL's tau 40 both ways: under a quantum of either in the other
  (`docs/DATA_SOURCES.md` "Molten metals", "With the other liquids"). `specific_heat` then reads as recorded to the bit;
  `activity_series` moves by 0.014 of a resolution at most (the molten zinc's family in its tubes changes the steps'
  path, not what is there). Lesson: a liquid made with the table needs its pairs with every liquid it can meet; the
  table's unpaired liquids mix ideally (T-GEN-9).
- **No other reading moved.** The digests did, with the table's size alone: a lab's save holds each cell's amounts and
  each reaction's remainders by the table's count, and its tables' hash (`demo` at its second command: every amount the
  same, every remainder nought, three species and three reactions more). As Stage 539 found, "as whenever a species is
  added". The sessions' records made again: "0 moved, the most by 0 of one".
- **The molten species stand last.** Made first, they took places before Stage 532's solids (`solid_mercury` and the
  rest moved by three); a table grows at its end, so they are made after every other sibling, and their families come
  last too.
- **Over a Bunsen burner,** 5 g of lead shot in the magnesium experiment's crucible is all molten in 60 s, at 594 °C;
  off the heat, all solid in 50 s. Zinc: molten in 150 s, solid in 50 s. **Aluminium does not melt there:** its
  crucible's floor stands at 801 °C, the shot at 473 °C, lid on or off. What lies in a vessel takes its walls' heat by
  contact alone; the walls radiate to the room, not to it (Open). Poured in molten at 700 °C, it freezes holding at
  660.31 °C.
- **The cost**, instructions (`chem_tool pace`) against Stage 575's build, the table with its 9 groups: standard +0.19 %,
  yield +0.23 %, emulsion +1.38 %, iodine clock +0.42 %, each the same state and steps.
- **The data's own generator was stale.** `tools/liquids_data.py --write` drops what Stages 130, 427 and 560 added to
  `data/liquids.json` by hand (the dielectric constants, the excess volumes, the dispersion parts); `tools/molten_data.py`
  writes its rows into the file by id and leaves the rest.
- **The train failed on activity_series's pace** (CI run 50536688388: 1823 steps, its record 1521; the x100 run 1571
  against 1268). Bisected to zinc's freezing family: with molten zinc absent, melting zinc has an affinity without end,
  its step cut to nothing at its balance (Stage 256's `settled_reach`), and that cut marked the cell held short
  (`guide_short_`), so the guide judged the cell by its condensed amounts, not by its rated reactions' drivers. Zinc
  displacing iron in a stirred tube was held to its iron's share: 2035 steps of its 300 s for 1841 with the family inert,
  the same amounts at the end. A reaction whose product is absent and whose balance lies inside its first quantum now
  stands at its balance and holds no cell short (`sim.cpp`): the family active and inert take the same 1841 steps, and
  activity_series is at 1521 again.

## Open

- **What lies in a vessel takes its walls' radiation.** A red-hot crucible's floor at 801 °C holds a bed of shot at
  473 °C: contact alone. Aluminium cannot be melted over a burner until a vessel's walls radiate to its contents as they
  do to the room. It would move `magnesium_oxide` (its ribbon is heated so): a stage of its own.
- **Molten iodine:** its liquid's density, viscosity and conduction from a source (NIST WTT, DETHERM, Kaiho 2014), or
  T-GEN-9's estimates; its look by its own absorption.
- **The metals with each other and with mercury** mix ideally (no pair): lead and zinc in truth separate
  below some 800 °C. Their angle of contact with glass (none: wetting) and the dispersion part
  of their tension (none: all of it) are not measured here.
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
| A | Scope; the data surveyed | done: magnesium out (its burning), iodine out (the user, 2026-12-19) |
| B | A solid's liquid in the tables | done |
| C | The three liquids' rows, sourced and gated | done |
| D | The look | done: by the solid's n + ik |
| E | The cost; the experiments that move; records | done: the molten metals apart from the molecular liquids; every reading within its resolution; the records made again |
| F | The user's look | signed off 2026-12-19 |
