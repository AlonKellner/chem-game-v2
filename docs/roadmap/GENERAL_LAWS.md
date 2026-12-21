# The general laws: any combination, with or without data (T-GEN)

**Stage:** 466 (2026-12-14), docs only. The user asked for the track and approved its plan on 2026-12-14. Each
stage's scope is still the user's when it is taken. Requirements: `REQUIREMENTS.md`, R-GEN-1 to R-GEN-4 (source U8).
Stages: `ROADMAP.md`, T-GEN-1 to T-GEN-13, on the foundations T-FND-1 to T-FND-7 it shares with `PACKS.md`.

§2 describes main at 43d2fd9b (GAME_SPEC 0.461.0), before any of it was built; what has landed since is in §5's rows.

## 1. The ask

The user, 2026-12-14:

> This game has an incredible amount of details, many of which could change and depend on publicly available data,
> and lots of things might be entirely incorrect. However, I want this game to be a realistic sandbox with open
> extensibility. [...] There should be generalized mechanisms which allow any situation to be simulated, even if
> there was no data about it, any combination of materials should be simulated reasonably, according to generalized
> rules of chemistry, not just per reaction fitted data. Fitted data and sources should still be the source of
> truth, but generalized mechanisms should make sure that when there's no data available - things still behave
> realistically.

The second half of the ask (the game as an engine and what is added to it) is `PACKS.md`.

**What this answers.** Two questions the roadmap set had left open (`README.md`, questions 9 and 26): estimated
thermodynamics are allowed, as a declared class under every measured value; a pack's physics may be authored and
unverified, and says so.

## 2. What the game holds (main at 43d2fd9b)

- **Equilibria are already general in form.** Every equilibrium constant, heat of reaction and electrode potential
  is derived from the species' formation enthalpy, entropy and heat capacity (GAME_SPEC principle 3;
  `chem/thermo.hpp`, `circuit.cpp`'s `electron_gibbs`). Nothing stores a K per reaction. Water's ionisation is the one
  exception, a parameter of the solution model.
