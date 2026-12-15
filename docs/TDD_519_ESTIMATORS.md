# TDD 519: what the data lacks, estimated, and how far off it may be (Stage 519)

T-GEN-1 (`docs/roadmap/GENERAL_LAWS.md` §3.2); R-GEN-2, R-GEN-3. GAME_SPEC §4.1 "Estimators".
**In short:** sixteen methods estimate a substance's missing values from what it is made of, and each is scored on the
values the game has measured. Nothing in play reads an estimate, so no digest and no record moves.

## 1. Why

The general laws are to let any substances meet, with or without data. An estimate that nobody has scored is a guess with
a name, so the scores come first. They also say what the later stages may build on an estimate and what they may not.

## 2. What the scores say

The middle error with a value left out, and the root mean square error, which is what an estimate says of itself:

| Value | Method | Rows | Middle | Root mean square |
|---|---|---|---|---|
| A solid's density, g/cm³ | a hydrate's from its dry salt | 5 | 0.17 (7 %) | 0.22 |
| | its ions' volumes | 33 | 0.26 (8 %) | 0.43 |
| Its enthalpy of formation, kJ/mol | a hydrate's from its dry salt | 6 | 16 | 20 |
| | its ions' in water | 34 | 27 | 39 |
| Its entropy, J/(mol K) | a hydrate's from its dry salt | 6 | 12 (4 %) | 13 |
| | by its volume | 34 | 15 (8 %) | 26 |
| Its heat capacity, J/(mol K) | a hydrate's from its dry salt | 5 | 22 (9 %) | 31 |
| | Kopp's rule | 38 | 9 (8 %) | 20 |
| | by its volume | 30 | 22 (15 %) | 34 |
| A gas's enthalpy, kJ/mol | Joback | 4 | 1.4 | 15 |
| Its entropy, J/(mol K) | Joback | 4 | 3 | 51 |
| Its heat capacity, J/(mol K) | Joback | 4 | 14 (11 %) | 16 |
| Its diffusion in air, cm²/s | Fuller | 10 | 0.006 (5 %) | 0.011 |
| A dissolved form's heat capacity, J/(mol K) | its parts' | 13 | 277 | 357 |
| Its volume, cm³/mol | its parts' | 10 | 31 | 40 |
| An ion's diffusion, 10⁻⁹ m²/s | its charge's | 32 | 0.19 (20 %) | 0.34 |

- **An estimated enthalpy does not decide what precipitates.** A salt's solubility product from an estimated enthalpy and
  entropy is off by 3.9 powers of ten in the middle of 28 salts, 8.0 in root mean square and 23.6 at worst
  (brochantite). Silver chloride and barium sulfate come out eleven powers too soluble: they would not precipitate.
  A measured constant has to decide (T-GEN-3's anchors).
- **A hydrate from its dry salt is much better:** 2.4 powers of ten in the middle of six.
- **The sum of parts is low for every dissolved form that was measured,** all 13 heat capacities and all 10 volumes. Where
  charges meet, the water they held is given back, and the rule leaves that out. The game's complexes, EDTA's forms and the
  copper hydroxo ions have their heat capacities by this rule, and the complexes their volumes too. Each entry in
  `data/sources.json` now says so. No value was changed here (Open, 519.a).
- **Joback's scores here are partly the game's own fits.** Ethanol's, acetone's and cyclohexane's vapour rows were fitted to
  their vapour pressures (Stage 108): acetone's heat capacity is 99.37 against a measured 75.02, where Joback gives 74.97.
  Cyclohexane's 30 kJ/mol is the method's own: it has no correction for a six-ring.
- **Thirteen diffusion coefficients read as measured and were not:** ten are a correlation's, three another ion's. They are
  `estimated` now. No value moved.

## 3. The design

- **`chemdata::Estimators`** (`native/tables`) is made from a table set, its sources and `data/estimators.json`. A set does
  not carry it, and no lab makes one. It uses no libm, so every platform gives the same estimates.
- **An order for each quantity.** The first method that applies answers (`best`), and the estimate's error is that
  method's root mean square hold-out error. The hydrate rule comes before Kopp's: on the five hydrates it is off by 31
  J/(mol K) against Kopp's 40, though Kopp's is better over all solids.
- **Kept from a method:** the value it estimates (`Kept::Value`), or the species' whole row (`Kept::Row`), as a substance
  made on demand would have it. A density is then itself an estimate, and what reads it is scored so.
- **Only measured and calibrated values are scored or learned from.** An estimate held to an estimate would look better
  than it is.
- **What a solid is made of** is read from its formula: the fewest of the table's ions whose own formulas stand in it as
  written, with no atom and no charge over. Malachite is copper, carbonate and hydroxide, never a hydroxo complex. An
  oxide has none: no oxide ion is in water.
- **Its ions' shares are learned.** A first guess (0.018 nm³ an atom; the ions' enthalpies in water) and what the other
  salts say it lacks, shared among their ions by least squares. An ion that no other salt has keeps its guess.
- **The record judges only the rows it holds,** to a tenth over its errors. A stage that adds a substance is never
  stopped by it; `chem_tool estimate --check` says that there are rows it does not hold.

**Decided here, not asked:**
- No bake's step yet: the first stage that reads an estimate brings it (T-GEN-2).
- Not built: lattice energy from volume (hundreds of kJ/mol off in a trial, with gas ions' enthalpies from memory, not
  read); optics, liquids' properties, Pitzer's and the liquids' pairs, which go with the stages that read them
  (T-GEN-8 to T-GEN-10).

## 4. Tests

| Test | Holds |
|---|---|
| `test_estimates.cpp` (7) | each law gives its source's worked example; Joback's groups of a molecule, and none where one has no group; a solid's ions and waters; a value moved does not move its own estimate, bit for bit; estimates and choices neither scored nor learned from; what a set lacks, found and filled with its error; a file that is no estimators' refused |
| `estimates_holdout` | each method within a tenth of its record; a record that claims less is refused by the method's name |
| `data_sources` | the new numbers' entries |

## 5. Phases

| Phase | What | State |
|---|---|---|
| 519.1 | The methods read at their sources, tried on the data's rows | Done |
| 519.2 | The estimators, the tool, the record | Done |
| 519.3 | The tests; the entries of estimated values scored | Done |
| 519.4 | The commit gate; the sessions digest for digest | Done |
| 519.5 | The user's sign-off | Done (2026-12-15) |

## Open

- **519.a The complexes' heat capacities and volumes are too low by a known sign.** A correction by the charge that is
  neutralised would move how their constants change with temperature, so it is a change in behaviour (T-GEN-8).
- **519.e A table set is checked before anything could fill it.** A solid that a reaction makes at its surface needs a
  density, so a set without it is refused as it is read. The first stage that fills rows does it ahead of that check.
- **519.b Gas rows to score against.** The vapours' rows are fitted to vapour pressures, so T-GEN-2 needs the measured gas
  values beside them.
- **519.c Joback and Reid's own paper was not read,** nor the published version of Glasser and Jenkins 2016
  (`docs/DATA_SOURCES.md`, "Estimators (Stage 519)").
- **519.d Trouton, Hildebrand and Everett's constant** is 4.4 R in one source and 4.5 R in another: T-GEN-2 reads it at
  its origin.
