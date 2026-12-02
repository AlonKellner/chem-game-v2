> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R2: second- and third-year organic, biochemistry and polymer labs. Research and fit to the engine

Track R2 of the roadmap research. Repo read (read-only): `.claude/worktrees/stage-139` (main at e4a9352, GAME_SPEC 0.137.1).
External claims carry a URL or a citation. Values marked **[verify]** were not confirmed against their primary
source in this pass and must not enter `data/` until they are (CLAUDE.md: "a value is used only once its row is
verified").

---

## 0. Headline findings

1. **The hard blocker is identity, not chemistry.** A species is keyed by `formula + "(" + phase + ")"`, and a
   second species with the same key is refused (`native/datagen/datagen.cpp:342-345`). Reaction equations name
   species by that key (`datagen.cpp:668-679`, `data/reactions.json` `"equation": "H2O(l) -> H2O(g)"`). So
   **isomers cannot exist**: ethanol and dimethyl ether (C2H6O, l), 1- and 2-propanol, n- and t-butyl chloride,
   salicylic acid and its isomers, the two enantiomers of anything, glucose and fructose (C6H12O6, aq). Every
   organic, sugar and polymer lab needs this solved first. The cost is small: name species by id in equations,
   and keep the formula only as the ledger's atom vector.
2. **Structure belongs at build time, not in the core.** `chem_datagen` already compiles JSON into flat tables
   (`datagen.cpp:158` onward). A SMILES column in `data/species.json` that datagen parses gives the atom counts
   (checked against `formula`), isomer identity, functional-group counts (UNIFAC, Joback, IR group bands) and
   precomputed spectra (NMR, MS isotope patterns). The runtime core stays structure-free, the step budget is
   untouched, and this matches the memory rule "precompute before runtime". A dependency-free SMILES subset parser
   is about 1-2 k lines of C++; RDKit (BSD) is better kept as an optional offline cross-check than linked into
   the build.
3. **There is no rate law for an organic liquid phase.** `Solution` orders must be `Phase::Aqueous`
   (`native/core/src/species.cpp:451-467`), and `Gas` orders must be gases. Fischer esterification (neat acid and
   alcohol), Grignard additions in ether, Diels-Alder in xylene, radical polymerisation in neat monomer, and SN2
   in acetone all need a **liquid-mixture law**: a rate in mol/L (or mole fraction) of the cell's liquids, with
   orders that may name liquids, solutes in them, and catalysts. This is a generalisation of `Solution`, not a
   new idea.
4. **Estimated thermodynamics is not accurate enough for anything a student measures.** Boiling points from
   Joback have an average absolute deviation of about 21 K over 2514 compounds, and from Constantinou-Gani about
   13 K over 2267 (UKZN thesis comparison, below). An error of 2-5 kJ/mol in Hf (typical of Benson-type schemes)
   moves an equilibrium constant by a factor of 2-7 at 298 K. Use measured values (NIST WebBook, the
   Domalski-Hearing compilation, Pedley) for every species a student isolates, weighs, boils or titrates. Use
   estimates only for transient intermediates and by-products, with a new `sources.json` class, "estimated".
5. **Macromolecules break the molar-mass cap.** `SpeciesTable::make` refuses 2^30 ug/mol or more, about 1074 g/mol
   (`species.cpp:65-67`, `species.hpp:390`). Polystyrene, PVA, nylon, starch, proteins (catalase is about
   240 kDa) and DNA must be **repeat units plus a chain count**: the conserved ledger in repeat units, the
   distribution as moments. There is a precedent for non-conserved per-species state: `CellState::particles`
   (`native/core/include/chem/world.hpp:43-47`). Enzymes are handled the same way.
6. **Best near-term fits** need little new machinery: aqueous kinetics through the existing `Solution` law
   (ethyl acetate saponification, chromic-acid oxidation, sucrose inversion), t-BuCl solvolysis (`FirstOrder` plus
   an indicator), biological buffers (Goldberg et al. 2002: pK, ΔH and ΔCp for 64 buffers, the form the engine's
   ionisation thermodynamics already takes), and coloured enzyme assays on the existing spectrophotometer
   (alkaline phosphatase with pNPP; catalase's O2 into a gas syringe). These need one new law, Michaelis-Menten.
7. **Chromatography and gel electrophoresis should be analytic bands**, not cells. Gaussian bands move at
   Rf × front, or at mobility × field, and widen by plate height. This is the user's own preference ("gradients
   as profiles") and costs almost nothing per step.
8. **Identification spectra are feasible but licence-bound.** IR from group frequencies, 1H and 13C NMR from
   increments or HOSE codes, MS isotope patterns (exact) and UV from Woodward-Fieser can all be precomputed at
   build time. Measured spectral libraries (SDBS, NIST WebBook IR, NIST MS, nmrshiftdb2) carry non-commercial,
   share-alike or "no redistribution" terms. A shipped game is safest with **model-generated spectra checked in
   gate tests against a few measured peaks**, not with copied spectra.

---

## 1. The engine as it stands (what the fit is measured against)

| Aspect | Where | What it means for R2 |
|---|---|---|
| Species: formula, phase, charge, atoms; hf, cp (constant), s0 at 298.15 K | `native/core/include/chem/species.hpp:181-236` (`SpeciesDef`); `datagen.cpp:179-190` reads `thermo.hf_kj/cp/s0` | No structure, no isomer, no stereo. Constant Cp is adequate near 25 °C. A heat-capacity step at a polymer's Tg, or organic liquids' Cp rising by about 0.2 %/K, need Cp(T). |
| Enthalpy H = Σ n (Hf + Cp (T − T0)) | `native/core/include/chem/thermo.hpp:86-88` | A Cp(T) polynomial is a contained change (this function, `matter_sums` at `thermo.hpp:76-84`, and the entropy). |
| Identity key formula(phase); duplicates refused | `datagen.cpp:342-345` | **Blocks isomers** (§0.1). |
| Equations parsed as formula(phase) keys | `datagen.cpp:668-679` | Equations must move to species ids, or to an `id` form alongside the formula. |
| Molar mass < 2^30 ug/mol (≈1074 g/mol) | `species.cpp:65-67` | Blocks polymers, proteins, starch and DNA as molecules. Coomassie G-250 (≈854) and sucrose (342) are fine. |
| MAX_ELEMENTS 32 (28 used: H C N O Si S Cu Na Ni Cl K P Br Ca Mg Ba Ag Fe Zn Al Co Hg Cr Li Sr I Mn Pb) | `species.hpp:19`, `data/elements.json` | Needs **B** (NaBH4, borax for slime) and possibly **F**, plus D if NMR solvents are modelled as an element: 31 of 32. Tight but fits. `Atoms` is `std::array<int32_t,32>` (`species.hpp:35`), so going to 64 is mechanical. |
| MAX_TERMS 8 | `species.hpp:21` | Enough for teaching organic reactions (most have 4-6 terms). |
| MAX_ORDERS 4 | `species.hpp:295` | Enough for Michaelis-Menten plus an inhibitor, and for Rp ∝ [M][I]^½. |
| MAX_LIQUIDS 8 (6 used: water, ethanol, acetone, cyclohexane, dodecane, mercury) | `species.hpp:105`, `data/liquids.json` | **Strained**: an organic course needs 20-40 liquids (methanol, ethyl acetate, hexane, diethyl ether, DCM, toluene, acetic acid, 2-propanol, 1-butanol, t-BuCl, isoamyl acetate, benzaldehyde, styrene, MMA…). Each NRTL pair is a measured `LiquidPairDef` (`species.hpp:134-143`), so n² pairs do not scale. Group contribution (UNIFAC) is the scalable answer (§4). |
| Liquid split ("hull's flash") ignores solutes | `thermo.hpp:63-72` ("what is dissolved is not read") | **Extraction is impossible today**: a solute has no partition between two liquid layers. |
| Rate laws None, FirstOrder, Equilibrium, Surface, Solution, Gas; affinity factor stops at equilibrium | `species.hpp:250-336` | `Surface` with transport in series (`species.hpp:263-268`) suits the Grignard reaction on Mg and nylon at an interface. `Solution` takes fractional orders (`species.cpp:468`: "not negative and finite"), so ½-orders for radical polymerisation are allowed. Orders are aqueous only (`species.cpp:451-467`). There is no saturating (Michaelis-Menten) form. |
| Cell state: a dense `std::vector<int64_t> amount` per species per cell | `world.hpp:40-48` | Each species added costs every cell. 209 → 500+ species needs sparse iteration (active-species lists), or per-bench species subsets. |
| Optics: visible 380-780 nm at 1 nm (401 points), 24 game bands; LWIR 8-14 µm at 20 nm (301 points); unpolarised Fresnel | `native/core/include/chem/optics.hpp:16-19, 154-159`; GAME_SPEC.md:2360, 2700 | Colour from absorption spectra suits coloured assays (pNPP, Bradford, chromate, iodine-starch, DNS). There is no UV band (UV-Vis spectrometer, TLC F254), no 2.5-8 µm band (C=O at 5.9 µm, O-H at 3 µm, C-H at 3.4 µm) and no polarisation (polarimeter). |
| Spectra in `data/optics/*.csv` (triiodide, iodine_aq, chromate, hydrogen_chromate, permanganate, the indicators…) | `data/optics/` | Reusable: iodine staining of TLC plates and starch-iodine for amylase. Chromate is the start of chromic-acid oxidation. |
| Activity: Pitzer at 25 °C, NRTL liquid pairs, Born for mixed solvents | `species.hpp:96-178` | Physiological buffers at 37 °C fall outside Pitzer's 25 °C parameters. Organic solutes in organic liquids have no model. |
| Curriculum's own view | `docs/CURRICULUM.md:234-236`: "Second-year organic is the farthest: many species and reactions, many solvents (C9, C13), reflux, extraction, thin-layer chromatography, spectra"; experiment 53 "Aspirin, an ester or a soap" (`CURRICULUM.md:176`) | R2 confirms that assessment and orders the work below. |

---

## 2. Item 1: representing molecular structure

### Options

- **SMILES**: Weininger, D. "SMILES, a chemical language and information system. 1." *J. Chem. Inf. Comput.
  Sci.* 28, 31-36 (1988). Open grammar: OpenSMILES (2007, http://opensmiles.org/opensmiles.html). Known ambiguity:
  implicit hydrogen counts on aromatic atoms are underspecified, and toolkits disagree on kekulisation
  (https://metacpan.org/release/MERKYS/Chemistry-OpenSMILES-0.8.4/view/lib/Chemistry/OpenSMILES.pm;
  https://depth-first.com/articles/2021/07/14/the-trouble-with-huckel/). IUPAC SMILES+ is the newer effort.
- **InChI and InChIKey**: Heller, S. R. et al. "InChI, the IUPAC International Chemical Identifier." *J.
  Cheminform.* 7, 23 (2015). A canonical identifier, not an authoring format. MIT licence since 1.07 (2024),
  https://iupac.org/inchi-1-07-available-on-github/, https://www.inchi-trust.org/inchi-news/news-release-1-07-news-snippet/.
  The C library is large (stereo, tautomer and metal layers), but it compiles standalone.
- **An explicit graph in JSON** (atoms and bonds): unambiguous, verbose, and error-prone to write by hand.
- **Canonicalisation**: Morgan, H. L. *J. Chem. Doc.* 5, 107 (1965); Weininger, Weininger & Weininger, "SMILES 2.
  Algorithm for generation of unique SMILES notation", *JCICS* 29, 97 (1989); Schneider, Sayle & Landrum, "Get
  Your Atoms in Order", *J. Chem. Inf. Model.* 55, 2111-2120 (2015). The last documents the known failure modes
  (symmetric ring systems, dependent chirality) and is implemented in RDKit's `new_canon.cpp` (BSD,
  https://sources.debian.org/src/rdkit/202503.6-3/Code/GraphMol/new_canon.cpp).

### Toolkits

| Toolkit | Licence | Fit |
|---|---|---|
| RDKit | BSD-3 (https://github.com/rdkit/rdkit) | Complete (SMILES, SMARTS, reactions, canonical order, descriptors, Crippen logP). Needs Boost and CMake ≥ 3.18 with C++20 (https://www.rdkit.org/docs/_sources/Install.md.txt). Too heavy for `native/`'s dependency-free build. Fine for an offline Python tool that **checks** datagen's output. |
| Open Babel | GPL-2 (O'Boyle et al., *J. Cheminform.* 3, 33 (2011)) | The copyleft licence is incompatible with a closed binary. Avoid. |
| EPAM Indigo | Apache-2.0 [verify licence: https://github.com/epam/Indigo] | A C++ alternative. Still large. |
| CDK | LGPL, Java | Not native. |
| Own parser in `native/datagen` | ours | Recommended (below). |

### Cost of writing our own (estimate)

- A SMILES subset parser: the organic subset, bracket atoms with charge, H count and isotope, branches, ring
  closures, bond orders, aromatic lower case, `@`/`@@`, and `/` `\`. About 600-900 lines.
- Kekulisation of aromatic input (a perfect matching on the aromatic subgraph) and an implicit-H valence model.
  About 200-300 lines. Most bugs live here.
- Isomer identity: for a curated set of a few hundred species, canonical SMILES is not needed. Use Morgan-style
  invariant refinement plus exact graph isomorphism (VF2-style backtracking, at most about 30 heavy atoms) at
  build time to refuse duplicates and to match a reaction template's products to existing species. About
  300-400 lines.
- Group perception for UNIFAC, Joback, IR bands and NMR environments: SMARTS-lite patterns, or hand-coded matchers
  per group. About 300-600 lines.
- Gate tests: each species' formula from SMILES equals its `formula`. An optional offline script compares
  canonical forms, group counts and formula against RDKit for every species, with the result recorded.

### What the engine needs

- `species.json`: an optional `"smiles"` per species (required for organics). datagen derives the atom vector
  and refuses a mismatch with `formula`.
- **Identity by id**. Equations name species by id (for example `"ethyl_acetate + water -> acetic_acid + ethanol"`,
  or an `id:` prefix), the formula(phase) key is kept for inorganic backward compatibility, and
  `datagen.cpp:342-345` refuses a duplicate **structure+phase** in place of a duplicate formula+phase.
  Enantiomers share thermo but differ in specific rotation and in enzyme recognition.
- Nothing structural in `SpeciesDef` at runtime, except perhaps a `chirality_partner` index for racemisation.

### Recommendation

SMILES as the authoring format, our own subset parser in `chem_datagen`, and RDKit only as an offline verifier.
Do the identity change (ids in equations) as its own early stage. It is a prerequisite for everything below.

---

## 3. Item 2: thermodynamics where nothing is measured

### Methods and typical errors

| Method | Source | Properties | Typical error |
|---|---|---|---|
| Joback | Joback & Reid, *Chem. Eng. Commun.* 57, 233-243 (1987); https://en.wikipedia.org/wiki/Joback_method | Tb, Tm, Tc, Pc, Vc, ΔfH°gas, ΔfG°gas, Cp,gas(T), ΔHvap(Tb), ΔHfus, liquid viscosity | Tb: AAD 21.4 K (4.7 %) over 2514 compounds (UKZN thesis, https://researchspace.ukzn.ac.za/items/87579916-3f77-433e-acd4-bc0e3d3324be). Its authors claim "high accuracy is not claimed". Aromatics are not distinguished from other rings. |
| Constantinou-Gani | *AIChE J.* 40, 1697-1710 (1994); doi:10.1002/aic.690401011 | Tb, Tm, Tc, Pc, Vc, ΔfH°, ΔfG°, ΔHvap | Tb: 10.5 K (2.0 %) on its DIPPR training set; 13.2 K (3.15 %) over 2267 compounds in the independent comparison (same UKZN thesis; https://en.wikipedia.org/wiki/Group-contribution_method). Marrero & Gani, *Fluid Phase Equilib.* 183-184, 183 (2001) add a third level. |
| Benson group additivity | Benson, *Thermochemical Kinetics* (Wiley, 1976); Cohen & Benson, *Chem. Rev.* 93, 2419-2438 (1993), doi:10.1021/cr00023a005 | ΔfH°, S°, Cp(T), gas phase | About 4-8 kJ/mol for ordinary organics [verify the review's own statistic]. The NIST "Structures and Properties" group-additivity tool implements it: https://webbook.nist.gov/chemistry/grp-add/s-and-p/ |
| Domalski-Hearing (Benson extended to liquid and solid) | *J. Phys. Chem. Ref. Data* 22, 805 (1993), doi:10.1063/1.555927 (free reprint: https://srd.nist.gov/jpcrdreprint/1.555927.pdf) | ΔfH°, Cp, S° in gas, liquid and solid, 1512 C-H-N-O-S-halogen compounds | A NIST-hosted summary gives an average absolute residual of 2.6 kJ/mol over 559 ΔfH comparisons [verify that this is the D-H paper's figure]. |

### What the errors mean in this engine

- **Equilibria.** K = exp(−ΔG°/RT). At 298 K an error of 2.6 kJ/mol in ΔG is a factor of 2.9 in K, and 5 kJ/mol is a
  factor of 7.5. Fischer esterification (K ≈ 4) would come out anywhere from 0.5 to 30: the yield a student
  measures would be wrong.
- **Boiling.** The engine's boiling comes from an `Equilibrium` reaction between the liquid and vapour species
  (`data/reactions.json` "water_vaporization"). Tb ≈ ΔH_vap/ΔS_vap, so 1 kJ/mol out of 40 shifts Tb by about 9 K.
  Joback's direct Tb is off by about 20 K. Telling 1-propanol (97 °C) from water (100 °C) by a distillation
  plateau becomes meaningless.
- **Conclusion**: estimates are fit only for species a student never isolates or measures (intermediates,
  minor by-products), or as a fallback when no measurement exists. Each estimate gets a `sources.json` entry of a
  new kind, `estimated` (method, groups and expected error), alongside measured, calibrated and design.

### Measured-data sources and licensing

| Source | Contents | Licence |
|---|---|---|
| NIST Chemistry WebBook, SRD 69 (https://webbook.nist.gov/chemistry/) | ΔfH° (gas, liquid), S°, Cp, phase-change data (Tb, Tfus, ΔHvap, ΔHfus, Antoine), IR, MS, UV for thousands of organics | Governed by the Standard Reference Data Act. The compilation's copyright is held by the US Secretary of Commerce, and NIST asks that the data be cited as SRD 69 chapters (https://webbook.nist.gov/chemistry/faq.html; the sister ICSD page says SRD may not be reproduced without permission, https://icsd.nist.gov/copyright.html). **Individual values with citation are customary. Bulk redistribution (whole spectra in the shipped data) needs NIST's consent.** |
| Burcat & Ruscic, "Third Millennium Ideal Gas and Condensed Phase Thermochemical Database", ANL-05/20 (2005), extended by Goos, Burcat & Ruscic (2023); https://respecth.elte.hu/burcat.php | More than 1300 species (mainly gas-phase organics and radicals) as NASA-7 polynomials | "Strictly forbidden" in commercial software without the authors' written permission (https://www.osti.gov/biblio/925269). Gas phase only. Usable for a non-commercial game. Condensed phases are sparse. |
| DIPPR 801 (AIChE/BYU) | The most complete evaluated pure-component set | Paid licence, not redistributable. **Avoid.** |
| Pedley, *Thermochemical Data and Structures of Organic Compounds* (TRC, 1994) | Evaluated ΔfH° | A book. Individual values with citation. |
| Domalski & Hearing (1993), above | Condensed-phase Cp and S° | Free NIST reprint. Individual values with citation. |

### Recommendation

Measured values for every species a bench offers, from NIST WebBook plus the primary papers it cites. Implement
Constantinou-Gani (better than Joback; group perception from §2's SMILES) **in datagen** for the `estimated`
class only, with a gate test running it on 10-20 measured compounds and checking the published error. Add
Cp(T) (Shomate or NASA-7 form, both in NIST and Burcat) as a separate thermo improvement. It matters for organic
liquids heated from 25 to 150 °C and for Tg.

---

## 4. Item 3: organic reaction modelling at bench scale

### 4.1 Templates (SMARTS-like rules)

- Daylight SMARTS and SMIRKS (https://www.daylight.com/dayhtml/doc/theory/theory.smarts.html,
  .../theory.smirks.html). RDKit's reaction SMARTS. rdchiral (Coley et al., *J. Chem. Inf. Model.* 59, 2529 (2019))
  handles stereo in templates.
- **Fit**: a template engine is useful **only at build time**, to expand a curated reaction list (for example
  "every primary alcohol plus acetic acid gives its acetate"). Its products are matched to existing species by
  §2's isomorphism. A product not in the table is refused, because it has no measured thermo. At runtime the
  engine keeps balanced `ReactionDef`s: no runtime mechanism generation. This preserves the balance check
  (`species.hpp:351-387`) and the `static_assert` on balance (`datagen.cpp:996-997`).
- Benefit: scales the reaction table for many alcohols, acids and halides without hand-writing each. Risk: a
  combinatorial blow-up of species, which the dense per-cell vector (`world.hpp:41`) pays for. Keep per-bench
  species subsets.

### 4.2 A new law: reaction in an organic liquid mixture

Needed by esterification (neat), SN2 in acetone, Grignard addition in ether, Diels-Alder in xylene and radical
polymerisation. The form:

  rate = A e^(−Ea/RT) Π c_j^order_j × V_liquid × affinity factor   [mol/s]

with c_j in mol/L of the cell's **liquid mixture** (liquids and solutes alike), orders over any species in the
liquid (a catalyst included). It sits beside `Gas` (`species.hpp:281-287`), which already does the same over
the gas volume. The affinity factor's activities come from the liquid model (NRTL or UNIFAC). Cost: one
evaluation per cell per reaction per step, the same as `Solution`.

### 4.3 The teaching reactions: kinetics in the literature

| Reaction | Medium | Measured data | Fit |
|---|---|---|---|
| **Ethyl acetate saponification** (EtOAc + OH⁻) | aqueous | Second order. k ≈ 0.11-0.19 L mol⁻¹ s⁻¹ near 30 °C across methods. Ea from 30 to 61 kJ/mol depending on the study (Das et al., "Kinetic studies on saponification of ethyl acetate using an innovative conductivity-monitoring instrument with a pulsating sensor", *Int. J. Chem. Kinet.* 43, 648 (2011); teaching protocols https://is.muni.cz/el/sci/jaro2022/C5760/um_eng/eng_instructions_of_exercises/07c_Saponification.pdf). Take one primary source and its conditions. | **Excellent now**: the `Solution` law plus conductivity (Stage 65). Needs ethyl acetate (aq), acetate (exists) and ethanol (aq). |
| **Fischer esterification** (AcOH + EtOH ⇌ EtOAc + H2O, H2SO4) | neat liquid | Reversible second order. K ≈ 4 (classically Berthelot & Péan de Saint-Gilles 1862); K = 5.51 and k1 = 0.014 L mol⁻¹ min⁻¹ at 34 °C with H2SO4 (Yuniwati 2023, https://zenodo.org/records/8046741); Beula & Sai, *Indian Chem. Eng.* (2014), doi:10.1080/00194506.2014.975761. Uncatalysed: less than 10 % conversion. | Needs §4.2 and measured Hf for 4 liquids (for K). Water-ethyl acetate NRTL exists in the literature. Reflux and the Dean-Stark trap are good gameplay. |
| **Aspirin** (salicylic acid + Ac2O, H3PO4 or H2SO4) | neat Ac2O | **No clean measured synthesis kinetics found** (one Hartree-Fock study only, https://jurnal.unimed.ac.id/2012/index.php/aromatika/article/view/68706/27910). Hydrolysis is well measured: Edwards, "The hydrolysis of aspirin", *Trans. Faraday Soc.* 46, 723 (1950). | The rate must be **calibrated** to lab-manual timings (complete in about 10-15 min at 80-90 °C), recorded as calibrated in sources.json. Recrystallisation and the melting point (§5) make the lab. FeCl3 salicylate colour (violet complex) is a purity test that suits optics. |
| **SN1: t-BuCl solvolysis** | ethanol-water | First order. The reference reaction of the Grunwald-Winstein Y scale (Grunwald & Winstein, *JACS* 70, 846 (1948); Fainberg & Winstein, *JACS* 78, 2770 (1956)). log(k/k0) = Y, with Y tabulated for ethanol-water from 100 % (−2.033) through 80 % (0) to water (3.493) (https://en.wikipedia.org/wiki/Grunwald%E2%80%93Winstein_equation). k0 in 80 % EtOH at 25 °C ≈ 9×10⁻⁶ s⁻¹ **[verify in Fainberg & Winstein 1956]**. | **Very good**: `FirstOrder` with a solvent-composition factor 10^(m·Y(x_EtOH)), a new modifier interpolated from the Y table. The HCl produced turns bromothymol blue (the engine has its spectra), which is the standard classroom readout. t-BuCl is a liquid (needs a slot) or a solute. |
| **SN2** (1-bromobutane + NaI in acetone, Finkelstein; or RBr + OH⁻) | acetone | Relative rates of alkyl halides: Conant & Kirner, *JACS* 46, 232 (1924) [verify]. The NaBr precipitate in acetone is the visible readout. | Needs §4.2, NaI and NaBr solubility in acetone (data), and isomers (§2). |
| **Grignard formation and addition** | Et2O | Formation at the Mg surface is **transport-limited** in Et2O (Rogers, Deutch & Whitesides, *JACS* 102, 226-231 (1980)); kinetics: Rogers, Hill, Fujiwara et al., *JACS* 102, 217-226 (1980) (https://www.gmwgroup.harvard.edu/publications/mechanism-formation-grignard-reagents-kinetics-reaction-alkyl-halides-diethyl-0). Addition to a ketone takes seconds. Water quenches it. | **Good** for formation: the existing `Surface` law with `dissolves_by_transport` (`species.hpp:265-268`) on Mg (metal lump, Stage 111). The ether-phase law (§4.2) is needed for addition. Ether's bp of 34.6 °C makes reflux and exotherm management natural gameplay. |
| **Diels-Alder** | xylene, dioxane | Cyclopentadiene with dienophiles in dioxane: Sauer, Wiest & Mielert, *Chem. Ber.* 97, 3183 (1964). Coloured-monomer teaching lab: the dimerisation of 2,5-dimethyl-3,4-diphenylcyclopentadienone, followed at 460 nm (ε = 225 M⁻¹ cm⁻¹), Ea from 10-40 °C, from Weiss & Touchette, *J. Chem. Educ.* 67, 707 (1990) (https://chemlab.truman.edu/?p=796). | **Good** with §4.2: a coloured reactant fading suits the spectral engine and the spectrophotometer. Anthracene + maleic anhydride in refluxing xylene is the common prep. |
| **Aldol / Claisen-Schmidt** (dibenzalacetone) | ethanol-water, NaOH | Equilibrium constants for simple aldols: Guthrie, *Can. J. Chem.* 56, 962 (1978) and the series [verify]. The yellow product precipitates. | Medium. Two steps, a precipitate (`Surface` nucleation exists), and a yellow product spectrum. |
| **Nitration** (methyl benzoate, mixed acid) | conc. H2SO4 | Rate governed by the acidity function; e.g. Coombes, Moodie & Schofield, *J. Chem. Soc. B* 800 (1968) [verify]. | **Poor**. Concentrated-acid activity lies far outside Pitzer's 25 °C range (`species.hpp:145-149`). Defer. |
| **Alcohol oxidation, chromic acid** | aqueous acid | Rate ∝ [HCrO4⁻][alcohol][H⁺]²: Westheimer & Novick, *J. Chem. Phys.* 11, 506 (1943), doi:10.1063/1.1723790. Colour lab: https://chemlab.truman.edu/?p=786. | **Very good now**: `Solution` with H⁺ order 2. Chromate and hydrogen chromate spectra exist (`data/optics/`). Needs a Cr(III) spectrum. Hypochlorite oxidation (the green alternative) has scarce kinetics. |
| **NaBH4 reduction of a ketone** | MeOH, EtOH, iPrOH | Second order, spectrophotometric: Wigfield & Phelps, *J. Chem. Soc., Perkin Trans. 2*, 680 (1972) (https://pubs.rsc.org/en/Content/ArticleLanding/1972/P2/P29720000680). Brown & Ichikawa, *Tetrahedron* 1, 221 (1957) [verify]. Competing hydrolysis of NaBH4: Davis, Bromels & Kibby, *JACS* 84, 885 (1962) [verify]. | Good. Needs **boron** (a new element) and the alcohol solvent law. H2 evolution goes to the existing gas machinery. |
| **Sucrose inversion** (H⁺; or invertase, §7) | aqueous | Pseudo-first order in sucrose, k ∝ [H⁺], followed by polarimetry (https://www.vanderbilt.edu/AnS/Chemistry/Tellinghuisen/Chem236/Expt2.pdf). HCl, H2SO4, HClO4 and H3PO4 data at 0.5 and 25 °C: *J. Chem. Soc. B* 1163 (1971) (https://pubs.rsc.org/en/Content/ArticleLanding/1971/J2/J29710001163). Ea ≈ 108 kJ/mol **[verify]**. | **Very good**: `Solution` with an H⁺ catalyst order. Needs isomer identity (glucose and fructose share C6H12O6) and a polarimeter (§6). It is the bridge to the enzyme labs. |

### Recommendation

1. Now: saponification, chromic-acid oxidation and t-BuCl solvolysis (a Y modifier for `FirstOrder`). No
   structure work is needed.
2. With the identity change (§2) and §4.2: Fischer esterification, the aspirin prep (calibrated), sucrose
   inversion, NaBH4 (+B), Diels-Alder (coloured), Grignard (`Surface` on Mg).
3. Defer: nitration (strong-acid activity) and templates beyond build-time expansion.

Each measured rate gets its `test_measured.cpp` gate at the source's own conditions, as CLAUDE.md requires.

---

## 5. Item 4: separation and purification

### 5.1 Extraction and partition coefficients

- **Today**: two liquids split (`LiquidPairDef::splits`), and since Stage 99 the flash gives each layer its share
  of the *liquids*. Solutes are not distributed between layers (`thermo.hpp:63-66`).
- **Model**: a neutral solute's distribution K_D = c_org/c_aq follows from equal chemical potential. At the
  bench, use measured K_D (log P) per solvent pair, or LSER:
  log P = c + eE + sS + aA + bB + vV (Abraham, "Scales of solute hydrogen-bonding", *Chem. Soc. Rev.* 22, 73
  (1993)). The solute descriptors and the system coefficients (octanol, ether, DCM, ethyl acetate, hexane, toluene
  against water) are in the **UFZ-LSER database v4.0 (2025)**, https://web.app.ufz.de/compbc/lserd/public/start/,
  sourced from peer-reviewed papers and Abraham's ABSOLV set (https://web.app.ufz.de/compbc/lserd/public/Public/help).
  Licence terms are not stated on the pages read [verify before bulk use].
- **log P data**: Sangster, "Octanol-water partition coefficients of simple organic compounds", *J. Phys. Chem.
  Ref. Data* 18, 1111 (1989) (free NIST reprint); Hansch, Leo & Hoekman, *Exploring QSAR* (ACS, 1995).
  Prediction accuracy declines with molecular size; most of 30 methods were acceptable on a public set of 266
  compounds but only 7 on industrial sets (Mannhold et al., *J. Pharm. Sci.* 98, 861-893 (2009),
  https://pubmed.ncbi.nlm.nih.gov/18683876/). Use measured values for bench species.
- **Acid-base extraction** (benzoic acid into NaHCO3; an amine into HCl) comes free: only the neutral form
  partitions, and the engine already has pH and acid-base equilibria.
- **Activity model at scale**: UNIFAC (Fredenslund, Jones & Prausnitz, *AIChE J.* 21, 1086 (1975)) and modified
  UNIFAC (Dortmund). The public parameter set covers 63 main groups and 125 subgroups; its latest public revision
  is Constantinescu & Gmehling, *J. Chem. Eng. Data* 61, 2738 (2016). The consortium set is commercial
  (https://arxiv.org/html/2412.12962v1; https://en.wikipedia.org/wiki/UNIFAC_Consortium). Group counts come
  from §2's SMILES. Cost per cell is O(components × groups + groups²), on the order of 10³ flops for a
  6-component, 12-group mixture: negligible. LLE needs a flash (the existing hull's flash generalised to
  UNIFAC γ). Keep NRTL where measured pairs exist (better accuracy) and use UNIFAC as the fallback. This also
  lifts MAX_LIQUIDS' practical limit, since pair tables stop scaling.
- **Engine needs**: solutes that dissolve in more than one liquid (per-liquid μ°, or a transfer free energy per
  solute per liquid from log P), solute shares in `Liquids` (`thermo.hpp:67-72`), and MAX_LIQUIDS raised to about
  32-64.

### 5.2 Recrystallisation from organic solvents

- Ideal solubility (Schröder-van Laar): ln x = −(ΔH_fus/R)(1/T − 1/T_m), divided by γ (UNIFAC). ΔH_fus and T_m from
  NIST WebBook phase-change data, or Acree's compilation, *Thermochim. Acta* 189, 37 (1991) [verify].
- Engine fit: **good**. Solid-liquid equilibrium is already an equilibrium between a solid species and its
  dissolved form, and crystal growth, nucleation, supersaturation and secondary nucleation exist (`Surface`,
  `species.hpp:258-276`; Stages 44, 57, 66, 71). Organic solvents need the per-liquid solubility above. Suction
  filtration and drying exist (Stage 130).

### 5.3 Reflux, simple, fractional and steam distillation, rotary evaporation

- Simple distillation and the condenser are built (the demo; `GAME_SPEC.md:352, 1366`; `CURRICULUM.md:119`).
  Reflux is a condenser draining back (the drain edges, `GAME_SPEC.md:421`).
- **Fractional distillation**: a column as stacked equilibrium stages (layers or cells) makes plate count
  emergent. Validate against Fenske (*Ind. Eng. Chem.* 24, 482 (1932)) for a near-ideal pair. Cost is one
  VLE per stage per step; 5-10 stages is affordable.
- **Steam distillation** emerges from immiscible liquids each at their own vapour pressure: benzene + water boils
  at 69.3 °C at 760 mmHg (227 + 533 mmHg) (https://app.jove.com/t/11204; LibreTexts,
  https://chem.libretexts.org/Bookshelves/Physical_and_Theoretical_Chemistry_Textbook_Maps/Supplemental_Modules_(Physical_and_Theoretical_Chemistry)/Equilibria/Physical_Equilibria/Immiscible_Liquids_and_Steam_Distillation).
  This needs the split layers' activities (≈1 each) in the vapour equilibrium. `species.hpp:131-133` says a cell
  holding a splitting pair "mixes them ideally" until layers hold it, which would give the wrong (lower) partial
  pressures. A gate test at this data point is a ready-made check.
- **Rotary evaporation**: reduced pressure (the suction and pumps from Stage 130) plus a rotating thin film
  (larger area and better heat and mass transfer). A specific instrument; the physics is mostly there.

### 5.4 Melting point and its depression

- A pure compound's T_m already emerges from a solid and a liquid species in equilibrium (as ice does, Stage 71).
- **Depression and range**: an impure solid melts from the eutectic up to its liquidus. That emerges if the melt is
  a liquid mixture with activities, and each pure solid equilibrates with that shared melt. A "mixed melting
  point" test is the same physics. The van 't Hoff cryoscopic form validates it in the dilute limit.
- Instrument: a melting-point block or Thiele tube. A capillary is a tiny cell. The visual is solid→liquid
  rendering (the optics already render solids and liquids differently).
- **Fit: good**, and an elegant emergent-property case. Needs T_m and ΔH_fus measured per species.

### 5.5 TLC and column chromatography

- **Retention models**: plate theory (Martin & Synge, *Biochem. J.* 35, 1358 (1941)); van Deemter, Zuiderweg &
  Klinkenberg, *Chem. Eng. Sci.* 5, 271 (1956) for band broadening. Normal-phase silica: Snyder's adsorption model
  (Snyder, *Principles of Adsorption Chromatography*, Dekker 1968) and Soczewiński's displacement model,
  *Anal. Chem.* 41, 179 (1969): R_M (= log k) linear in the log of the strong solvent's fraction. The Snyder model
  predicted the slope slightly better (https://era.library.ualberta.ca/items/37f9145c-a83e-494c-bf14-9f6bfbfc5c9c/download/4c21df46-5516-48ed-959d-bbc15db62dfc;
  https://repository.kulib.kyoto-u.ac.jp/dspace/bitstream/2433/76557/1/chd052_2_393.pdf). Rf = 1/(1 + k). LSER
  (solvation-parameter) models for TLC also exist (Poole et al.), using the same Abraham descriptors as §5.1.
- **Representation**: **analytic Gaussian bands**, not cells. Each spot has a centre z = Rf × z_front(t) and a
  variance σ² = σ0² + H·z. The front advances by capillary rise (z² ∝ t). This is the user's "gradients as
  profiles" rule and costs O(spots) per step. Column chromatography: bands move at u/(1 + k) and elute into
  fractions (test tubes), which then become ordinary cells.
- **Visualisation**: iodine staining (brown, from the existing `iodine_aq` and `triiodide` spectra) suits the
  visible pipeline. UV-254 fluorescence quenching needs a UV band (§6). Bands of a coloured compound (ferrocene and
  acetylferrocene, plant pigments) render directly: a classic column lab that suits the engine.
- **Data**: Snyder ε° per solvent (silica), and per-solute adsorption energies or Abraham descriptors. Measured Rf
  values are condition-specific, so the model should be **calibrated** to a few published teaching Rf values,
  each recorded.

---

## 6. Item 5: identification spectra predicted from structure

All of these are **build-time products** (datagen, or an offline tool that writes `data/` files). At runtime an
instrument sums the precomputed per-species spectra weighted by amount: O(points × species in the sample),
trivial against 3 ms.

### 6.1 IR

- **Coverage gap**: the engine's IR band is 8-14 µm (714-1250 cm⁻¹; `optics.hpp:154-159`). Diagnostic group
  bands lie at 2.5-6.7 µm (O-H 3200-3550, C-H 2850-3100, C≡N 2250, C=O 1650-1800 cm⁻¹). An FTIR instrument
  needs 4000-400 cm⁻¹ (2.5-25 µm) as an **instrument-only spectrum**. It does not have to enter the renderer;
  only the thermal camera uses LWIR.
- **Prediction**: a group-frequency table (Socrates, *Infrared and Raman Characteristic Group Frequencies*, 3rd ed.,
  Wiley 2001; Silverstein, Webster & Kiemle, *Spectrometric Identification of Organic Compounds*). Each perceived
  group adds bands at a tabulated position with an intensity class and width. Positions are good to about
  ±10-30 cm⁻¹ for strong group bands [typical textbook ranges]. The fingerprint region is not reproducible.
- **Measured libraries**: NIST WebBook IR (largely Coblentz Society spectra, under SRD terms; see §3);
  SDBS (AIST): free for non-commercial use, about 50 spectra a day, commercial use needs permission
  (https://sdbs.db.aist.go.jp/Htmls/faq_eng.html; https://guides.library.upenn.edu/Spectra); PNNL quantitative
  gas-phase IR (Sharpe et al., *Appl. Spectrosc.* 58, 1452 (2004)) [verify terms].
- **Recommendation**: synthetic group spectra (licence-clean, "design" plus "calibrated" in sources.json), with a
  gate test that each key band (C=O, O-H, C-H) lies within a stated margin of its measured position for N
  bench species, cited per value.

### 6.2 1H and 13C NMR

- **Shift prediction**: increment (additivity) rules (Pretsch, Bühlmann & Badertscher, *Structure Determination of
  Organic Compounds*, 4th ed., Springer 2009; Grant & Paul's alkane 13C increments, *JACS* 86, 2984 (1964); the
  Shoolery rule). HOSE codes: Bremser, *Anal. Chim. Acta* 103, 355 (1978). Reported 1H accuracy: HOSE MAE about
  0.17 ppm (Kuhn et al., *BMC Bioinformatics* 9, 400 (2008), https://pmc.ncbi.nlm.nih.gov/articles/PMC2605476),
  or 0.2-0.3 ppm in a 2024 review; graph neural networks reach below 0.10 ppm (Sajed et al., *Metabolites* 2024,
  https://pmc.ncbi.nlm.nih.gov/articles/PMC11123270/). Additivity rules are less accurate and limited to common
  motifs (same review). 13C HOSE errors are typically a few ppm [verify; not found in this pass].
- **Data**: nmrshiftdb2. Code is AGPL; data is under an extended ODbL that **requires software built on it to be
  open source** (https://sourceforge.net/p/nmrshiftdb2/blog). That licence matters if the game is not open
  source. SDBS has the same non-commercial limits as above.
- **Rendering**: first-order multiplets (n+1, Pascal intensities) with J from tables (vicinal ≈ 7 Hz; Karplus,
  *J. Chem. Phys.* 30, 11 (1959)), Lorentzian lines, integrals. For the second-order effects that make a
  60 MHz benchtop differ from 400 MHz (roofing, AB patterns), diagonalise the spin Hamiltonian exactly per spin
  system: 2^n states, n ≤ 10 means 1024² matrices. Do that **at build time** per species and field strength.
  Runtime is a weighted sum.
- **Engine needs**: structure (§2), an NMR instrument (sample tube → spectrum on screen), and deuterated solvents.
  CDCl3's invisibility in 1H needs deuterium, either as an element (MAX_ELEMENTS 31 of 32) or as a "solvent
  invisible to NMR" flag. Accuracy to expect: positions within about 0.2-0.3 ppm (1H) by HOSE or increments,
  which is enough for a teaching identification.

### 6.3 Mass spectrometry

- **Isotope patterns**: exact and cheap, by polynomial convolution of element isotope distributions. Data: IUPAC
  CIAAW, "Isotopic compositions of the elements 2013", Meija et al., *Pure Appl. Chem.* 88, 293 (2016). This
  makes Cl and Br M+2 patterns (Cl and Br exist in the engine) correct by construction.
- **Fragmentation**: rule-based (McLafferty & Tureček, *Interpretation of Mass Spectra*, 4th ed., 1993:
  α-cleavage, McLafferty rearrangement, loss of H2O and CO) or CFM-ID (Allen, Greiner & Wishart, *Metabolomics*
  11, 98 (2015); EI prediction: Allen et al., *Anal. Chem.* 88, 7689 (2016) [verify]). CFM-ID is mainly an
  ESI-MS/MS tool, and an independent benchmark rates it as a candidate-ranking aid more than a standalone
  predictor (https://pmc.ncbi.nlm.nih.gov/articles/PMC9064193). The NIST EI library is commercial. MassBank is
  open, with per-record licences [verify].
- **Recommendation**: exact molecular-ion isotope clusters, plus a short **hand-curated** list of main fragments
  per bench species, each cited. Intensities are semi-quantitative, so this is "design" with cited m/z.

### 6.4 UV-Vis and Woodward-Fieser

- Woodward, *JACS* 63, 1123 (1941), and 64, 72 and 76 (1942); Fieser's extensions. Worked examples land within
  0-3 nm for simple dienes and enones (https://www.jove.com/science-education/13027/uvvis-spectroscopy-woodwardfieser-rules).
  A 2026 benchmark over 720 enones finds an MAE of about 8 nm for cyclopentenones and notes the rules are now mainly
  educational (https://pubs.rsc.org/en/content/articlehtml/2026/dd/d5dd00382b). The rules give only λmax, not ε
  or band shape.
- **Engine gap**: the optics start at 380 nm (`optics.hpp:16-17`). A UV-Vis spectrophotometer (200-800 nm) needs
  an instrument-only UV extension of the per-species absorption, as with IR. Measured spectra for dyes and common
  chromophores: PhotochemCAD 3 (Taniguchi & Lindsey, *Photochem. Photobiol.* 94, 290 (2018)) [verify licence].
- **Recommendation**: Woodward-Fieser λmax plus a Gaussian band with ε from data (or a class default), as an
  instrument spectrum. Visible colour stays measured-spectrum-driven (the existing CSVs).

### 6.5 Polarimetry and specific rotation

- Prediction from structure needs quantum chemistry (TDDFT optical rotation), which is not feasible and not
  accurate enough. **Data only**: specific rotations for sugars from Bates, *Polarimetry, Saccharimetry and the
  Sugars*, NBS Circular C440 (1942; US public domain); the CRC Handbook for others. Wavelength dependence by
  the one-term Drude equation, [α] = A/(λ² − λ0²).
- **Engine gap**: the optics are unpolarised (Fresnel "unpolarised" at `GAME_SPEC.md:2360, 2700`). A polarimeter
  can be an **instrument** computing α = [α]_λ^T · l · c from the tube's contents, with no polarisation tracing.
  That is honest because the effect is linear and additive.
- Needs isomer and enantiomer identity (§2). It enables sucrose inversion, glucose mutarotation (α ⇌ β, an
  equilibrium plus first-order kinetics [find the source]), and racemisation.

### Feasibility summary for spectra

| Spectrum | In-engine feasibility | Accuracy to expect | Licence risk |
|---|---|---|---|
| IR (groups) | High (build-time synthetic) | Group bands ±10-30 cm⁻¹; no fingerprint | Low (own model) |
| 1H NMR | High (build-time; spin simulation offline) | ±0.2-0.3 ppm | Medium (shift data) |
| 13C NMR | High | A few ppm | Medium |
| MS isotopes | Very high | Exact | None (IUPAC data) |
| MS fragments | Medium (curated) | Qualitative | Low if curated with citations |
| UV λmax | High | ±3-10 nm | Low |
| Polarimetry | High (instrument formula) | As good as the data | Low (NBS C440 public domain) |

---

## 7. Item 6: biochemistry labs

### 7.1 Enzyme kinetics: a new law

- **Form** (Cornish-Bowden, *Fundamentals of Enzyme Kinetics*, 4th ed., Wiley-Blackwell 2012):
  v = kcat [E] m_S / (Km (1 + [I]/Kic) + m_S (1 + [I]/Kiu)) × f_pH × f_T × affinity factor.
  Competitive, uncompetitive and mixed inhibition come from Kic and Kiu. The affinity factor keeps it reversible
  at equilibrium (Haldane). It fits `MAX_ORDERS` 4 (S, E, I, H⁺).
- **pH**: Michaelis-Davidsohn bell, kcat/(1 + [H⁺]/K1 + K2/[H⁺]), using the engine's pH.
- **Temperature**: Arrhenius times irreversible denaturation as a first-order reaction E_active → E_denatured
  (Lumry & Eyring, *J. Phys. Chem.* 58, 110 (1954)), or the Equilibrium Model with T_eq (Peterson et al.,
  *Biochem. J.* 402, 331 (2007), https://pubmed.ncbi.nlm.nih.gov/17092210/). The first-order denaturation uses
  the existing `FirstOrder` law (a high Ea, about 200-400 kJ/mol [typical; verify per enzyme]).
- **Enzyme as a species**: a protein breaks the 1074 g/mol cap (`species.cpp:65`). Represent it as **active-site
  units** with a nominal residue formula (catalyst amounts are micrograms, so the mass error is negligible), or
  as the repeat-unit scheme of §8. Denatured enzyme is a second species with the same formula.
- **Kinetic data**: BRENDA, CC BY 4.0 (https://brenda-enzymes.de/license.php; Chang et al., *Nucleic Acids Res.*
  49, D498 (2021)); SABIO-RK (Wittig et al., *NAR* 46, D656 (2018)). **The values vary widely between
  preparations**: invertase Km for sucrose 25-26 mM (extracellular, BRENDA) against about 6 mM intracellular
  (https://www.brenda-enzymes.org/literature.php?r=136072; https://pmc.ncbi.nlm.nih.gov/articles/PMC7376779).
  Alkaline phosphatase with pNPP: Km 0.02 mM (E. coli) against 1.5 mM (bovine intestinal; Sigma and Merck
  datasheets, https://www.sigmaaldrich.com/US/en/technical-documents/technical-article/protein-biology/western-blotting/alkaline-phosphatase).
  Pin each bench enzyme to **one** primary paper and gate it at that paper's pH, temperature and buffer.

### 7.2 The candidate enzyme labs

| Lab | Readout | Data | Fit |
|---|---|---|---|
| **Alkaline phosphatase + pNPP** | p-nitrophenolate, yellow, 405 nm (ε ≈ 18,000 M⁻¹ cm⁻¹, pH-dependent, pKa ≈ 7.15) **[verify both]** | Km as above. A calf-intestinal pH, buffer and temperature study exists (abstract cited in the vendor search) | **Excellent**: the spectrophotometer, colour and pH all exist. |
| **Catalase + H2O2** | O2 gas into a gas syringe or inverted cylinder; foam; or A240 (UV) | Apparent constants only, non-Michaelis-Menten at high [H2O2]; turnover 5.4×10⁴ to 8.3×10⁵ s⁻¹ across 16 catalases (Switala & Loewen, *Arch. Biochem. Biophys.* 401, 145 (2002)); assay method Aebi, *Methods Enzymol.* 105, 121 (1984) | **Very good**: gas evolution and bubbles are engine strengths (Stage 45 boiling bubbles, gas exchange). Use the first-order-in-H2O2 regime plus inactivation. |
| **Invertase + sucrose** | Polarimetry (§6.5) or DNS reducing sugar at 540 nm (Miller, *Anal. Chem.* 31, 426 (1959)) | Km 25-26 mM (BRENDA) | **Good** after isomer identity (glucose and fructose). |
| **Amylase + starch** | Starch-iodine blue fading | Starch exceeds the cap, so it is a repeat-unit polymer. The starch-triiodide complex spectrum is needed (the triiodide spectrum exists) | Good visually. Kinetics are calibrated (starch "units"). |
| **Bradford assay** | Coomassie G-250, 465 → 595 nm on binding (Bradford, *Anal. Biochem.* 72, 248 (1976); mechanism: Compton & Jones, *Anal. Biochem.* 151, 369 (1985) [verify]) | Dye (≈854 g/mol, under the cap); the bound and free dye spectra | **Good**: a binding equilibrium, spectra, a non-linear standard curve. Protein is "units" (residues). |
| **SDS-PAGE and electrophoresis** | Bands vs log M (Weber & Osborn, *J. Biol. Chem.* 244, 4406 (1969); Laemmli, *Nature* 227, 680 (1970); Ferguson plot, Rodbard & Chrambach, *PNAS* 65, 970 (1970)) | Calibration of marker proteins | **Medium**: analytic bands (like §5.5) driven by a field (circuits exist, Stage 110) and a stain. Mostly a dedicated instrument; little of the core is used. |
| **Buffers at physiological conditions** | pH meter | **Goldberg, Kishore & Lennen, *J. Phys. Chem. Ref. Data* 31, 231 (2002)**: pK, ΔrH° and ΔrCp° at 298.15 K for 64 buffers (Tris, HEPES, MOPS, phosphate…), valid about 274-350 K (https://www.nist.gov/publications/thermodynamic-quantities-ionization-reactions-buffers-water; https://srd.nist.gov/jpcrdreprint/1.1416902.pdf) | **Excellent**: the same form the engine uses for water's ionisation (`SolutionDef::ionisation_h/g/cp`, `species.hpp:151-154`) and for weak acids. Tris's large temperature coefficient comes free. Limitation: Pitzer parameters are at 25 °C only, so ionic strength 0.15 M at 37 °C gets Debye-Hückel extrapolation. |
| **DNA extraction** | Visible white strands at the ethanol interface | Qualitative; DNA exceeds the cap | **Poor** physically (a polyelectrolyte precipitating; the Born term of Stage 130 is the nearest physics). Script it as an event, or defer. |

---

## 8. Item 7: polymers

### 8.1 State: repeat units plus moments

- Polymer species "X_unit" with the repeat unit's formula (styrene C8H8, 104 g/mol). The **unit count is the
  conserved ledger quantity** (atoms balance exactly: monomer(l) → unit(s or l)). End groups, such as initiator
  fragments, are species of their own. Their count gives the chain count.
- Per polymer per cell, non-conserved state: the moments λ0 (chains), λ1 (= units) and λ2. Mn = M0 λ1/λ0,
  Mw = M0 λ2/λ1, Đ = Mw/Mn. This is the method of moments (Ray, *J. Macromol. Sci., Rev. Macromol. Chem.* C8, 1
  (1972)). Precedent for non-conserved per-species state: `CellState::particles` (`world.hpp:43-47`).
- **Step-growth** needs no λ2 tracking: with conversion p, the Flory most-probable distribution is analytic
  (Flory, *JACS* 58, 1877 (1936)). Xn = 1/(1 − p) (Carothers, *Trans. Faraday Soc.* 32, 39 (1936)) and
  Đ = 1 + p. Kinetics follow functional groups as species (the principle of equal reactivity), e.g.
  polyesterification (Flory, *JACS* 61, 3334 (1939)). Gelation for branched systems: Flory, *JACS* 63, 3083
  (1941); Stockmayer, *J. Chem. Phys.* 11, 45 (1943).

### 8.2 The labs

| Lab | Physics | Data | Fit |
|---|---|---|---|
| **Nylon 6,10 at an interface** ("the nylon rope trick", Morgan & Kwolek, *J. Chem. Educ.* 36, 182 (1959), doi:10.1021/ed036p182) | Sebacoyl chloride in hexane or cyclohexane over aqueous hexamethylenediamine (+ base for the HCl); a film at the interface, diffusion-limited | Rate is transport-limited, so it is **calibrated** to the demonstration's timings. Cyclohexane exists in the engine | **Good**: a split-liquid interface (layers exist), a rate like `Surface`'s transport term (area × D/δ × c). Pulling the rope is a new gesture. |
| **Polystyrene and PMMA by free-radical polymerisation** | Initiator decomposition (kd); propagation kp; termination kt; Rp = kp[M](f kd [I]/kt)^½; kinetic chain length gives Mn; the gel (Trommsdorff) effect; exotherm | kp: the IUPAC PLP-SEC benchmarks, styrene (Buback et al., *Macromol. Chem. Phys.* 196, 3267 (1995)) and MMA (Beuermann et al., *Macromol. Chem. Phys.* 198, 1545 (1997)), reanalysed with inter-laboratory errors (Beuermann et al., *Polym. Chem.* 13, 1891 (2022), doi:10.1039/D2PY00147K: standard errors 0.08 in ln kp(25 °C) and 1.4 kJ/mol in Ea). kd for AIBN and BPO: Polymer Handbook or vendor data [verify]. Gel effect: O'Neil & Torkelson, *Trends Polym. Sci.* 5, 349 (1997) | **Good** with the liquid law (§4.2). Half-orders are allowed (`species.cpp:468`). The exotherm and thermal runaway in a test tube use the engine's thermal strengths. Viscosity rising with conversion needs Mark-Houwink (below). |
| **Slime (PVA + borax)** | Borate-diol dynamic cross-links; B(OH)4⁻ is the cross-linker (pH dependent); a viscoelastic Maxwell fluid | Casassa, Sarquis & Van Dyke, *J. Chem. Educ.* 63, 57 (1986); Koike et al., *Macromolecules* 28, 2339 (1995) (a single Maxwell element, https://pmc.ncbi.nlm.nih.gov/articles/PMC8293174) | **Chemistry good, mechanics poor**: needs B. The cross-link equilibrium and a viscosity law are feasible, but stretching or bouncing a gel needs solid mechanics the engine does not have. Deliver the chemistry plus flow (high-viscosity liquid) and leave deformation as Open. |
| **Viscometry (Ostwald or Ubbelohde)** | Flow time ∝ η/ρ (Hagen-Poiseuille). [η] from the Huggins (*JACS* 64, 2716 (1942)) and Kraemer extrapolations. Mark-Houwink [η] = K M^a | Wagner's critically evaluated relations: atactic PS, *J. Phys. Chem. Ref. Data* 14, 1101 (1985) (https://srd.nist.gov/jpcrdreprint/1.555740.pdf); linear PE, 14, 611 (1985); PMMA, 16, 165 (1987). The Polymer Handbook (Brandrup, Immergut & Grulke, 4th ed., 1999) is a licensed book. PS in THF at 30 °C: K = 0.01363 mL/g, a = 0.714 (a teaching handout, https://www.chemie.uni-bonn.de/hoeger/de/lehre-hoeger/gel-permeation-chromatography-gpc-2017.pdf) [verify against a primary source] | **Excellent**: tube flow with viscosity exists (Stage 79 conduits; `conduit.hpp`). A capillary viscometer is a tube with a timed meniscus. Needs a liquid's viscosity to depend on its polymer content and Mw, which is a change to `LiquidDef::viscosity` (`species.hpp:113`), today a table of T alone. |
| **Tg** | Fox-Flory, Tg = Tg∞ − K/Mn (Fox & Flory, *J. Appl. Phys.* 21, 581 (1950); K ≈ 0.84-1×10⁵ for PS, https://pmc.ncbi.nlm.nih.gov/articles/PMC6742816). Group contribution: Van Krevelen & te Nijenhuis, *Properties of Polymers*, 4th ed. (Elsevier 2009) | Tg∞ (PS ≈ 373 K [verify]) | **Medium**: a DSC trace needs a Cp step at Tg, so Cp(T) (§3) becomes a function of state. Otherwise a visual change (glassy or rubbery), which the renderer cannot yet show mechanically. |

---

## 9. Strain on caps and budget (summary)

| Resource | Today | R2 need | Action |
|---|---|---|---|
| Species identity | formula + phase | isomers, enantiomers | ids in equations; structure + phase uniqueness (`datagen.cpp:342`, `668-679`) |
| Species count | 209 | +150-400 for a full organic, bio and polymer course | dense per-cell vectors (`world.hpp:41`) → sparse active sets or per-bench subsets; profile first (cf. the Speed stage 132 memory) |
| Molar mass | < 1074 g/mol | polymers, proteins, starch, DNA | repeat units + chain moments (§8.1); enzymes as active-site units |
| MAX_ELEMENTS | 28/32 | + B, (F), (D) | fits at 31; going to 64 is mechanical |
| MAX_LIQUIDS | 6/8 | 20-40 | raise to 32-64, and UNIFAC in place of n² measured pairs |
| MAX_TERMS / MAX_ORDERS | 8 / 4 | fine | none |
| MAX_PARTICLES | 128 | each neutral organic solute takes one | likely raise |
| Rate laws | 6 | + liquid-mixture law, + Michaelis-Menten, + a solvent-Y modifier | three contained additions |
| Activity | Pitzer 25 °C, NRTL, Born | UNIFAC; solutes shared across layers | the largest kernel change in R2 |
| Optics | visible, LWIR, unpolarised | UV and mid-IR spectra for instruments; polarimeter | **instrument-only** spectra; the renderer is untouched |
| Thermo | constant Cp | Cp(T) for heated organics and Tg | Shomate or NASA-7 form |
| Per-step cost | ≈3 ms budget | UNIFAC γ per cell (≈10³ flops); liquid law per reaction; analytic bands O(spots); spectra precomputed | comfortably inside budget, provided species iteration stays sparse |

---

## 10. Data availability (estimate)

| Need | Availability | Notes |
|---|---|---|
| ΔfH°, S°, Cp for about 100 common lab organics (liquid and gas) | **High** (NIST WebBook; Domalski-Hearing; Pedley) | Cite per value. Burcat for gas NASA-7 (non-commercial only). |
| Tb, Tm, ΔHvap, ΔHfus, Antoine | **High** (NIST WebBook phase-change pages) | |
| NRTL pairs for common solvent pairs | **Medium** (the Gmehling DECHEMA Chemistry Data Series is a licensed book; journal papers per pair) | UNIFAC public parameters as the fallback (2016 revision). |
| log P and partition | **High** for octanol-water (Sangster 1989); **medium** for other solvent pairs (UFZ-LSERD system equations) | |
| Teaching-reaction kinetics | **Mixed**: saponification, t-BuCl, chromic acid, sucrose inversion, Diels-Alder (coloured), NaBH4 and Grignard formation are measured; aspirin, aldol and nylon are calibrated | |
| Enzyme Km and kcat | **Medium, preparation-specific** (BRENDA CC BY; datasheets) | One paper per bench enzyme. |
| Buffer thermodynamics | **Excellent** (Goldberg 2002, 64 buffers) | |
| Polymer kp, Mark-Houwink, Tg | **High** for PS and PMMA (IUPAC benchmarks, Wagner JPCRD), **medium** for PVA and nylon | |
| Spectra (IR, NMR, MS) | **Plenty measured but licence-restricted** | Model-generated, gate-checked against cited peak positions. |

---

## 11. Recommended order (each line a candidate stage or group of stages)

1. **Identity**: ids in equations, structure+phase uniqueness, an optional `smiles` column, a datagen SMILES
   subset parser (formula check, isomorphism). No runtime change. Unblocks everything.
2. **Aqueous organic kinetics with existing laws**: ethyl acetate saponification (conductivity), chromic-acid
   oxidation (colour), t-BuCl solvolysis (a Y modifier on `FirstOrder`, with a bromothymol blue readout). Gate each at
   its source's conditions.
3. **Biochemistry, part one**: a Michaelis-Menten law (inhibition, pH bell, denaturation), Goldberg buffers,
   alkaline phosphatase + pNPP, catalase + O2. A polarimeter instrument, sucrose inversion (acid and invertase).
4. **The organic liquid phase**: the liquid-mixture rate law, MAX_LIQUIDS raised, UNIFAC as the fallback activity
   model, Cp(T). Then Fischer esterification (reflux) and the aspirin prep (calibrated), with B added for NaBH4.
5. **Separation**: solute partition across layers (log P and LSER), acid-base extraction, recrystallisation (SLE),
   melting-point block (emergent depression), fractional column, steam distillation (gate: benzene-water 69.3 °C),
   TLC and column as analytic bands (iodine stain; a coloured ferrocene column).
6. **Identification**: an FTIR instrument (mid-IR, synthetic group bands), 1H and 13C NMR (precomputed, spin
   simulation offline), MS (exact isotopes plus curated fragments), UV-Vis (Woodward-Fieser plus data).
7. **Polymers**: repeat units plus moments, the nylon rope (an interface law), PS and PMMA radical polymerisation
   (exotherm, gel effect), capillary viscometry (Mark-Houwink; the existing tube flow), slime chemistry, Tg by DSC.
8. **Later or deferred**: nitration (strong-acid activity), SDS-PAGE (analytic bands plus a field), Bradford (a
   binding equilibrium), amylase-starch, DNA extraction (scripted), runtime reaction templates (never; build time
   only), gel mechanics.

### Fit grades at a glance

| Very good now or soon | Good after identity and the liquid law | Medium | Poor or defer |
|---|---|---|---|
| saponification, chromic acid, t-BuCl SN1, buffers, AP/pNPP, catalase, sucrose inversion (+polarimeter), viscometry | Fischer ester, aspirin, NaBH4, Grignard, Diels-Alder, extraction, recrystallisation, melting point, fractional and steam distillation, TLC and column, IR, NMR, MS, nylon rope, PS/PMMA | aldol, SN2 in acetone, Bradford, amylase, SDS-PAGE, Tg, UV-Vis | nitration, DNA extraction, slime mechanics, runtime templates, specific-rotation prediction |

---

## 12. Open questions for the user

- **Is the game, or will it be, commercial or closed-source?** That decides Burcat (non-commercial),
  nmrshiftdb2 (open-source-only data), SDBS (non-commercial) and bulk NIST spectra (needs permission).
- Is a 2.5-25 µm instrument-only IR spectrum acceptable under "everything physical is spectral", given the
  renderer would not use it? The same question applies to UV below 380 nm.
- Should estimated thermodynamics be allowed at all (a new `estimated` class in `sources.json`), or should every
  species need measured data, so that species without data are simply not offered?

---

## References (by section)

**Structure**: Weininger 1988 *JCICS* 28:31; Weininger et al. 1989 *JCICS* 29:97; Morgan 1965 *J. Chem. Doc.* 5:107;
Schneider, Sayle & Landrum 2015 *JCIM* 55:2111 (https://core.ac.uk/works/48817800); Heller et al. 2015
*J. Cheminform.* 7:23; InChI MIT licence https://iupac.org/inchi-1-07-available-on-github/; OpenSMILES
http://opensmiles.org/opensmiles.html; RDKit https://github.com/rdkit/rdkit,
https://www.rdkit.org/docs/_sources/Install.md.txt; O'Boyle et al. 2011 *J. Cheminform.* 3:33 (Open Babel);
Coley et al. 2019 *JCIM* 59:2529 (rdchiral); Daylight theory manual https://www.daylight.com/dayhtml/doc/theory/.

**Thermo**: Joback & Reid 1987 *Chem. Eng. Commun.* 57:233; https://en.wikipedia.org/wiki/Joback_method;
Constantinou & Gani 1994 *AIChE J.* 40:1697; Marrero & Gani 2001 *Fluid Phase Equilib.* 183-184:183; UKZN
comparison https://researchspace.ukzn.ac.za/items/87579916-3f77-433e-acd4-bc0e3d3324be; Cohen & Benson 1993
*Chem. Rev.* 93:2419; Domalski & Hearing 1993 *JPCRD* 22:805 (https://srd.nist.gov/jpcrdreprint/1.555927.pdf); NIST
group additivity https://webbook.nist.gov/chemistry/grp-add/s-and-p/; NIST WebBook https://webbook.nist.gov/chemistry/,
FAQ https://webbook.nist.gov/chemistry/faq.html; Burcat & Ruscic ANL-05/20 https://www.osti.gov/biblio/925269,
https://respecth.elte.hu/burcat.php.

**Kinetics**: Das et al. 2011 *Int. J. Chem. Kinet.* 43:648; https://is.muni.cz/el/sci/jaro2022/C5760/um_eng/eng_instructions_of_exercises/07c_Saponification.pdf;
Yuniwati 2023 https://zenodo.org/records/8046741; Beula & Sai 2014 doi:10.1080/00194506.2014.975761; Edwards 1950
*Trans. Faraday Soc.* 46:723; Grunwald & Winstein 1948 *JACS* 70:846; Fainberg & Winstein 1956 *JACS* 78:2770;
https://en.wikipedia.org/wiki/Grunwald%E2%80%93Winstein_equation; Rogers, Hill, Fujiwara et al. 1980 *JACS* 102:217;
Rogers, Deutch & Whitesides 1980 *JACS* 102:226; Sauer, Wiest & Mielert 1964 *Chem. Ber.* 97:3183; Weiss & Touchette
1990 *J. Chem. Educ.* 67:707 (https://chemlab.truman.edu/?p=796); Westheimer & Novick 1943 *J. Chem. Phys.* 11:506;
https://chemlab.truman.edu/?p=786; Wigfield & Phelps 1972 *J. Chem. Soc. Perkin 2* 680; sucrose inversion
https://www.vanderbilt.edu/AnS/Chemistry/Tellinghuisen/Chem236/Expt2.pdf,
https://pubs.rsc.org/en/Content/ArticleLanding/1971/J2/J29710001163.

**Separation**: Abraham 1993 *Chem. Soc. Rev.* 22:73; UFZ-LSERD https://web.app.ufz.de/compbc/lserd/public/start/;
Sangster 1989 *JPCRD* 18:1111; Mannhold et al. 2009 *J. Pharm. Sci.* 98:861 (https://pubmed.ncbi.nlm.nih.gov/18683876/);
Fredenslund, Jones & Prausnitz 1975 *AIChE J.* 21:1086; Constantinescu & Gmehling 2016 *JCED* 61:2738;
https://arxiv.org/html/2412.12962v1; Fenske 1932 *Ind. Eng. Chem.* 24:482; steam distillation
https://app.jove.com/t/11204 and the LibreTexts page above; Martin & Synge 1941 *Biochem. J.* 35:1358; van Deemter et
al. 1956 *Chem. Eng. Sci.* 5:271; Soczewiński 1969 *Anal. Chem.* 41:179; Snyder 1968 (Dekker);
https://era.library.ualberta.ca/items/37f9145c-a83e-494c-bf14-9f6bfbfc5c9c/download/4c21df46-5516-48ed-959d-bbc15db62dfc.

**Spectra**: Socrates 2001 (Wiley); SDBS https://sdbs.db.aist.go.jp/Htmls/faq_eng.html,
https://guides.library.upenn.edu/Spectra; Sharpe et al. 2004 *Appl. Spectrosc.* 58:1452; Pretsch et al. 2009
(Springer); Grant & Paul 1964 *JACS* 86:2984; Bremser 1978 *Anal. Chim. Acta* 103:355; Kuhn et al. 2008 *BMC
Bioinformatics* 9:400 (https://pmc.ncbi.nlm.nih.gov/articles/PMC2605476); Sajed et al. 2024
https://pmc.ncbi.nlm.nih.gov/articles/PMC11123270/; nmrshiftdb2 licence https://sourceforge.net/p/nmrshiftdb2/blog;
Karplus 1959 *J. Chem. Phys.* 30:11; Meija et al. 2016 *Pure Appl. Chem.* 88:293; McLafferty & Tureček 1993; Allen
et al. 2015 *Metabolomics* 11:98; CFM-ID benchmark https://pmc.ncbi.nlm.nih.gov/articles/PMC9064193; Woodward 1941
*JACS* 63:1123; https://www.jove.com/science-education/13027/uvvis-spectroscopy-woodwardfieser-rules;
https://pubs.rsc.org/en/content/articlehtml/2026/dd/d5dd00382b; Taniguchi & Lindsey 2018 *Photochem. Photobiol.*
94:290; Bates 1942 NBS Circular C440.

**Biochemistry**: Cornish-Bowden 2012 (Wiley-Blackwell); Lumry & Eyring 1954 *J. Phys. Chem.* 58:110; Peterson et al.
2007 *Biochem. J.* 402:331 (https://pubmed.ncbi.nlm.nih.gov/17092210/); BRENDA licence https://brenda-enzymes.de/license.php,
Chang et al. 2021 *NAR* 49:D498; Wittig et al. 2018 *NAR* 46:D656; invertase
https://www.brenda-enzymes.org/literature.php?r=136072, https://pmc.ncbi.nlm.nih.gov/articles/PMC7376779;
alkaline phosphatase datasheet https://www.sigmaaldrich.com/US/en/technical-documents/technical-article/protein-biology/western-blotting/alkaline-phosphatase;
Switala & Loewen 2002 *Arch. Biochem. Biophys.* 401:145; Aebi 1984 *Methods Enzymol.* 105:121; Miller 1959 *Anal.
Chem.* 31:426; Bradford 1976 *Anal. Biochem.* 72:248; Compton & Jones 1985 *Anal. Biochem.* 151:369; Weber & Osborn
1969 *JBC* 244:4406; Laemmli 1970 *Nature* 227:680; Rodbard & Chrambach 1970 *PNAS* 65:970; Goldberg, Kishore &
Lennen 2002 *JPCRD* 31:231 (https://srd.nist.gov/jpcrdreprint/1.1416902.pdf).

**Polymers**: Carothers 1936 *Trans. Faraday Soc.* 32:39; Flory 1936 *JACS* 58:1877; Flory 1939 *JACS* 61:3334;
Flory 1941 *JACS* 63:3083; Stockmayer 1943 *J. Chem. Phys.* 11:45; Ray 1972 *J. Macromol. Sci. C* 8:1; Morgan &
Kwolek 1959 *J. Chem. Educ.* 36:182 (https://en.wikipedia.org/wiki/Nylon_rope_trick); Buback et al. 1995 *Macromol.
Chem. Phys.* 196:3267; Beuermann et al. 1997 *Macromol. Chem. Phys.* 198:1545; Beuermann et al. 2022 *Polym. Chem.*
13:1891 (https://pubs.rsc.org/en/content/articlehtml/2022/py/d2py00147k); O'Neil & Torkelson 1997 *Trends Polym.
Sci.* 5:349; Casassa, Sarquis & Van Dyke 1986 *J. Chem. Educ.* 63:57; Koike et al. 1995 *Macromolecules* 28:2339;
https://pmc.ncbi.nlm.nih.gov/articles/PMC8293174; Huggins 1942 *JACS* 64:2716; Wagner 1985 *JPCRD* 14:1101
(https://srd.nist.gov/jpcrdreprint/1.555740.pdf), 14:611, and 1987 16:165; Brandrup, Immergut & Grulke, *Polymer
Handbook*, 4th ed. (1999); Fox & Flory 1950 *J. Appl. Phys.* 21:581; https://pmc.ncbi.nlm.nih.gov/articles/PMC6742816;
Van Krevelen & te Nijenhuis 2009 (Elsevier).
