# First year: every experiment, and what is still missing

**Requirements:** R-Y1-1 and R-Y1-2 (`REQUIREMENTS.md`).
**Status:** an audit of main at e4a9352 (GAME_SPEC 0.137.1), and the additions.
**Stage:** 141 (2026-12-02).
**Research**, with ten sources' experiment lists, frequencies and session lengths: `research/R1_curricula.md`.

The user, 2026-12-02:
> "The missing first year experiments must be implemented, but also include any other reasonable experiment that we
> did not include yet, like the reverse osmosis I mentioned".

`docs/CURRICULUM.md` chose the canon (54 experiments). This file is its status, refreshed: CURRICULUM.md's own
status section still describes GAME_SPEC 0.45.0. It also lists the experiments the canon did not hold.

## 1. The canon, experiment by experiment

`data/experiments.json` ships 75 entries. The statuses:
- **Shipped:** a bench and tutorial exist, played in the tests.
- **Partial:** the chemistry and tools exist, but the lesson does not ask for the canon's result.
- **In progress:** another session's stage.
- **Missing:** it needs a stage.

| # | Experiment | Status | Where, or what is missing |
|---|---|---|---|
| 1 | Density; how accurate glassware is | **Missing** (bench only) | Balance, glassware tolerances (`mark_ml`) and the notebook exist. Needs a bench and tutorial, and wants the statistics tools (`TEACHING.md` §2.1) |
| 2 | A standard solution and a dilution series | Shipped | `standard`, `prepare`, `dilution` |
| 3 | Separating a mixture | Shipped | `separate` |
| 4 | Recrystallisation; a solubility curve | Shipped | `solubility` |
| 5 | Simple distillation | Shipped | `demo` |
| 6 | The formula of a hydrate | Shipped | `hydrate` |
| 7 | A carbonate decomposed | Shipped | `carbonate` |
| 8 | Limiting reagent and percent yield | Shipped | `yield` |
| 9 | The empirical formula of magnesium oxide | Shipped | `magnesium_oxide` (Stage 111) |
| 10 | Gravimetric sulfate or chloride | **Partial** | `gravimetric` is chloride (AgCl). Sulfate as BaSO₄ needs a bench and tutorial; BaSO₄ and BaCl₂ exist |
| 11 | The copper cycle | Shipped | `copper_cycle` |
| 12 | Kinds of reaction; qualitative analysis; flame tests | Shipped | `qualitative`, `flames`, `precipitate`, `fizz` |
| 13 | A strong acid's titration curve | Shipped | `titration`, `titration_curve` |
| 14 | Sodium hydroxide standardised against KHP | Shipped | `standardise` |
| 15 | Vinegar; a weak acid's curve | Shipped | `vinegar` |
| 16 | A polyprotic acid or carbonate: two endpoints | Shipped | `carbonate_curve` (the first endpoint at pH 8.67 against 8.34: `docs/TDD_65_TITRATIONS.md` Open) |
| 17 | A buffer and its capacity | Shipped | `buffer` |
| 18 | Salts' pH; an indicator's pKa | Shipped | `salts_ph` |
| 19 | An antacid by back titration | Shipped | `antacid` |
| 20 | Conductivity; a conductometric titration | Shipped | `conductivity` |
| 21 | A calorimeter's constant; a metal's specific heat | Shipped | `calorimeter`, `specific_heat` |
| 22 | Enthalpy of neutralisation | Shipped | `calorimeter` (heat of dilution not modelled: §20) |
| 23 | Enthalpy of solution | Shipped | `solution_heat` |
| 24 | Hess's law: CuSO₄'s hydration | **Partial** | `solution_heat` dissolves both salts, but has no report (only results and a goal), so nothing asks for the heat of hydration. Needs a report, or a Hess experiment (see §2: MgO) |
| 25 | Enthalpy of combustion | Shipped | `combustion` (Stage 124) |
| 26 | A heating curve; ice's heat of fusion | Shipped | `heating_curve` |
| 27 | Boyle, Charles, Gay-Lussac; absolute zero | Shipped | `boyle`, `charles`, `syringes`, `vacuum` |
| 28 | A gas's molar volume and R | Shipped | `molar_volume`, `hydrogen_volume` |
| 29 | A volatile liquid's molar mass (Dumas) | Shipped | `dumas` |
| 30 | Water's vapour pressure (Clausius–Clapeyron) | Shipped | `vapour` |
| 31 | Graham's law | **Missing** | HCl gas, a tube of cells for diffusion in air, and a Knudsen conductance for effusion (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.7) |
| 32 | Boiling-point elevation | **Missing** (bench only) | The physics is modelled (§8); no experiment asks for the ebullioscopic constant |
| 33 | Freezing-point depression | Shipped | `freezing_point` |
| 34 | Beer–Lambert | Shipped | `beer` |
| 35 | Supersaturation and a seed | Shipped | `seed` |
| 36 | What sets a rate; order; Ea | Shipped | `rate`, `rates` |
| 37 | First-order decay | Shipped | `crystal_violet` |
| 38 | The iodine clock | Shipped | `iodine_clock` |
| 39 | Crystal violet with hydroxide | Shipped | `crystal_violet` |
| 40 | Peroxide with a catalyst | Shipped | `peroxide` |
| 41 | Thiosulfate and acid (the vanishing cross) | **Missing** | The colloidal sulfur's scattering is not modelled (`docs/TDD_87_SOLUTION_KINETICS.md` Open). Needs scattering by fine particles in the optics, or a turbidity readout |
| 42 | Le Chatelier | Shipped | `lechatelier` |
| 43 | Kc of FeSCN²⁺ | Shipped | `kc` |
| 44 | Ksp of Ca(OH)₂; a common ion | Shipped | `ksp` |
| 45 | ΔH and ΔS from a solubility's temperature dependence | **Partial** | `solubility` asks for the heat of solution from its curve, not ΔS. Needs a report step. Borax (B) would be the canon's other route |
| 46 | The activity series | Shipped | `activity_series` |
| 47 | A redox titration | Shipped | `redox_titration` |
| 48 | Galvanic cells; Nernst; a concentration cell | **In progress** | Stage 110 (chem-game-v2-8d): `conduct`, Butler–Volmer, the bridge |
| 49 | Electrolysis; Faraday's constant | **In progress** | Stages 110 and 139 (chem-game-v2-8d); a battery in 140 |
| 50 | Crystals to a quota | Shipped | `quota` |
| 51 | Alum; the copper–ammonia salt; their analysis | **In progress** | `alum`, `ammine` (Stage 130) ship the preparations; their analyses (alum's water by heating, the ammine's copper by absorbance) are Stage 138, chem-game-v2-67's |
| 52 | Water's hardness by EDTA | Shipped | `hardness` |
| 53 | Aspirin, an ester or a soap | **Missing** | Step J: a solute shared between liquids, a separating funnel, reflux, a melting-point block, and the first organic reactions. Blocked by species identity (`UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §2) |
| 54 | Atomic spectra | Shipped | `spectra`, `flames` |

**Tally:**
- 43 shipped;
- 3 partial (10, 24, 45);
- 3 in progress (48, 49, 51);
- 5 missing (1, 31, 32, 41, 53).

**The canon's curriculum steps:**
- A to I are complete, except H (in progress) and G's Graham's law.
- J (two liquids and a first organic) is partial: layers exist (Stages 99, 127), but no extraction.

## 2. Experiments the canon did not hold

Each new experiment is listed with why it belongs and what it needs. The **evidence** column cites the curriculum
survey (R1) or says "the user". "Not seen" means the survey did not find it in a first-year list. That is not proof
of absence: the survey's search budget ran out.

| Experiment | Evidence | Needs | Nearness |
|---|---|---|---|
| **Osmosis, reverse osmosis, dialysis** (a thistle-funnel osmometer; an RO cell on a syringe with conductivity on the permeate; a dialysis bag of salt and starch) | The user. Not seen as a first-year lab; osmosis appears as a lecture topic | The membrane partition and sucrose (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.2) | Medium: one core stage |
| **Hess's law by MgO** (Mg + HCl and MgO + HCl give ΔHf of MgO) | Hope College; the classic route | Mg, MgO, HCl and the calorimeter all exist | **Near**: a bench |
| **Descriptive chemistry of the groups** (alkaline earths by test-tube reactions; halogen displacement) | MSUT, 2 labs | Mg, Ca, Sr, Ba, Cl, Br and I exist. Needs aqueous Br₂ and Cl₂ and their colours | Near to medium |
| **Paper or thin-layer chromatography** of dyes or inks | MSUT; MIT's techniques course | The plate chain or analytic bands (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.3) | Medium |
| **Job's method** (continuous variation) for a complex's formula | Common in analytical and general labs | The spectrophotometer, FeSCN²⁺ and copper ammines exist | **Near**: a bench |
| **Standard addition** (vitamin C, or a metal by absorbance) | UC Davis 2C | Statistics (`TEACHING.md` §2.1) | Near, after the tools |
| **An ion-selective electrode; water analysis** (slope near −59 mV per decade) | Truman | Stage 110's electrodes; Nikolsky | After Stage 110 |
| **A Co(III) complex**: synthesis, isomers, visible spectrum, aquation kinetics | UC Davis 2C (three sessions), Truman, Hope | Co(III) ammines and ethylenediamine, their spectra and kinetics | Medium: a chemistry-data stage like Stage 130 |
| **Vanadium's oxidation states by colour** | FSU | V (element 29 of 32) and its four ions' spectra | Medium |
| **Oxygen from KClO₃** (and % KClO₃ in a mixture), with MnO₂ as a catalyst | Moorpark | KClO₃, KCl and MnO₂; a solid-state decomposition (`FirstOrder` exists); gas collection exists | Near to medium |
| **Ion-exchange titration** | Hope | A resin as a solid exchanging ions (a surface equilibrium) | Medium |
| **Caffeine extraction**, liquid–liquid extraction as a technique | FSU; MIT | Step J's partition; the organic identity change | After step J |
| **A fuel cell, and corrosion** (rusting rate; a sacrificial anode) | The user's ideas from the earlier answer. Not seen in first-year lists | Stage 110 and its follow-ups (a battery is 140); iron's oxidation by air (Fe(OH)₂ and Fe(OH)₃ exist) | After Stage 110 |
| **Nucleation-driven gas release** (soda and a seed of rough solid) | FSU | Henry's law for CO₂ (Stage 64), bubbles (Stage 45), seeds (Stage 66) | **Near** |
| **A cloud by adiabatic expansion** | FSU | The bell jar and pump (Stage 101); condensation exists. Needs fog drawn as droplets (scattering, as for 41) | Medium (the picture) |
| **A metal unknown by density or reactivity** | FSU | The balance, displacement and metals exist | **Near**: a bench |
| **A hand warmer** (supersaturated sodium acetate set off by a seed) | Widely used demonstration | Sodium acetate, seeds and the heat of crystallisation exist | **Near**: a bench |
| **Henry's law: CO₂ in water against pressure** | Common demonstration | Henry exchange and syringes exist (instant within a cell: §20) | Near |
| **Molecular models, VSEPR** | 4 sources | Not bench chemistry: a study tool on species structure, after the identity change (`TEACHING.md` §2.2) | After the identity change |
| **Radioactive decay (a simulation)** | One source | Not chemistry the engine models. **Out of scope**; the notebook's statistics can serve a decay-counting dataset if ever wanted | Out of scope |

## 3. What the missing and new experiments share

- **Bench-only work, about ten experiments:**
  - 1 (density, glassware), 10 (sulfate), 24 (hydration's heat, or Hess by MgO), 32 (elevation), 45 (ΔS);
  - Job's method, a metal unknown, the hand warmer, nucleation and soda, Henry's law.

  These need no new chemistry. They are the cheapest way to close the first year and suit the editor once it exists
  (`EDITOR.md`). ROADMAP groups them into one or two stages.
- **One core piece each:**
  - the membrane: osmosis, reverse osmosis and dialysis;
  - gas diffusion along a tube with a Knudsen conductance: Graham;
  - particle scattering in the optics: the vanishing cross and the cloud. This is renderer work;
  - the plate chain or bands: chromatography.
- **Waiting on other tracks:**
  - Stage 110 and its follow-ups: 48, 49, the ISE, the fuel cell and corrosion;
  - step J and the organic identity: 53 and caffeine extraction;
  - the statistics tools: 1 and standard addition.
- **Chemistry-data stages:** the Co(III) complex, vanadium, the group chemistry, KClO₃. These are like Stage 130:
  species, measured data and their gates.

## 4. Rules every new experiment follows

From `docs/CURRICULUM.md` and `docs/EXPERIMENTS_ROADMAP.md`:
- data before code;
- studies before tutorials;
- invariants before examples;
- every experiment played to its end: strict, at a person's pace, and free (`native/tests/game/test_experiments.cpp`);
- every number in `data/sources.json`, and each measured value gated at its source's conditions.

A report names the student's value, the textbook's ideal, the simulation's truth, and why they differ. With the
feature knobs it also gives each reason's measured share (`FEATURE_KNOBS.md` §6).

## 5. Open: questions for the user

1. Should the bench-only experiments wait for the editor and be authored with it, as its first real use? Or be
   written as JSON now?
2. Is the vanishing cross (41) worth particle scattering in the optics, or acceptable as a turbidity readout?
3. Are the additions in §2 all wanted, or should some be cut? In particular: radioactivity (proposed out of scope),
   vanadium, ion exchange and KClO₃.
