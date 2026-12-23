# First year: every experiment, and what is still missing

**Requirements:** R-Y1-1 and R-Y1-2 (`REQUIREMENTS.md`).
**Status:** an audit of main at e4a9352 (GAME_SPEC 0.137.1), and the additions. Statuses refreshed 2026-12-21, at
GAME_SPEC 0.662.0.
**Stage:** 141 (2026-12-02).
**Research**, with ten sources' experiment lists, frequencies and session lengths: `research/R1_curricula.md`.

The user, 2026-12-02:
> "The missing first year experiments must be implemented, but also include any other reasonable experiment that we
> did not include yet, like the reverse osmosis I mentioned".

`docs/CURRICULUM.md` chose the canon (54 experiments). This file is its status, refreshed: CURRICULUM.md's own
status section still describes GAME_SPEC 0.45.0. It also lists the experiments the canon did not hold.

## 1. The canon, experiment by experiment

`data/experiments.json` ships 105 entries. The statuses:
- **Shipped:** a bench and tutorial exist, played in the tests.
- **Partial:** the chemistry and tools exist, but the lesson does not ask for the canon's result.
- **In progress:** another session's stage.
- **Missing:** it needs a stage.

| # | Experiment | Status | Where, or what is missing |
|---|---|---|---|
| 1 | Density; how accurate glassware is | Shipped (Stage 719) | `glassware`: the same 10 mL by a beaker, a cylinder, a burette and a pipette, each read and weighed, each error against its class; an unknown's density by the pipette, checked on the density meter. Replicates wait for T-TOOL-1's noise and R-TOOL-1's statistics (T-Y1-1b) |
| 2 | A standard solution and a dilution series | Shipped | `standard`, `prepare`, `dilution` |
| 3 | Separating a mixture | Shipped | `separate` |
| 4 | Recrystallisation; a solubility curve | Shipped | `solubility` |
| 5 | Simple distillation | Shipped | `demo` |
| 6 | The formula of a hydrate | Shipped | `hydrate` |
| 7 | A carbonate decomposed | Shipped | `carbonate` |
| 8 | Limiting reagent and percent yield | Shipped | `yield` |
| 9 | The empirical formula of magnesium oxide | Shipped | `magnesium_oxide` (Stage 111) |
| 10 | Gravimetric sulfate or chloride | Shipped | `gravimetric` (chloride as AgCl), `sulfate` (sulfate as BaSO₄, Stage 282) |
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
| 24 | Hess's law: CuSO₄'s hydration | Shipped | `solution_heat`: both salts' heats of solution (Stage 344) and, a third report item, the heat of hydration (Stage 673). Hess by MgO stays with T-Y1-2's chemistry (the oxide with an acid) |
| 25 | Enthalpy of combustion | Shipped | `combustion` (Stage 124) |
| 26 | A heating curve; ice's heat of fusion | Shipped | `heating_curve` |
| 27 | Boyle, Charles, Gay-Lussac; absolute zero | Shipped | `boyle`, `charles`, `syringes`, `vacuum` |
| 28 | A gas's molar volume and R | Shipped | `molar_volume`, `hydrogen_volume` |
| 29 | A volatile liquid's molar mass (Dumas) | Shipped | `dumas` |
| 30 | Water's vapour pressure (Clausius–Clapeyron) | Shipped | `vapour` |
| 31 | Graham's law | **Missing** | Needs HCl gas, a tube of cells for diffusion in air, and a Knudsen conductance for effusion (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.7) |
| 32 | Boiling-point elevation | Shipped | `boiling_point` (Stage 282) |
| 33 | Freezing-point depression | Shipped | `freezing_point` |
| 34 | Beer–Lambert | Shipped | `beer` |
| 35 | Supersaturation and a seed | Shipped | `seed` |
| 36 | What sets a rate; order; Ea | Shipped | `rate`, `rates` |
| 37 | First-order decay | Shipped | `crystal_violet` |
| 38 | The iodine clock | Shipped | `iodine_clock` |
| 39 | Crystal violet with hydroxide | Shipped | `crystal_violet` |
| 40 | Peroxide with a catalyst | Shipped | `peroxide` |
| 41 | Thiosulfate and acid (the vanishing cross) | **Missing** | A cloud of grains now scatters by its grains' size and index (Mie's series, two fluxes: Stage 457). Left: sulfur as a species, its slow formation from thiosulfate and acid with a measured rate, its grains' size and index, the bench |
| 42 | Le Chatelier | Shipped | `lechatelier` |
| 43 | Kc of FeSCN²⁺ | Shipped | `kc` |
| 44 | Ksp of Ca(OH)₂; a common ion | Shipped | `ksp` |
| 44b | Ksp of cream of tartar (KHT); a common ion | **Partly** | `cream_of_tartar` (Stage 927, s in water, Ksp and s in 0.05 M KCl unchecked until Stage 951, `cream_of_tartar_crystals_drawn_up`): saturated in water and in 0.05 and 0.10 M KCl, filtered, titrated with NaOH |
| 45 | ΔH and ΔS from a solubility's temperature dependence | Shipped | `entropy` (Stage 673): potassium nitrate's four beakers warmed to their last crystal; ΔH and ΔS by concentration. Its heat reads 13 % over the handbook curve's (T-CORE-16). Borax (B) would be the canon's other route |
| 46 | The activity series | Shipped | `activity_series` |
| 47 | A redox titration | Shipped | `redox_titration` |
| 48 | Galvanic cells; Nernst; a concentration cell | Shipped | `galvanic_cell`, `battery` (Stages 110, 140), and `nernst` (Stage 673): copper's strength by tenfolds in the zinc cell (the fall near 30 mV) and the copper cells' concentration cell |
| 49 | Electrolysis; Faraday's constant | Shipped | `electroplating` (Faraday's constant), `iodide_electrolysis` (Stage 151) |
| 50 | Crystals to a quota | Shipped | `quota` |
| 51 | Alum; the copper–ammonia salt; their analysis | Shipped | `alum`, `ammine` (Stage 130); their analyses, alum's water by heating and the ammine's copper by absorbance (Stage 138) |
| 52 | Water's hardness by EDTA | Shipped | `hardness` |
| 53 | Aspirin, an ester or a soap | **Missing** | Step J. Landed: species by id (Stage 470), a separating funnel (Stage 569), a solute shared between liquids (iodine: Stages 572, 623). `soap` (Stage 605) uses a detergent and makes none. Left: reflux, a melting-point block, and the first organic reactions (T-ORG-4, T-ORG-5; `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §6) |
| 54 | Atomic spectra | Shipped | `spectra`, `flames` |

**Tally:**
- 51 shipped;
- 3 missing (31, 41, 53).

(Stage 282 shipped 10 and 32, and refreshed 48, 49 and 51. Stage 344 gave 24 its report. Stage 673 shipped 24, 45 and 48, Stage 719 shipped 1. The tally stands on 2026-12-22.)

**The canon's curriculum steps:**
- A to I are complete, except G's Graham's law (H's Nernst slope and concentration cell: Stage 673).
- J (two liquids and a first organic) is partial: layers (Stages 99, 127), a separating funnel (Stage 569) and
  extraction (Stages 572, 623) exist; left: reflux, a melting-point block, the first organic reactions.

## 2. Experiments the canon did not hold

Each new experiment is listed with why it belongs and what it needs. The **evidence** column cites the curriculum
survey (R1) or says "the user". "Not seen" means the survey did not find it in a first-year list. That is not proof
of absence: the survey's search budget ran out. The **nearness** column opens with the status (2026-12-21).

| Experiment | Evidence | Needs | Nearness |
|---|---|---|---|
| **Osmosis, reverse osmosis, dialysis** (a thistle-funnel osmometer; an RO cell on a syringe with conductivity on the permeate; a dialysis bag of salt and starch) | The user. Not seen as a first-year lab; osmosis appears as a lecture topic | The membrane partition (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.2). Sucrose exists as a solute (Stage 558) | **Open.** Medium: one core stage |
| **Hess's law by MgO** (Mg + HCl and MgO + HCl give ΔHf of MgO) | Hope College; the classic route | Mg, MgO, HCl and the calorimeter exist; no reaction of MgO with an acid does (`data/reactions.json`) | **Open.** That reaction with a sourced rate, then a bench |
| **Descriptive chemistry of the groups** (alkaline earths by test-tube reactions; halogen displacement) | MSUT, 2 labs | Mg, Ca, Sr, Ba, Cl, Br and I exist. Needs aqueous Br₂ and Cl₂ and their colours | **Partly: Stage 828 (`alkaline_earths`: Mg, Ca, Sr and Ba with sulfate, carbonate and hydroxide, the two trends and an unknown). Left: the halogens' displacement (aqueous Br₂ and Cl₂: Chem's).** |
| **Paper or thin-layer chromatography** of dyes or inks | MSUT; MIT's techniques course | The plate chain or analytic bands (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.3) | **Open.** Medium |
| **Job's method** (continuous variation) for a complex's formula | Common in analytical and general labs | The spectrophotometer, FeSCN²⁺ and copper ammines exist | Shipped (Stage 742): `job`, FeSCN²⁺ by nine mixtures at 460 nm, the middle one made by the pupil; the arms cross at 0.497 |
| **Standard addition** (vitamin C, or a metal by absorbance) | UC Davis 2C | Statistics (`TEACHING.md` §2.1) | Shipped (Stage 803): `standard_addition`, iron(III) by thiocyanate in a sodium nitrate matrix: the external calibration reads 31 % low, standard addition within 2 %; the engine's own activities make the matrix effect. Left: vitamin C, and the statistics (T-TOOL) |
| **An ion-selective electrode; water analysis** (slope near −59 mV per decade) | Truman | Stage 110's electrodes (landed); Nikolsky | **Open.** Medium |
| **A Co(III) complex**: synthesis, isomers, visible spectrum, aquation kinetics | UC Davis 2C (three sessions), Truman, Hope | Co(III) ammines and ethylenediamine, their spectra and kinetics. Isomers can exist (Stage 470) | **Open.** Medium: a chemistry-data stage like Stage 130 |
| **Vanadium's oxidation states by colour** | FSU | V (element 30 of 32) and its four ions' spectra | **Open.** Medium |
| **Oxygen from KClO₃** (and % KClO₃ in a mixture), with MnO₂ as a catalyst | Moorpark | KClO₃, KCl and MnO₂; a solid-state decomposition (`FirstOrder` exists); gas collection exists | **Open.** Near to medium |
| **Ion-exchange titration** | Hope | A resin as a solid exchanging ions (a surface equilibrium) | **Open.** Medium |
| **Caffeine extraction**, liquid–liquid extraction as a technique | FSU; MIT | Caffeine, its share between water and an organic solvent, and the solvent | **Partly: Stages 569, 572 (the separating funnel; extraction, of iodine); left: caffeine.** |
| **A fuel cell, and corrosion** (rusting rate; a sacrificial anode) | The user's ideas from the earlier answer. Not seen in first-year lists | Electrodes that take a gas; iron's oxidation by air (Fe(OH)₂ and Fe(OH)₃ exist). Stage 110 and its follow-ups have landed (a battery is 140) | **Open.** Medium |
| **Nucleation-driven gas release** (soda and a seed of rough solid) | FSU | Henry's law for CO₂ (Stage 64), bubbles (Stage 45), seeds (Stage 66). Missing: water that holds more CO₂ than its equilibrium (today what is over 1 atm bubbles out at once) until a rough solid sets it off | **Open.** Medium: a kernel change |
| **A cloud by adiabatic expansion** | FSU | The bell jar and pump (Stage 101); condensation exists. Needs fog drawn as droplets (Stage 369 draws steam over an open mouth) | **Open.** Medium (the picture) |
| **A metal unknown by density or reactivity** | FSU | The balance, displacement and metals exist. `specific_heat` names an unknown metal by its specific heat | Shipped (Stage 752): `metal_unknown`, two lumps whose densities cannot by themselves tell them from iron, settled by acid (copper: no gas) and iron(II) sulfate (zinc: iron deposited) |
| **A hand warmer** (supersaturated sodium acetate set off by a seed) | Widely used demonstration | Sodium acetate (the bare salt), seeds and the heat of crystallisation exist. Missing: the trihydrate, the crystal a hand warmer makes | **Open.** Near: a species' data and a bench |
| **Henry's law: CO₂ in water against pressure** | Common demonstration | Henry exchange and syringes exist (instant within a cell: §20) | Shipped (Stage 759): `henry`, CO₂ over water in a capped syringe pushed in, P V (less water's vapour) falling against an air control's; k_H 0.0385 from the readings, the engine's 0.0391, Sander's 0.0379. Left (the inbox, question 295): the dissolved CO₂ coming out as the plunger is pulled back, once Henry's exchange has a rate (today instant: a reading, no fizz) |
| **Molecular models, VSEPR** | 4 sources | Not bench chemistry: a study tool on species structure (`TEACHING.md` §2.2). The identity change landed (Stage 470) | **Open.** Medium |
| **Radioactive decay (a simulation)** | One source | Not chemistry the engine models. Not built with the first-year list; the notebook's statistics can serve a decay-counting dataset | **Later:** radioactivity simulated in general, its own track (the user, 2026-12-21; T-RAD) |

## 3. What the missing and new experiments share

- **Bench-only work, about ten experiments:**
  - 1 (density, glassware); done: 10 (sulfate) and 32 (elevation), Stage 282; 24 (hydration's heat), 45 (ΔS) and
    48 (Nernst), Stage 673;
  - Job's method (Stage 742); a metal unknown (Stage 752); Henry's law (Stage 759); and, each needing new chemistry first (§2), the hand warmer (sodium
    acetate's trihydrate), nucleation and soda (a gas held over its equilibrium) and Hess by MgO (the oxide with an
    acid). **All open.**

  They are the cheapest way to close the first year; the editor that suits them exists (T-ED-4, `EDITOR.md`). ROADMAP groups them into one or two stages.
- **One core piece each** (all open):
  - the membrane: osmosis, reverse osmosis and dialysis;
  - gas diffusion along a tube with a Knudsen conductance: Graham;
  - particle scattering in the optics: done for a solid's cloud (Stage 457); left: the vanishing cross's sulfur, and the
    cloud's droplets;
  - the plate chain or bands: chromatography.
- **Waiting on other tracks:**
  - Stage 110 and its follow-ups (110, 139, 140, 151, 155) have landed: 49 is done; 48's Nernst slope, the ISE, the fuel
    cell and corrosion wait on nothing and are open;
  - step J's rest (T-ORG-4, T-ORG-5): 53 and caffeine extraction;
  - the statistics tools: 1 and standard addition.
- **Chemistry-data stages** (all open): the Co(III) complex, vanadium, the group chemistry, KClO₃. These are like Stage
  130: species, measured data and their gates.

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
3. ~~Are the additions in §2 all wanted?~~ **Answered (the user, 2026-12-21):** "Keep all the additions except radioactive
   decay. I do expect radioactivity in general to be simulated further down the road, but it may be at a later stage."
   All other additions stay; radioactivity is T-RAD.
