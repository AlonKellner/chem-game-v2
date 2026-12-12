# TDD 370: model knobs, part 2: the ideal volumes (Stage 370)

The roadmap's T-KNOB-2, part 2 (R-KNOB-1; `docs/roadmap/FEATURE_KNOBS.md` §3-§5,
`docs/roadmap/research/R5_knobs.md` §3.V). It builds on Stage 362's model knobs (`docs/TDD_362_MODEL_KNOBS.md`): a
variant table, the bench's alone, switched between steps.

The user's choices (2026-12-09):

- **The ideal volumes next** (V1-V3), before the instant reactions.
- **V1 and mercury: no exception.** Mercury stops expanding with every other liquid, so a mercury thermometer's
  thread stands still under V1 off. R5 had recommended exempting mercury, or forcing the thermometer to the truth.
- **A switch while a vessel is sealed or pressed: warn, don't refuse.** In the user's words: "Warn about it. In fact,
  in general prefer to not refuse but warn, and let the player decide whether they take the simulation violation or
  not." R5 had said to refuse it.

- **V2 left for a later stage** (2026-12-09, after the sign-off): the shares' run found that V2 off stops five
  experiments with tubes (below, Open). The user chose to land V1 and V3, with V2 left.

**Bit:** a lab with no model knob set is as it was. Every digest, golden record and session is unchanged. The textbook
preset gains V1 and V3, so each experiment's shares, which are measured over that preset's knobs, are measured again.

| Phase | What | Status |
|---|---|---|
| 370.1 | The core: `IdealParts`' volumes, `SolutionDef::capillarity`, read by `liquid_wetting`; `chem_tests.ideal_volumes` | Done |
| 370.2 | The lab: the catalogue's V1-V3 and the presets; the warning; the thermometer's fill and marks by the opened tables; `lab_tests.ideal_volumes` | Done |
| 370.3 | Shares measured again on the runners (all 85, after V2 left and Stage 362 merged); the user's look (signed off 2026-12-09) | Done |
| 370.4 | V2 out of the catalogue: off, a tube's liquid-full slug fails V2 of §18 (the shares' run); the user: land V1 and V3 | Done |

## 1. The core

`SpeciesTable::idealised` gains three parts:

- **V1, `expansion`.** Each Kell density row becomes a constant: its value at 25 C, with no slope. The rows changed
  are the solvent's and every liquid's, mercury's included.
  - `expansion` is then exactly 1 at every temperature, and its slopes are nought.
  - Every molar volume is its 25 C one, and every density stays valid, at its 25 C value.
  - R5 proposed zeroing the rows. A constant is better: a liquid's row must be positive (`species.cpp`'s check), and
    nought means "none known", not "a constant".
- **V2, `compressibility`.** Every compressibility row is nought, the solvent's and each liquid's alike. A liquid with
  no row of its own takes the solvent's, so both must go, or the liquids would still give.
- **V3, `capillarity`.** A flag in `SolutionDef`, true in every table. Off, `liquid_wetting` is nought. A code flag is
  needed because water has no `LiquidDef`, so its wetting is no table row (R5 §1.3).
  - Each liquid's surface tension stays its own. The drops, the bubbles and a meniscus's length go by tension, not by
    the pull.
  - The meniscus's dry angle (`surface.cpp`) is square to the glass too, so the meniscus is drawn flat.

`IdealParts::bits()` gives one bit a part, the store's key in the lab (electrolyte 1, liquids 2, Born 4, expansion 8,
compressibility 16, capillarity 32).

**What stays the table's.** Convection's rows (the solvent's `beta`, which drives a wall's film and a hot floor's
Rayleigh numbers) are left alone. The knob is about volumes. How heat crosses a film is H4 and H5's to idealise. So,
with V1 off, the column's warm layer no longer stands over a cold one (that buoyancy reads the densities), but a wall's
film still convects. This is written into GAME_SPEC §10 "Ideal volumes".

## 2. A switch that breaks the model's law: warned of, never refused

Unlike S1-S3, the volumes enter a sealed cell's energy: its `−T V_c′(T)(P − P_atm)` term, and a pressed cell's
cushion terms (`thermo.hpp`). A switch keeps the cell's energy, so the new model reads it as another temperature. In an
open cell they enter nothing, to the bit.