- **Many entropies were fitted by hand to a measured constant** (a precipitate's "set so that its solubility
  product is MINTEQ v4's"). The mechanism below, anchors, is that practice declared.
- **Reactions are listed one by one.** `data/reactions.json` holds 144: 91 fast equilibria, 41 by the surface law,
  8 first order, 3 in solution, 1 in a gas. None is generated from a rule. A reaction with no kinetics does not run.
- **Where nothing is listed, nothing happens.** Aluminium in a copper solution does not react. Silver and iodide,
  barium and chromate, calcium and phosphate stay dissolved together: their solids are not species. A gas dissolves
  only where its dissolution is listed (carbon dioxide's and ammonia's).
- **A missing property has an ad hoc default:**

  | Missing | What happens today |
  |---|---|
  | A liquid's own rows | "grows and flows as water does" |
  | An ion's diffusion coefficient | it "puts no limit on transport", and conducts nothing |
  | A dissolved species' volume | it takes no room |
  | A Pitzer pair | Debye and Hückel's term alone |
  | A liquid pair | ideal, and miscible; two liquids part only where their pair is flagged `splits` |
  | A Born radius | 3.0 Å |
  | A liquid's vapour | it never evaporates |
  | A liquid's refractive index | it "is not weighed" |
  | A solid's spectrum | grey, 0.5 |
  | A species' thermodynamics | it "cannot be in a cell that has a temperature" |

- **No class for an estimate.** `data/sources.json` holds 451 entries: 219 measured, 139 design, 93 calibrated
  (`tools/check_sources.py`). Some rows borrow another species' values and say so (the ammine sulfates take copper
  sulfate's Pitzer pair).
- **The core names almost no species.** It uses no generated id. It names water (liquid 0, the molality's solvent),
  `"H+1"` and `"OH-1"` (pH), and hydrogen (the electron's reference).
- **The core can build tables in play** (`SpeciesTable::make`, `Reaction::make`, `Simulation(World, reactions)`), and
  a lab is opened on its own tables (`lab::Tables`, Stage 148). There is no loader: `chem_datagen` embeds the tables
  at build.

## 3. The conception

**The general laws fill tables; they are not a second set of laws.** Every equilibrium comes from one table, so a
fallback that fills the table is consistent for free: the second law, the phase rule and every invariant hold over
estimated rows as they do over measured ones.

### 3.1 A resolution chain per value

Each value the simulation reads is resolved once, in this order:

1. a pack's declared patch (`PACKS.md` §4);
2. a measured value;
3. a calibrated value;
4. an estimate, by its estimators in their order;
5. the engine's ideal default (an activity coefficient of one, ideal mixing, no interaction).

Each resolved value carries its provenance: its class, its source, the pack that supplied it and, for an estimate,
its method and expected error. The trust page, the about cards and the inspector show it. `data/sources.json` gains
the class `estimated` (a method, its parameters' source, its expected error).

### 3.2 Estimators

An estimator fills a species' missing rows from its descriptors: its formula, charge and phase, the ions it is made
of, its structure (`smiles` and groups, T-FND-1).

**The methods named are candidates.** Each is read at its primary source, given its row in `docs/DATA_SOURCES.md`
and held to that source's own worked values, at the stage that takes it.

| Missing | Candidate estimator | Scored against |
|---|---|---|
| An ionic solid's formation enthalpy, entropy, heat capacity, density | Volume-based thermodynamics (Glasser and Jenkins): lattice energy and entropy from the formula unit's volume; Neumann and Kopp's rule; the hydrate difference rule | the 52 solids' rows; the solubility rules |
| A molecule's formation enthalpy, entropy, heat capacity | Group contribution (Joback; Constantinou and Gani; Benson) | the measured molecules; `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §3 gives their errors |
| A species' other phases (a liquid's vapour and solid) | Trouton, Hildebrand and Everett's entropy of vaporization; Walden's rule of fusion; Kopp's rule | the six measured vaporizations |
| A gas's diffusion in air | Fuller, Schettler and Giddings | the 12 gases' rows |
| An ion's diffusion coefficient | Stokes and Einstein with a hydrated radius by charge and size | the 50 ions' rows |
| An ion's volume, its Born radius | by size and charge | measured volumes (Krumgalz, Pogorelsky and Pitzer 1996) |
| A Pitzer pair | Bromley's ion contributions, then Debye and Hückel | the 68 pairs |
| A liquid pair | UNIFAC, or regular solution from estimated solubility parameters, in NRTL's form | the 12 pairs |
| A liquid's viscosity, tension, density, conductivity | per-liquid correlations | the six liquids' rows |
| A refractive index | molar refractions in Stage 460's model (solids too) | the indices held |
| A solid's colour | its ions' spectra; a powder by Stage 457's `mie::wet_reflectance`; three classes (translucent, opaque, metal) | the 80 media |
| An electrode couple's kinetics | an exchange current by class, a transfer coefficient of one half | the 7 couples on 3 materials |

- **Every estimator is scored before it is used.** It is run on the species that have measured rows, each left out
  in turn, and its errors are kept (`bench/estimates/`, ctest `estimates_holdout`, a ratchet). An estimate's
  expected error is that score.
- **What the scores say** (Stage 519, `docs/TDD_519_ESTIMATORS.md`; the middle error, each row left out):

  | Taken | Error | So |
  |---|---|---|
  | A hydrate from its dry salt | 16 kJ/mol, 12 J/(mol K), 7 % in density | good enough to say which hydrate there is, not at which humidity |
  | A salt from its ions | 27 kJ/mol, 8 % in density and in entropy | its solubility off by four powers of ten: **T-GEN-3's anchors decide precipitation, and T-GEN-4 generates no solid on an estimate alone** |
  | Kopp's rule | 8 % | good enough |
  | Joback's groups | 1 kJ/mol on three molecules, 30 on cyclohexane | a ring needs a correction; three of the four vapours' rows are fitted to vapour pressures, so T-GEN-2 scores against measured gas rows |
  | Fuller's diffusion | 5 % | good enough |
  | A dissolved form as its parts | 277 J/(mol K) and 31 cm³/mol too low, every one | T-GEN-8 owes it what a charge's neutralisation gives back |
  | An ion's diffusion by its charge | 20 % | T-GEN-8 may do better by size |

- **Estimates of phase siblings.** A species gets its other phases on demand: any liquid evaporates, boils and
  freezes. A generated vapour is given only where its saturation holds at a cold wall, since Stage 441's dew reads it
  down to −20 °C.
- **Solids on demand.** Any cation with any anion, with waters, can be a species. It carries a density, an index and
  a crystal habit; its grain and its settling are the lab's own defaults.

### 3.3 Reaction families

A family generates the reactions of one kind over the species there are. A listed reaction with fitted kinetics
overrides its generated twin (the same equation). A product the table lacks is made as a species with estimated
rows and an id from its structure, so a save names it the same way on every machine.

| Family | Generates | By default | Listed today |
|---|---|---|---|
| Dissolution and precipitation | every cation with every anion, with waters, against its ions | the surface law: dissolution limited by transport, a first crystal's barrier from an estimated interfacial tension | 21 dissolutions, 18 crystallizations, 14 precipitations |
| Proton transfer | an acid, its base and a proton | a fast equilibrium | 27 |
| Gas dissolution | a gas and its dissolved form | fast at the surface | 2 |
| Phase change | a species' phases, at a surface and on a wall | as Stages 425 and 441 have them | 8 |
| Complexes | a metal with a ligand, **only where a measured constant anchors it** | fast | 24 |
| Redox | any two couples: in solution, at an electrode, and on a metal's surface in a solution (a mixed potential: both couples on one surface) | Butler and Volmer's law with default exchange currents | 10 displacements (design: a prefactor of 1000), 4 metals in acid or base, 7 couples |
| Thermal decomposition | a carbonate, a hydroxide, a hydrate losing its gas | first order, its barrier from the reaction's heat (Bell, Evans and Polanyi) | 9 |
| Combustion | a fuel with oxygen | the gas law, with ignition | 4 |

- **A family's default rate is an estimate and says so.** Where no family covers a pair, no reaction runs, and the
  trust page says that none covers it.
- **Candidates are screened, not solved.** The solver tests a candidate solid by a cheap ideal bound first and keeps,
  per cell, the set of what is present or near saturation. A solid at nought is not an unknown of any solve.
- **A margin for an estimate's error.** A generated solid is a candidate only where its saturation exceeds its
  estimate's own uncertainty. An error of the wrong sign would otherwise make a solid that should not form: a new
  phase in a record, not a small drift.
- **Rates against the equilibria that refill them.** Generated precipitations in buffered and complexed solutions
  repeat alum's pattern (Stage 132, Stage 450). T-GEN-5 stands on Stage 463's mechanism (a rated reaction held short
  goes on through the fast equilibrium that makes what it consumes) and on T-CORE-7's rated step.
- **A notice is judged by the second,** not by an amount a step: a generated reaction near its balance would
  flicker "started" and "stopped" at long steps.

### 3.4 Anchors

A measured constant (a solubility product, an acid's constant, a complex's stability) attached to a reaction
adjusts only estimated rows so that the table gives it. A measured row is never moved. Two anchors that cannot both
hold are an error at the bake.

Each anchor is fetched data: it has its `DATA_SOURCES.md` row and a gate at its source's conditions, and every golden
record is checked with it. The official tables' hand-fitted entropies stay as they are written: they were fitted
together with the solution model's parameters, and an anchor serves the species whose rows are estimates.

### 3.5 At the bake, never in play

Estimators, families, anchors and the components of the reaction set (`chem/components.hpp`, Stage 150) run when a
set of packs is baked (`PACKS.md` §4): at build for what is bundled, once and cached for what a player adds. The
bake uses the core's own arithmetic, so its tables are the same bits on every platform. A step reads tables; it
never estimates.

### 3.6 "Reasonable" is measured

- **The hold-out** (§3.2): each estimator's error on what is measured.
- **Oracles.** Qualitative rules are test oracles, never inputs: the solubility rules, the activity series, acids'
  strengths, gas from a carbonate in acid, flame colours. The share each family gets right is held by a ratchet.
- **The any-combination survey** (`chem_tool mix-survey`): random sets of substances, vessels, heat and electrodes.
  Every invariant holds, the solver ends within its rounds, no reading is not a number, the pace holds.
- **The blind survey.** Each experiment played with its material packs' knobs off (`PACKS.md` §5): the general laws
  alone. Its table, reading by reading, is the general laws' published quality.

## 4. Reused, not rebuilt

- `SpeciesTable::make` and `Reaction::make` refuse what does not balance, in play as at build.
- `chem/components.hpp` derives what a reaction set conserves (Stage 150).
- A bench's per-reaction law (rated, instant, inert; Stage 386) is how a level turns a generated reaction off.
- `SpeciesTable::idealised()` and Stage 362's variant table are the chain's last link and how a knob re-resolves it.
- The shadow lab (Stage 300) shows the general laws beside the fitted ones; the trust page (Stage 223) lists what
  is estimated; the conservation sweep (`CHEM_SWEEP_WORLDS`) is the any-combination survey's base.
- Stage 425's and 441's wall pairs, Stage 457's `mie` and Stage 460's index model are the mechanisms the optics and
  deposit defaults fill, not rivals to them.

## 5. The stages

**Bit:** every digest stays. **Δ:** readings move, shown result by result for the user's approval. The foundations
(T-FND) are in `PACKS.md` §9. The G stages land one family at a time, each with its table of readings and its pace
on alum and the bell jar, the two slowest experiments.

| Label | Scope | Bit/Δ | Size | Needs |
|---|---|---|---|---|
| T-GEN-1 | **Estimators and their hold-out:** the interface, the bake's step, `chem_tool estimate`, the score kept and held. None used in play yet. **Stage 519:** the methods below that are scored; a bake's step comes with the first stage that reads one (T-GEN-2). **Done: Stage 519** | Bit | M | T-FND-3 |
| T-GEN-2 | **Phase siblings and molecular thermodynamics:** a species' other phases on demand; any liquid evaporates, boils and freezes; a vapour pair only where its saturation holds at a cold wall. **Stage 532** (`docs/TDD_532_PHASE_SIBLINGS.md`): a liquid's solid and vapour, made with the table. **Stage 582** (`docs/TDD_582_MOLTEN.md`): a solid's liquid from its row's `"melts"`; lead, zinc and aluminium, each a liquid of its own; iodine waits for a measured liquid (or T-GEN-9's estimates), magnesium for a liquid that takes its solid's surface reactions. **Stage 589** (`docs/TDD_589_WHAT_LIES_IN_A_VESSEL.md`): what lies in a vessel takes its walls' heat, so aluminium melts over a burner. **Partly: Stages 532, 582, 589; left: molten iodine and magnesium** | Δ where a sibling was missing | L | T-GEN-1 |
| T-GEN-3 | **Ionic solids on demand,** with density, index and habit; anchors, each gated. **Stage 539** (`docs/TDD_539_SALTS_ON_DEMAND.md`): a salt is its formula, density and measured solubility, its thermochemistry and its precipitation made with the table; 23 salts. A salt with no measured constant is T-GEN-4's. **Partly: Stage 539, and 45 soluble salts by Stage 563; left: a made salt's index and habit** | Δ | L | T-GEN-1, T-FND-5 |
| T-GEN-4 | **Families I, the fast network:** dissolution and precipitation, proton transfer, a molecule dissolving. **Stage 563** (`docs/TDD_563_FAMILIES.md`): 45 soluble salts by their measured solubility, iodine, six metals' hydrolysis, each a short row; listed reactions override. No solid on an estimate alone, so §3.3's margin is not needed; the air dissolved in water is a stage of its own. **Partly: Stage 563; left: the air dissolved in water; the soluble salts with no curve read yet (its TDD's Open)** | Δ | L | T-GEN-3, T-FND-6; T-LIQ-20 if taken |
| T-GEN-5 | **Families II, default kinetics:** dissolution by transport, nucleation from an estimated tension, decompositions by their heat. **Open** (Stage 574 put the rate laws behind one interface for it) | Δ | L | T-GEN-4; Stage 463, T-CORE-6's rest, T-CORE-7's rated step |
| T-GEN-6 | **Redox generalized:** couples between oxidation states, a metal in a solution as a mixed potential (solved only where a metal's surface is in the cell) in place of the ten design displacements. **Open** | Δ | L | T-GEN-4 |
| T-GEN-7 | **Combustion:** a fuel role, any fuel with oxygen, ignition; methane and the spirit burner's fuel as species (with T-BURN). **Partly: Stages 514, 565 (methane, propane, butane, methanol and propan-2-ol as species, each one's burning a listed reaction); left: the fuel role, any fuel with oxygen** | Δ | M | T-GEN-2 |
| T-GEN-8 | **Solutions without pair data:** the specific pair, then ion contributions, then Debye and Hückel; an ion's diffusion, volume and Born radius, the volumes gated on measured ones. **Open** (Stage 552 put the activity models behind one interface; Stage 519 scored an ion's diffusion by its charge, not used in play) | Δ, small | M | T-FND-6, T-GEN-1 |
| T-GEN-9 | **Liquids without pair data:** an estimated pair in NRTL's form; `splits` replaced by the solver's stability test, "apart" kept as the strata's flag; a liquid's own rows estimated; a solute shared between layers (with T-ORG-4 and T-ORG-5). **Partly: Stage 572 (a solute shared between two liquids: iodine); left: the estimated pair, the stability test in place of `splits`, a liquid's own rows estimated** | Δ | L | T-FND-6, T-GEN-2 |
| T-GEN-10 | **Optics defaults:** the molar refractions Stage 460's model lacks; a salt's colour from its ions'; a powder by Stage 457's law in three classes; an index that follows composition moves a body's shape key only where the picture would move. **Open** | Δ, the picture | M | T-FND-2; Stages 457 and 460 landed |
| T-GEN-11 | **The any-combination gate:** the survey, the oracles' scores, the blind survey. It starts with T-GEN-4 and grows with each stage; on dispatch and nightly, never per land. **Open** | Bit | M | T-GEN-4 (the blind survey: T-PACK-7) |
| T-GEN-12 | **The player's side:** generated names; an "estimated" mark with method and error in readouts, about cards, the inspector and the trust page; a level's rule `chemistry: measured_only`; "a new substance by formula" in the author mode (T-ED-6's fictional reagents, now estimated). **Partly: Stage 510 (each value's class, with an estimate's method and error, on the trust page; the class in a supply's readout); left: generated names, the mark elsewhere, the level's rule, a new substance by formula** | — | M | T-GEN-4 |
| T-GEN-13 | **Real gases:** an equation of state for a gas (a cubic one, Peng and Robinson's or Soave's, from each species' critical point, estimated where none is measured) in place of the ideal law: a critical point, supercritical fluids, liquid carbon dioxide, a compressed gas's volume and heat right past some ten bar. One potential for the gas and its liquid, so the second law holds. With it, vessels that hold the pressure (a gas cylinder, an autoclave), or nothing in the lab shows it: glassware bursts at 1 to 3 bar. Asked of T-GEN-2 (Stage 532), put here by the user, 2026-12-16. **Open** | Δ | L | T-FND-6, T-GEN-2 |

## 6. What every stage keeps

Beside `REDESIGN.md` §3 and `PACKS.md` §11:

- **Measured data outrank every estimate.** An official reading that moves beyond its resolution is a Δ, shown and
  approved before its record is made again.
- **Every estimator's parameters have a source,** a licence, a `DATA_SOURCES.md` row and a gate at the source's own
  worked values. An estimate is never written into `data/` as if it were measured.
- **A step never estimates.** What a step reads was resolved at the bake.
- **Cost by what a cell holds.** A table ten times the size costs a step nothing (T-FND-5); a candidate at nought
  costs a solve nothing.

## 7. What the other sessions said (2026-12-14)

The seven sessions at work were each asked what this track does to their work and theirs to it. Their answers, and
what each changed, are in `PACKS.md` §10. Those that shaped this track:

- **The pace session:** §3.3's screen, its margin, Stage 463 under T-GEN-5, a family at a time, anchors gated on
  every golden. Alum's and the ammine salt's records sit near knife edges: any new phase in their cells moves them.
- **The separation session:** an ion's estimated volume sets which way it moves in a field and shows in a column's
  bending (δn ≈ 0.37 δV/V), so T-GEN-8's volumes are gated; T-GEN-10 fills Stage 460's model.
- **The condensation session:** a generated vapour needs saturation that reads well at a cold wall; notices by the
  second.
- **The haze session:** a solid's index is the one input a wet powder and a haze's depth need; a sediment as strata
  (T-LIQ-20) is better built before T-GEN-4's many precipitates than after.

## 8. Decisions that come at their stages

Each is the user's, on the evidence the stage brings.

| Stage | Decision |
|---|---|
| T-GEN-4 to T-GEN-6 | Each official experiment whose golden moves because a generated reaction now runs: accept it, or record a measured fact that stops it |
| T-GEN-11 | The oracles' targets: what share right counts as "reasonable" |
| T-GEN-9 | UNIFAC or regular solution, by its hold-out and its parameters' licence (T-LIC-1) |

## Open

- **Every method in §3.2 and §3.3 is a candidate.** None has been read at its primary source for this track. A
  method whose hold-out is poor is replaced or left out, and its values then fall to the ideal default.
- **A complex without a measured constant is not generated.** No estimator of a complex's stability is proposed.
- **A dissolved ion's own formation data** has no estimator here: an ion not in the tables is a pack's to supply.
- **Kinetics are the weakest link.** A default rate is right in kind (fast, slow, needing heat) and may be far off
  in size. The mark on the screen says so.
