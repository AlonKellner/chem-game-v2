# TDD 362: model knobs, part 1: the ideal solution (Stage 362)

The roadmap's T-KNOB-2, part 1 (R-KNOB-1, R-KNOB-2; `docs/roadmap/FEATURE_KNOBS.md` §3-§5, §7). The user's choices
(2026-12-09):

- start with the ideal solution, S1-S3, not the volumes or the instant reactions;
- model knobs reach the screen as the process knobs do:
  - a "model" tab in the settings and the inspector;
  - held in a published level;
  - usable in a pair's ideal lab;
  - measured by shares;
  - the study aids answering in the lab's model.

**Bit:** a lab with no model knob set is as it was. Every digest, golden record and session is unchanged. The textbook
preset gains S1-S3, so each experiment's shares (measured over that preset's knobs) are measured again.

| Phase | What | Status |
|---|---|---|
| 362.1 | The core: `SpeciesTable::idealised`, `World::set_species`, `Simulation::retable`; `chem_tests.ideal_solution` | Done |
| 362.2 | The lab: the catalogue's S1-S3, the bench's alone, its tables switched; the presets; `lab_tests.model_knobs` | Done |
| 362.3 | The screen: the "model" tab, a model knob in an area's scope the bench's, an item's none | Done |
| 362.4 | Shares measured again on the runners (`make shares-record`): 85 merged, the model's knobs a share in 23; the user's look | Done (signed off 2026-12-09) |

## 1. The core

- `SpeciesTable::idealised(IdealParts)` returns a copy of the table with the chosen parts zeroed:
  - S1, the electrolyte: `a_phi` 0, no `pairs`, `thetas` or `psis`, and `unsymmetrical` off;
  - S2, the liquids: no `liquid_pairs`;
  - S3, Born: `water_dielectric` 0.

  Every other species, ion and number is the table's, index for index. The data model already read each of these
  zeros as "none" (FEATURE_KNOBS §3), so not one function of the property models changes.
- Each part is held at 25 C at every temperature, so neither table carries a heat of mixing that the other lacks.
  Born's dielectric constant is water's at 20 C, held. So the same amounts and energy are the same temperature in
  both, and the model may switch at any time, between steps. (Chem's Stage 341 makes the activities depend on
  temperature. When it lands, its `t_*` and `w_*` terms must be zeroed with their parts, or the heat of dilution
  survives gamma 1.)
- `World::set_species` reads the world by another table with the same species, and touches every cell. So every
  state the simulation keeps by a cell's revision (mixtures, thermal state, at rest) is worked out again.
- `Simulation::retable` sorts the reactions again, as its constructor does: the rated, the equilibria, the dry
  solver, and what each consumes. The reactions come in the same order, so the tallies and remainders keep their
  places.
- `chem_tests.ideal_solution` checks:
  - S1: the solvent's activity is `exp(-M_w Σm)` (to 1e-4, and Raoult's `1 - Σm/55.51` at 0.1 mol/kg), and a salt's
    affinity moves by exactly `2 RT ln 4` from 1 to 4 mol/kg, where the table's does not;
  - S2: water and cyclohexane, half and half, are each at 0.5, where the table splits them, and L1 holds;
  - S3: potassium chloride in 30 % ethanol is as it is in water;
  - a simulation taken to the ideal table and back between steps keeps every amount, its energy and its temperature
    to the bit, every invariant holding;
  - a table of other species is refused.

## 2. The lab

- `data/knobs.json` holds `activity.electrolyte` (S1), `activity.liquids` (S2) and `activity.born` (S3), each of kind
  "model", may change "anytime", and acts on "world". `lab::knobs::is_model`. Their group is "model" (the code's S),
  the fifth tab.
- A model knob is the bench's alone (FEATURE_KNOBS §3, §10 open 1). It is refused on an item or an area, from the
  bench JSON or by the command (`model_knob_bench`), and an item's or an area's preset leaves it to the bench.
- The lab keeps the tables it was opened on (`opened_table`, `opened_reactions`). These are what `Lab::tables()`
  gives, what a save names, what a supply's pattern is built on, and what a lab opened from this one is given.
- It runs on `own_table`, `own_reactions`, its model's tables: `Lab::model_tables()`, `table()` and the invariants.
  `retable(parts)` picks them, from a store shared by a lab and its copies (one table and its reactions remade a
  set of parts, made when first asked), so a world's or a view's pointer to them stays good. Then
  `Simulation::retable` takes the world to them.
- When it happens:
  - at the knob's command;
  - at a load, after the simulation is made;
  - at an open, before the world is built, so a bench opened ideal is built and settled ideal.
- The model is derived state: the bench's `knobs` are saved and digested as before.
- Presets:
  - "ideal solution" (`ideal_solution`) holds S1-S3. The design's K6 joins it later.
  - "textbook ideal" gains them.
- A pair's ideal lab on either preset runs on the ideal tables (`lab_tests.model_knobs`).
- The study aids answer by the model's tables. `Ui`'s `lab_table` and `lab_reactions` read `Lab::model_tables()`: the
  calculator's solubility, the planner.
- `lab_tests.model_knobs` checks:
  - potassium chloride's solubility by the calculator: 4.8 mol/kg on the real tables, gamma's share of that (about
    0.59 of it) on the ideal; its crystals in a stirred beaker dissolve to less;
  - set mid-run by the command, then saved, loaded, one part set on again, and run on: digests equal, every invariant
    holding; set on again, the tables opened on;
  - the refusals;
  - the pair.

## 3. The screen

- Six tabs now: heat, kinetics, mixing, mechanics, model, presets.
  - The settings' tabs start further left (the scope's buttons narrowed).
  - The inspector's are 78 px each.
- In an area's scope, a model knob's row is the bench's ("(bench)"), and a press sets the bench's.
- An area's preset counts as "all off" with its model members left out, and so does its label's match.
- An item's knobs in the inspector show no model knob, and say so on the model's tab.

## 4. Records

- None move: no bench, session, experiment or tutorial sets a model knob.
- The shares do: every experiment not in a pair is measured over the textbook preset's knobs, now three more. So
  `make shares-record` runs on the runners and its result is merged into `data/shares.json` (ctest `shares_drift`).

## Open

- Knob-aware invariants (FEATURE_KNOBS §9): L1 told that S2 is off, and a K0, are later.
- A model knob in an area (a shadow lab for part of the bench) is later.

## After Stage 341 landed (2026-12-09)

Stage 341 put temperature into the activity model. That changed two things here, found when 362's train failed and main
was merged in:

- **S1 left a Debye-Hückel term.** 341's change of A_phi with temperature (`a_phi_slope`, `a_phi_curve`) is added to
  `a_phi`, so zeroing `a_phi` alone left gamma off 1 away from 25 C. S1 now zeroes both, and A_phi's table.
- **A switch moves a solution's temperature.** 341 put the excess enthalpy (the heat of dilution) in a cell's energy.
  The ideal model has none, so the same energy is another temperature: 2 mol/kg of potassium chloride in 20 % ethanol
  at 25 C reads 0.40 K colder under S1-S3. Switched back, it is as it was, to the bit
  (`chem_tests.ideal_solution` holds both). §1's "the model may switch at any time without moving a temperature" no
  longer holds. Stage 370's warning names each item whose temperature a model's switch moves; 370 lands with this
  stage.
- `lab_tests.shares.5`: freezing_point's subjects are nucleation and, with S1 in the textbook preset, the ideal
  electrolyte. The test was written before 362 and held one subject.
- The shares were measured with S1's residual A_phi slope, which is small, as it acts only away from 25 C. Stage 370
  measures every experiment again on the corrected variant.