- **`Lab::Impl::retable(ideal, warn)`.** A person's switch (`knob`, `preset`) passes `warn`.
  - It reads every cell's temperature before the switch, and again after it.
  - For each item whose cells moved by more than a microkelvin (`MOVED_K`), it notes a Warning. The notice names the
    item and the shift, and says how to undo it: "flask: the model's change moved its temperature from 94.70 C by
    -0.00795 K. Its energy is held, and a sealed vessel's volumes are part of it, so the new model reads it as another
    temperature. Switch the knob back to undo it".
  - A load and an open are never warned of: what was made under a model is read by it.
- The check is general: any model knob that moves a temperature is warned of.
  - Since Stage 341 a solution's heat of dilution is in its energy, so S1 moves a solution's temperature too.
    2.5 mol/kg of potassium chloride in an open beaker at 25 C reads 0.63 K colder under S1, and is warned of.
  - Over pure water, S1 moves the temperature by under a microkelvin (water's own ions), so it warns of nothing.
  - S2 and S3 carry no enthalpy of their own: NRTL's tau and Born's dielectric constant are held at every
    temperature.
- The catalogue's `when` for V1 and S1 is "warns", a new word in the schema: any time, with a warning naming each
  vessel whose temperature it moves.
- **How large.** A flask of 100 g of water sealed at 20 C and heated to 94.7 C (209 kPa) moves by −0.0079 K under V1.
  A liquid-full sealed vessel's pressure is MPa, so it moves more, a few hundredths of a kelvin.
- **Kept refused:** a model knob on an item or an area (`model_knob_bench`, Stage 362). That is no simulation the lab
  could take: one world has one table.

## 3. The thermometer

A thermometer's mercury fill (`thermometer_mol`) and the marks printed on it (`marks_of`, cached per glass kind) are
facts of its making. They read the opened tables, whatever the bench's model.

- Otherwise, under V1 off its ice and steam marks would coincide, and the first lab to read them would cache them for
  every lab.
- With V1 off, the thread stands where its 25 C volume puts it, at its 25 C mark. The glass still grows with
  temperature, so it reads about 26 C in ice water and 23 C in hot water.
- `thread_at` takes its table: the opened table's for the marks, the model's for a massless thermometer's reading (H8).

## 4. Tests

- `native/tests/test_ideal_volumes.cpp` (`chem_tests`):
  - V1: every liquid's density is its 25 C value at −23 to 227 C, with no slope; expansion is 1; mercury's molar
    volume is its 25 C one.
  - V2: every compressibility is nought.
  - V3: no pull for any liquid, and tension unchanged.
  - Each part leaves the others' numbers as the table's.
- `native/tests/game/test_ideal_volumes.cpp` (`lab_tests`):
  - The catalogue and the presets, and V2 absent from them.
  - The sealed flask: S1's switch warns of nothing. V1's switch moves the flask, by −0.0079 K, and warns of it, while
    the open beaker stays unmoved to the bit. Switched back, the flask is as it was. The lab runs on, conserving.
  - The brine: S1 off moves an open beaker of 2.5 mol/kg potassium chloride by −0.63 K, warned of; back, as it was.
  - The thermometer with V1 off: 26.3 C in ice water and 23.0 C in hot water. On, it reads 1.3 C and 58.5 C.
  - The capillaries with V3 off: 0.00002 mm of rise, where Jurin's heights are 15, 30 and 59 mm.

## Open

- (Stage 413: closed, `docs/TDD_413_INCOMPRESSIBLE.md`: a thousandth of each compressibility, of constant density.)
  **V2, incompressible liquids, is not yet a knob.** The core makes and tests it (`IdealParts::compressibility`), but
  the lab does not offer it. Off, a tube's slug full of liquid fails: it is a rigid sealed cell with no gas, and its
  only pressure is its liquid's squeeze (`fill_of`'s sealed branch: `Sealed::pressure_at` finds none). The closure
  moves liquid into it as if it gave, and V2 of §18 fires ("rigid cell 15 of 7.11e-08 m^3 holds 7.12e-08 m^3", on the
  capillary bench at its first step).
  - Five experiments stop: capillary, galvanic_cell, manometer, thermometer and torricelli. They are the shares' run's
    subjects of V2 off alone.
  - A sealed vessel's layers, when pressed, stand on a cushion for this (world.hpp, the 5/3 law). A slug has none.
  - The fix: give a liquid-full slug a pressure that does not need its liquid to give (a cushion as the layers' is, or
    the closure holding its volume), or scope V2 to the layers alone, as R5 §3.V (d) wrote it.

- A pressed vessel full of liquid switched under V2 is tested only through the core's numbers; no lab test seals a
  vessel full of liquid.
- The warning names a temperature, not the pressure, which a pressed vessel's switch also moves. The pressure is
  the closure's, which is worked out at the next step.
