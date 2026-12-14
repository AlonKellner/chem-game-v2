# Upper years: organic chemistry, biochemistry, polymers

**Requirements:** R-Y2-ORG, R-Y3-BIO and R-Y3-POLY (`REQUIREMENTS.md`).
**Status:** a gap analysis and design. Nothing here is built.
**Stage:** 141 (2026-12-02).
**Research**, with every rate constant's citation, the licensing of each database, the spectra's accuracy and the
caps: `research/R2_organic_bio_polymer.md`. **What is taught**, and how often: `research/R1_curricula.md` §2–3.

The user, 2026-12-02: "As you said, second year and third year have big blindspots, particularly organic,
biochemistry, polymers".

## 1. What the courses teach

From the curriculum survey (R1). Ten organic courses were seen; biochemistry and polymer sources are thin.

| Course | The most common labs |
|---|---|
| Organic I and II (year 2) | Recrystallisation and melting point; extraction (acid–base); simple and fractional distillation; TLC and column chromatography; Grignard, Wittig, aldol, Fischer esterification (6 of 10 courses each); SN1 and SN2; aspirin; Diels–Alder; reduction with NaBH4; identifying unknowns by IR and NMR (6 of 10) |
| Biochemistry (year 3) | Enzyme kinetics (Michaelis–Menten, inhibition, pH and temperature); buffers; protein assays (Bradford); electrophoresis; sugars and polarimetry |
| Polymers (where taught) | Nylon 6,10 at an interface; radical polymerisation of styrene or MMA; molar mass by viscometry; Tg; PVA–borate slime |

## 2. The blocker: a species has no identity beyond its formula

- **The constraint.** A species is keyed by `formula + "(" + phase + ")"`, and a second species with the same key is
  refused (`native/datagen/datagen.cpp:342-345`). Reactions name species by that key (`datagen.cpp:668-679`).
- **What it rules out:** ethanol beside dimethyl ether; 1- beside 2-propanol; glucose beside fructose; any two
  enantiomers. Isomers cannot exist.
- **Done, Stage 470** (`docs/TDD_470_SPECIES_BY_ID.md`): the three steps below, with a `form` for what a constitution
  does not tell (stereoisomers, a solid's forms); functional groups come with the estimator that reads them.
- **The fix is small, and comes first:**
  1. Species are named by **id** in reactions. The formula stays only as the ledger's atom vector.
  2. Uniqueness becomes structure plus phase.
  3. An optional **`smiles` column** in `data/species.json`. A dependency-free SMILES subset parser in `chem_datagen`
     (about 1–2 k lines) checks the atom counts against the formula and gives functional groups, which the
     thermodynamic estimates, UNIFAC, IR bands and NMR need.
- **The runtime core stays structure-free.** Structure is used at build time only (memory: precompute before
  runtime). RDKit is an optional offline cross-check, not a build dependency.
- **Shared with the editor.** The same id change unblocks fictional reagents in packs (`EDITOR.md` §2.8). It is one
  stage for both.

## 3. What else the engine lacks, and the fix for each

| Need | Today | Fix |
|---|---|---|
| A rate law in an organic liquid | `Solution` orders must be aqueous (`species.cpp:451-467`); `Gas` orders must be gases | A **liquid-mixture law**: Arrhenius × Π c_j^n in mol/L of the cell's liquid mixture × V × the affinity factor, beside `Gas` (`species.hpp:281-287`). Needed by esterification, SN2 in acetone, Grignard addition, Diels–Alder and radical polymerisation |
| Solvents | `MAX_LIQUIDS` 8, 6 used; NRTL pairs measured one by one | Raise to 32–64. **UNIFAC** (public 2016 parameters) as the activity model where no measured pair exists. This is the largest kernel change of this track |
| Extraction | Two liquids split into layers, but a dissolved solute is not shared between them (`thermo.hpp:63-66`) | Solute partition across layers by activity (log P from Sangster 1989 for octanol–water; LSER system equations for other pairs) |
| Thermodynamics of organics | Constant Cp | **Measured** values for every species a student isolates, weighs, boils or titrates (NIST WebBook, Domalski–Hearing, Pedley). Estimates (Constantinou–Gani in datagen) only for intermediates, under a new `estimated` class in `sources.json`, gated on 10–20 measured compounds. Cp(T) in Shomate or NASA-7 form. **Why not estimates for everything:** Joback's boiling points are off by about 21 K on average, Constantinou–Gani's by about 13 K, and a 2–5 kJ/mol error in ΔHf moves K by a factor of 2–7 |
| Elements | 28 of 32 | B (NaBH4, borax), possibly F and D. Fits at 31; going past 32 is mechanical |
| Macromolecules | Molar mass capped near 1074 g/mol (`species.cpp:65-67`) | **Repeat units plus moments.** The unit count is the conserved quantity; λ0, λ1 and λ2 are non-conserved state per polymer per cell, giving Mn, Mw and Đ. `CellState::particles` (`world.hpp:43-47`) is the precedent. Enzymes are active-site units with a nominal formula |
| Species count | 209, in dense per-cell vectors (`world.hpp:41`) | +150–400 for a full course: per-bench subsets or sparse active sets. Profile first (Stage 132's speed work) |
| Spectra to identify a compound | Visible light plus 8–14 µm in the scene | **Instrument-only** spectra precomputed at build time; the renderer is untouched (§5) |
| Chirality | None | Enantiomers as distinct ids (§2), and a polarimeter computing α from specific rotations (NBS C440 data, public domain) |
| Enzymes | No law | **Michaelis–Menten** with competitive, uncompetitive and mixed inhibition, a pH bell and first-order denaturation (Lumry–Eyring), reversible through the affinity factor. It fits `MAX_ORDERS` 4 |

## 4. The labs, by how near they are

| Near: existing laws or one small addition | After identity and the liquid law | Medium | Defer |
|---|---|---|---|
| Ethyl acetate saponification (conductivity; `Solution`); chromic-acid oxidation (colour; Westheimer and Novick 1943); t-BuCl solvolysis (`FirstOrder` × 10^(m·Y), the Grunwald–Winstein table; bromothymol blue shows the HCl); biological buffers (Goldberg et al. 2002, 64 buffers in the engine's own form); alkaline phosphatase with pNPP (spectrophotometer); catalase (O2 into a gas syringe); sucrose inversion (with the polarimeter and the isomer fix); capillary viscometry (Stage 79's tube flow) | Fischer esterification (reflux; K ≈ 4–5.5); aspirin (rate **calibrated** to lab timings: no clean measured kinetics); NaBH4 reduction (+B); Grignard (formation as `Surface` on the magnesium lump, transport-limited per Rogers et al. 1980); Diels–Alder (a coloured dimerisation at 460 nm, Weiss and Touchette 1990); extraction; recrystallisation; melting point and its depression (emergent from solid–liquid equilibrium); fractional and steam distillation (gate: benzene–water at 69.3 °C); TLC and column; IR, NMR, MS; nylon rope; polystyrene and PMMA (IUPAC PLP-SEC kp benchmarks) | Aldol (dibenzalacetone); SN2 in acetone; Bradford; amylase and starch; SDS-PAGE; Tg by DSC (needs Cp(T)); UV-Vis | Nitration (activity in concentrated acid lies outside Pitzer's range); DNA extraction; slime's mechanics (gel deformation needs solid mechanics); reaction templates at runtime (never: build time only); predicting specific rotation |

**Chromatography and electrophoresis as analytic bands, not cells.** A band is a Gaussian moving at Rf × front, or
at mobility × field, and widening by plate height. This is the user's preferred form (memory: gradients as profiles)
and costs almost nothing per step. The analytical track's plate chain (`UPPER_YEARS_ANALYTICAL_PHYSICAL.md` §2.3) is
the same model with cells only where the band is. Which representation is used where is decided in that stage.

## 5. Identifying a compound: spectra

| Spectrum | How | Accuracy | Licence risk |
|---|---|---|---|
| IR | Group frequencies from the SMILES, precomputed | ±10–30 cm⁻¹; no fingerprint | Low (own model) |
| ¹H NMR | Increments or HOSE codes; spin simulation offline | ±0.2–0.3 ppm | Medium (shift data) |
| ¹³C NMR | The same | a few ppm | Medium |
| MS isotope pattern | Exact, from IUPAC isotopic data | exact | none |
| MS fragments | Curated, with citations | qualitative | low |
| UV λmax | Woodward–Fieser plus data | ±3–10 nm | low |
| Polarimetry | The instrument's formula | as good as the data | low |

- **Measured libraries carry licence terms.** SDBS is non-commercial; nmrshiftdb2 data is open-source-only; the NIST
  spectra need permission in bulk; the Burcat thermo database is non-commercial.
- **So the safe route is model-generated spectra,** each gate-checked against a few cited peak positions.
- **These spectra are shown by instruments only** (an FTIR, an NMR, a mass spectrometer, a UV-Vis). The scene's
  optical pass keeps its visible and 8–14 µm range. **The user approved this on 2026-12-02.**

**The game is open source (the user, 2026-12-02: "open source for now, but if that proves bad for the purpose of
using some critical data - I'm open to suggestions"). The suggestion (R-LIC-1, T-LIC-1):**
1. **Licence the data as well as the code.** Choose a licence for the code and one for `data/` (a CC BY-style
   licence suits data). Give every `data/sources.json` entry a `licence` field naming its source's terms, and have the
   ctest `data_sources` refuse an entry without one. NIST's Standard Reference Data carry terms of their own (the
   Standard Reference Data Act), so each NIST dataset is checked, not assumed free.
2. **Prefer what the repo already does:** individual measured values cited from papers and held by gate tests, and
   spectra generated by the game's own models and checked against a few cited peaks. Neither copies a library.
3. **Keep any library with non-commercial, share-alike-incompatible or no-redistribution terms out of the repo**
   (SDBS, Burcat, bulk NIST spectra). If one is ever critical, it becomes an **optional download** the game reads when
   present and does without otherwise. The model is the fallback, so the open game stays whole.
4. **Before a public release,** these choices deserve a licence review by someone qualified. This document is not
   legal advice.

## 6. Order of work

1. **Identity.** Ids in equations, structure plus phase uniqueness, and the `smiles` column with its parser. No
   runtime change; it unblocks everything after it.
2. **Aqueous organic kinetics on existing laws:** saponification, chromic acid, and t-BuCl with a Y modifier. Each
   is gated at its source's conditions.
3. **Biochemistry I:** the Michaelis–Menten law, Goldberg's buffers, alkaline phosphatase, catalase, the polarimeter,
   and sucrose inversion (acid, then invertase).
4. **The organic liquid phase:** the liquid-mixture law, more liquid slots, UNIFAC and Cp(T). Then esterification
   (reflux) and aspirin (calibrated); boron for NaBH4.
5. **Separation:** partition across layers, acid–base extraction, recrystallisation, the melting-point block (T10),
   the fractionating column, steam distillation, and TLC and column as bands.
6. **Identification:** an FTIR, NMR, MS and UV-Vis as instruments.
7. **Polymers:** repeat units and moments, the nylon rope (an interface law calibrated to the demonstration), PS
   and PMMA (exotherm, gel effect), viscometry with Mark–Houwink (Wagner's JPCRD relations), the slime's chemistry,
   and Tg.
8. **Deferred:** nitration, SDS-PAGE, Bradford, amylase, DNA extraction, and gel mechanics.

**Data.** Every measured rate gets its gate at the source's conditions in `native/tests/test_measured.cpp`. Several
values in the research are marked [verify] and enter `data/` only once read at their primary source. These include
t-BuCl's k0, sucrose inversion's Ea and pNPP's ε. **Enzyme constants vary widely between preparations.** Invertase's
Km for sucrose is 25 mM against about 6 mM; alkaline phosphatase's is 0.02 mM against 1.5 mM. Each bench enzyme
must therefore be pinned to one primary paper and gated at its pH, temperature and buffer.

## 7. Open: questions for the user

1. ~~Commercial or closed-source?~~ **Answered 2026-12-02:** open source for now; the suggestion is in §5.
2. ~~Instrument-only spectra?~~ **Answered 2026-12-02: yes.**
3. ~~**Estimated thermodynamics.** Allowed under an `estimated` class? Or must every offered species have measured
   data, so a species without it is simply not offered?~~ **Answered 2026-12-14:** allowed, as the fallback under
   every measured value, scored against what is measured and marked on the screen (`GENERAL_LAWS.md`). §3's "measured
   for every species a student isolates" stays the aim for official packs.
4. **Slime and other gels.** Chemistry and flow only, with deformation left open, or a mechanics stage?
