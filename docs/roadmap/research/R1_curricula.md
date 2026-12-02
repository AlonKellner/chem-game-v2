> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R1: Which laboratory experiments universities teach (years 1-3), compared with the repo

Research date 2026-12-02. Limits on the method:
- **Search budget.** The shared web-search budget (200 calls for the turn) ran out early, used up partly by two sub-researchers (years 2 and 3). After that I could only fetch URLs that were already known.
- **Blocked sites.** acs.org returned 403 (bot block). The Toronto syllabus PDFs, Purdue's course packets (404 now), Florida State's index pages (403) and rsc.org (403) were also unreachable.
- **Where the evidence is weak.** First-year experiment lists are well sourced for North America. UK, EU and Australian first-year pages give the format (hours, assessment) but not the experiment titles. Rows that rest on a search-result snippet only are marked (s).

Repo state read for the comparison:
- `data/experiments.json`: 75 shipped experiments.
- `docs/CURRICULUM.md`: the 54-experiment canon (rows 1-54, plus 54b).

---

## 0. The ACS Guidelines and other frameworks

| Point | Source |
|---|---|
| 400 hours of lab beyond the introductory lab. It must cover at least 4 of the 5 subdisciplines (analytical, biochemistry, inorganic, organic, physical) and include "synthesis of molecules, measurement of chemical properties, determination of structures, hands-on experience with modern instrumentation …, data analysis, and computational modeling" (§5.6) | ACS Guidelines 2015: https://dchas.org/wp-content/uploads/2017/07/ACS-Guidelines-for-Bachelors-Degree-Programs-2015.pdf ; the same §5.6 at https://www.fmarion.edu/wp-content/uploads/2016/07/4.4-8-American-Chemical-Society-Guidelines-and-Procedures-for-Bachelors-Degree-Programs-2015-p.-12.pdf |
| Introductory (general chemistry) labs must teach "safe practices, keeping a notebook, use of electronic balances and volumetric glassware, preparation of solutions, chemical measurements using pH electrodes and spectrophotometers, data analysis, and report writing" (§5.2) | ACS 2015 (dchas URL above) |
| In-depth lab courses involve "experiment design, execution, data analysis, and use of the chemical literature", and students are "typically in the laboratory for at least six hours per week" (§5.4). Virtual labs that replace hands-on work cannot count toward the 400 hours | ACS 2015 |
| On-site instrumentation must include NMR, plus 4 of 5 categories: optical molecular spectroscopy (FT-IR, fluorescence, Raman, UV-Vis); optical atomic spectroscopy (AA, ICP-AES); mass spectrometry; chromatography (GC, GPC, HPLC, IC, CE, SEC); electrochemistry (potentiometry, amperometry, coulometry, voltammetry). Supplemental instruments: Schlenk line/dry box, DSC/TGA, XRD, microscopy, thermocyclers (§4.2) | ACS 2015 |
| Student skills (§7): problem solving (design experiments, "analyze data using appropriate statistical methods, understand the fundamental uncertainties"), chemical literature, laboratory safety (SDS, PPE, hazard categories, disposal, risk assessment), communication (reports "in a scientifically appropriate style", oral), team skills, ethics | ACS 2015 |
| The 2023 revision is said to require **350** lab hours, of which research may supply up to 130. The 2023 revision also made green chemistry a requirement and put more weight on safety | (s) ACS undergraduate research supplement 2025: https://www.acs.org/content/dam/acsorg/education/standards-guidelines/approval-program/resources/undergrad-research-supplement-2025.pdf (snippet only; acs.org blocked); green-chemistry requirement: https://communities.acs.org/t5/GCI-Nexus-Blog/Green-Chemistry-Now-a-Requirement-for-ACS-Approved-Bachelor-s/ba-p/92127 (s) |
| This conflicts with the 350-hour figure: Harvey Mudd's 2026 ACS-certification sheet still states 400 lab hours beyond the introductory lab, in at least 4 of 5 subdisciplines (each of its lab courses counts 60 h; research counts 180 h) | https://www.hmc.edu/chemistry/wp-content/uploads/sites/24/2026/02/ACS-Certified-Degree-Requirements-2026.pdf |
| ACS supplements (biochemistry; macromolecular, supramolecular, mesoscale and nanoscale; safety) could not be read: acs.org is blocked | — |
| UK (QAA Subject Benchmark for Chemistry, 2022): "Hands-on practical work forms an essential part of all Chemistry courses"; a "spiral approach" from detailed instructions to minimal supervision. Graduates must enact safe working practices through "knowledge-based risk assessments", minimise and dispose of waste, and carry out sample preparation and measurement "with due regard to accuracy, precision, traceability". Assessment includes lab reports, oral and poster work, peer assessment, reflective logs, and "practical skills assessments based on outcomes (yield, accuracy, precision)" | https://www.qaa.ac.uk/docs/qaa/sbs/sbs-chemistry-22.pdf |

---

## 1. First year: General Chemistry I and II

### 1.1 Sources with experiment lists (10)

| Key | Institution, course | URL |
|---|---|---|
| UCD | UC Davis, Chem 2A (SS2020), 2B (W2022), 2C (S2026) manuals; Chem 4B/4C majors labs (LibreTexts) | https://chemistry.ucdavis.edu/sites/g/files/dgvnsk196/files/inline-files/2A%20SS2020.pdf ; …/2B%20Student%20Lab%20Manual%20W2022.pdf ; …/CHE%202C%20SLM%202026S%20v1.pdf ; https://chem.libretexts.org/Courses/University_of_California_Davis/Chem_4B_Lab%3A_General_Chemistry_for_Majors_II ; https://chem.libretexts.org/Courses/University_of_California_Davis/Chem_4C_Lab%3A_General_Chemistry_for_Majors/Chem_4C%3A_Laboratory_Manual |
| BU | Boston University, CH102 (Gen Chem II), Spring 2011 lab schedule | https://www.bu.edu/quantum/courses/ch102-spring-2011/102LabsSpr2011.pdf |
| FSU | Florida State, CHM1045L (Gen Chem I lab), Summer 2015 schedule | https://www.chem.fsu.edu/chemlab/chm1045l/schedulesu15.html |
| MSUT | Midwestern State University (Texas), CHEM 1141 (Gen Chem I lab), Fall 2024 | https://directory.msutexas.edu//storage/files/lab_schedule_20240822105239.pdf |
| LAK | Lakehead University (Canada), CHEM 1110 lab manual, Fall 2014 | https://www.lakeheadu.ca/sites/default/files/uploads/31/CHEM%201110%20lab%20manual%20F2014.pdf |
| TRU | Truman State, CHEM 131 (Chemical Principles II) lab manual, 2017 | https://chemlab.truman.edu/files/2017/08/CHEM-131-Laboratory-Manual.pdf (index: https://chemlab.truman.edu/chemical-principles/) |
| HOPE | Hope College, Chem 127 and Chem 128 lab agendas (LibreTexts) | https://chem.libretexts.org/Courses/Hope_College/General_Chemistry_Labs/Agendas/Chem_127_Agenda ; …/Chem_128_Agenda |
| MOOR | Moorpark College (community college), Chem M01A lab manual | https://www.moorparkcollege.edu/sites/moorparkcollege/files/media/pdf_document/2023/chem_1a_lab_manual.pdf |
| SHAS | Shasta College (community college), Chem 1B lab manual (LibreTexts) | https://chem.libretexts.org/Courses/Shasta_College/General_Chemistry_II_Lab_Manual%2C_Chem_1B_Experiments |
| MIT301 | MIT 5.301, Chemistry Laboratory Techniques (IAP, first-year students), 2012 | https://ocw.mit.edu/courses/5-301-chemistry-laboratory-techniques-january-iap-2012/ and …/pages/labs/ |

### 1.2 Sources with format only (hours and assessment, no experiment titles)

| Key | Institution, course | URL |
|---|---|---|
| CAM | Cambridge, Part IA Chemistry course guide 2026; Part IB guide 2026 | https://teaching.ch.cam.ac.uk/files/Start%20of%20Term%20Arrangements/Part%20IA%20Course%20guide%202026.pdf ; …/Part%20IB%20Course%20guide%202026.pdf |
| ED | Edinburgh, Chemistry 1A (CHEM08016) and 1B (CHEM08017), 2024/25 | https://www.drps.ed.ac.uk/24-25/dpt/cxchem08016.htm ; https://www.drps.ed.ac.uk/24-25/dpt/cxchem08017.htm |
| OX | Oxford Chemistry FAQ | https://www.chem.ox.ac.uk/faqs |
| TOR | Toronto, CHM135H1 calendar (36L/12T/18P) | https://artsci.calendar.utoronto.ca/course/CHM135H1 ; syllabus (s): https://www.chemistry.utoronto.ca/sites/www.chemistry.utoronto.ca/files/CHM135H1%20-%20Course%20Syllabus%20-%20Summer%202024%20-%20University%20of%20Toronto.pdf |
| MON | Monash, CHM1011 handbook 2025 | https://handbook.monash.edu/2025/units/CHM1011 |
| ANU | ANU, CHEM1101 and CHEM1201, 2025 | https://programsandcourses.anu.edu.au/2025/course/CHEM1101 ; https://programsandcourses.anu.edu.au/2025/course/CHEM1201 |
| PUR | Purdue, CHM 11520 (Gen Chem I lab) packet, spring 2026 (s) | https://www.chem.purdue.edu/GeneralChemistry/docs/chm-11520-course-packet-spring-2026.pdf (now 404; snippet: "2 hours and 50 minutes"; "complete 10 of the 12 lab experiments") |

ANU states the lab only in general terms: "exercises illustrating the simpler principles of analytical, inorganic, organic and physical chemistry", with learning outcomes of "volumetric analysis and chemical synthesis following a prescribed procedure" (CHEM1101) and "qualitative and quantitative analyses" (CHEM1201). CHEM1201's lecture syllabus includes osmosis, colligative properties, AAS, IR, NMR and Michaelis–Menten.

### 1.3 First-year experiments, deduplicated

Repo column:
- **S**: shipped, with the id from `data/experiments.json`.
- **C**: in the `docs/CURRICULUM.md` canon (row number) but not shipped.
- **—**: in neither.

| Experiment | What the student measures/finds | Sources | Count | Repo |
|---|---|---|---|---|
| Calorimetry: heat of reaction or neutralisation, calorimeter constant, Hess's law (MgO) | ΔH per mole; the calorimeter's C; Hess's-law sum | UCD (2B, 4B Thermochemistry), BU, FSU ("Endothermic enthalpy"), MSUT, MOOR, HOPE (Intro calorimetry; MgO calorimetry) | 6 | S `calorimeter`, `solution_heat`, `specific_heat`, `combustion`; Hess's law is C24 (CuSO₄ hydration route; MgO route not planned) |
| Qualitative analysis of cations and anions (separation schemes, unknowns) | Which ions are in an unknown | UCD (2C, 4C), BU (5 cations, 2 weeks), HOPE (Q-1, Q-3, anions, Q1-3), TRU, MOOR, LAK (unknown zinc salt) | 6 | S `qualitative` |
| Acid–base titration: standardisation, vinegar, unknown acid | Molarity; % acetic acid | UCD (2A/2B Volumetric analysis; 4B Standardisation), BU, FSU ("A fruity titration"), LAK (HCl standardised), HOPE (vinegar) | 5 | S `titration`, `standardise`, `vinegar` |
| Measurement, density, accuracy and precision, statistics, graphing in Excel | Density; % error; mean and SD; glassware tolerance | FSU (density; Excel workshop), MSUT (density), MOOR (Exp 1-2), LAK (Exp 1, propagation of uncertainty), UCD 2A (Introductory techniques) | 5 | C1 (density, glassware accuracy) not shipped as a lesson; S `standard`, `dilution` |
| Kinds of reaction; observing reactions; net ionic equations; precipitation | Products and classes of reaction | UCD 2A ("Observing chemical reactions"), LAK ("Types of chemical reactions"), HOPE ("Net ionic equations"), FSU ("Getting the lead out") | 4 | S `precipitate`, `fizz`; C12 |
| Redox titration (iodometric bleach, KMnO₄, vitamin C) | Concentration of an oxidant or reductant | UCD 2C (bleach; vitamin C), LAK (chlorine in bleach), HOPE (KMnO₄), MSUT ("Vit C") | 4 | S `redox_titration` |
| Electrochemical (galvanic) cells; Nernst | Cell potentials, the activity order | UCD (2C, 4C), BU ("Electrochemistry", open project), SHAS (voltaic cells), TRU ("Electrochemical investigations") | 4 | C48 (not shipped) |
| Gravimetric stoichiometry (mass relationships, CuO, hydrate % water, caffeine) | Formula or mass % | MSUT ("Mass relationships"), MOOR ("Weight analysis of a copper oxide"), HOPE ("Percent water"), FSU (mass % caffeine) | 4 | S `hydrate`, `carbonate`, `gravimetric`, `magnesium_oxide`, `yield` |
| Molecular models / VSEPR / computational modelling | Shapes, polarity | MOOR, MSUT, FSU, TRU (Molecular modelling 1 and 2) | 4 | — (not a bench experiment) |
| Spectrophotometry / Beer's law (food dyes, calibration line) | Concentration from absorbance | UCD (2A/2B), SHAS, LAK (zinc salt), FSU ("Lasers: light and intensity") | 4 | S `beer` |
| Synthesis of a coordination compound (Co(en)₂Cl₂ isomers; unknown crystals) and its analysis | Yield, isomers, spectra | UCD (2C trans-[Co(en)₂Cl₂]Cl; 4C structural isomers), TRU, HOPE ("Synthesis of unknown crystals") | 3 | S `ammine` (copper-ammonia salt); no Co(III) isomers: — |
| Equilibrium constant by spectrophotometry (FeSCN²⁺); "Equilibrium" | Kc | UCD 4B, SHAS, BU ("Equilibrium") | 3 | S `kc` |
| Kinetics (iodine clock; H₂O₂ decomposition; Ea; complex aquation) | Rate law, k, Ea | UCD (4C iodine clock; 2C aquation of the Co complex), BU, SHAS (H₂O₂; activation energy) | 3 | S `rates`, `iodine_clock`, `peroxide`, `crystal_violet`; aquation of a complex: — |
| Colligative properties / freezing-point depression (molar mass) | Molar mass of a solute; Kf | UCD (2B, 4B), BU | 2 | S `freezing_point` |
| Avogadro's number by electrolysis (H₂O electrolysed; Cu electrodeposited) | N_A (and F) | UCD (2A, 2B), MOOR | 2 | C49 (Faraday's constant; not shipped) |
| Reactions of copper / copper compounds | Recovery %, reaction types | UCD (2A, 2B), MOOR ("Synthesis of copper(II) compounds") | 2 | S `copper_cycle` |
| Weak acid Ka, diprotic titration, buffers, potentiometric titration | Ka, two end points, buffer capacity | SHAS (Ka; diprotic; buffers), UCD 4C (potentiometric titrations) | 2 | S `vinegar`, `carbonate_curve`, `buffer`, `titration_curve` |
| Molar volume of a gas; % KClO₃ by O₂ evolution; gas behaviour | V_m; % composition | MOOR, FSU ("Under pressure"; CO₂ effusion) | 2 | S `molar_volume`, `hydrogen_volume`; KClO₃ decomposition: —; effusion: C31 |
| Atomic emission spectra; flame tests | Line wavelengths; metal identity | MOOR (H, He, Hg), HOPE (flame tests) | 2 | S `spectra`, `flames` |
| Water analysis (hardness by EDTA; ISE; environmental project) | Hardness; ion levels | UCD 2C (EDTA), TRU (water analyses with an ion-selective electrode calibration, slope near −59 mV) | 2 | S `hardness`; ISE: — |
| Antacid by back titration | Moles of acid neutralised | UCD 4B | 1 | S `antacid` |
| Le Chatelier's principle | Direction of shift | UCD 4B | 1 | S `lechatelier` |
| Ksp; borax thermodynamics (Ksp against T, giving ΔH and ΔS) | Ksp, ΔH°, ΔS° | SHAS (×2) | 1 | S `ksp`; borax: C45 |
| Molar mass of a volatile liquid (Dumas) | M | MOOR | 1 | S `dumas` |
| Paper chromatography | Rf; mixture components | MSUT | 1 | — |
| Alum preparation | Yield | MSUT | 1 | S `alum` |
| Descriptive chemistry: alkaline earths, halogens, non-metals | Group trends from test-tube reactions | MSUT (Exp 8, 9) | 1 | — |
| Vanadium's oxidation states by colour ("A rainbow of redox") | Colours of V(V) to V(II) | FSU | 1 | — |
| Gas evolved by nucleation ("Candy and soda go boom?", Mentos and soda) | Gas released against conditions | FSU | 1 | — (a nucleation analogue: S `seed`, `boiling`) |
| Cloud formation (adiabatic expansion) | Condensation on expansion | FSU | 1 | — |
| Identifying metal unknowns ("Fool's? gold") | Density or reactivity identification | FSU | 1 | — (partly S `activity_series`) |
| Ion-exchange titration | Cation content via H⁺ released | HOPE | 1 | — |
| Gas chromatography of unknowns | Retention-time identification | TRU | 1 | — |
| FT-IR spectroscopy | Functional groups | UCD 4C | 1 | — |
| Alcohol analysis | % alcohol (method not read) | UCD 4C | 1 | — |
| Standard addition (vitamin C) | Analyte by standard addition | UCD 2C | 1 | — |
| Ester preparation and purification | Yield, purity | LAK | 1 | C53 |
| Techniques course: transfer and extraction, recrystallisation, distillation, flash column chromatography, protein assay with error analysis | Technique checklists | MIT301 | 1 | partly S `separate`, `demo` (distillation); extraction, column and protein assay: — |
| Radioactivity simulation | Half-life statistics | SHAS | 1 | — |

UC Davis's per-experiment lab-period allocations are in each manual's introduction. Examples:
- 2B: Thermochemistry 2, Volumetric analysis 2, Reactions of copper 1, Colligative properties 1, Spectrophotometry 2, Avogadro 1.
- 2C: Redox titrations 1, Electrochemical cells 1, EDTA 1, Qualitative analysis 2, Synthesis 1, Spectroscopy 1, Kinetics 1, Vitamin C 1.

### 1.4 First year: common in the sources, but neither shipped nor in CURRICULUM.md's 54

These are ordered by how strongly the sources support them. Rows in the canon but not yet shipped (galvanic cells C48, electrolysis and Avogadro/Faraday C49, Graham's law C31, density and glassware C1, aspirin or ester C53) are excluded, since they are already planned.

| # | Experiment | Evidence | What it would need in the game |
|---|---|---|---|
| 1 | **Molecular models / VSEPR / computational modelling** | 4 sources (MOOR, MSUT, FSU, TRU) | A study aid, not bench chemistry |
| 2 | **Synthesis of a Co(III) coordination complex, its isomers, its visible spectrum and its aquation kinetics** (trans-[Co(en)₂Cl₂]Cl) | UCD 2C (3 sessions: synthesis, spectroscopy, kinetics), UCD 4C; Truman CHEM 131 "Synthesis and characterization of coordination compounds"; Hope "Synthesis of unknown crystals" | Co(III) complexes, ligand substitution kinetics. The repo's `ammine` covers only the copper ammine |
| 3 | **Paper or thin-layer chromatography** | MSUT (Exp 3); TLC and column in MIT301 | Transport along a medium (CURRICULUM's appendix ties this to Stage 47's layers) |
| 4 | **Ion-selective electrode / environmental water analysis** (calibration slope near −59 mV per decade) | TRU (Water analyses); UCD 2C's EDTA lab frames hardness as water analysis | An electrode potential (C6) |
| 5 | **Descriptive chemistry of the groups** (alkaline earths, halogens, non-metals by test-tube reactions) | MSUT (2 labs) | Elements C1 |
| 6 | **Oxidation states by colour (vanadium)** | FSU | V species and their spectra |
| 7 | **Standard addition** (vitamin C) | UCD 2C | The method only; redox titration already ships |
| 8 | **Oxygen from KClO₃ and % KClO₃ in a mixture** | MOOR | A thermal decomposition and a gas collected |
| 9 | **Extraction of a natural product (caffeine); liquid–liquid extraction as a technique** | FSU, MIT301 | Two liquids and a solute shared between them (C13) |
| 10 | **Ion-exchange titration** | HOPE | A resin as a solid that exchanges ions |
| 11 | **GC and FT-IR identification of unknowns in first year** | TRU, UCD 4C | Instruments |
| 12 | **Nucleation-driven gas release (Mentos and soda); cloud formation by adiabatic expansion** | FSU | Both ride on existing bubble and nucleation physics and gas expansion |
| 13 | **Radioactive decay (simulation)** | SHAS | Not chemistry the engine models |
| 14 | **Metal unknowns by density or reactivity** | FSU | Mostly existing pieces |

The user's examples:
- **Osmosis / reverse osmosis, dialysis.** Not found as first-year experiments in any source opened. Osmosis appears only as a lecture topic (ANU CHEM1201 syllabus; UCD 2B's Colligative Properties introduction names osmotic pressure).
- **Corrosion, fuel cells.** Not found in any source opened.
- **Molar mass by vapour density.** The Dumas method appears in MOOR and is already shipped (`dumas`).

The search budget ran out before targeted searches for these could be made, so "not found" here means not seen, not shown to be absent.

---

## 2. Second year (summary of sub-research A; organic well sourced, analytical moderately, inorganic thin)

Sources (opened unless marked s):
- **WIS**: UW–Madison CHEM 344, Sp2020. https://www2.chem.wisc.edu/deptfiles/UndergraduateChemOffice/Courses/344-Hill_Ellison_Esselman%20Sp%2020.pdf
- **TORo**: Toronto CHM249H1, W2023, read via an archived copy. https://www.chemistry.utoronto.ca/sites/www.chemistry.utoronto.ca/files/CHM249H1%20-%20Course%20Syllabus%20-%20Winter%202023%20-%20University%20of%20Toronto.pdf
- **UCSB**: Chem 6B manual, F2009. https://labs.chem.ucsb.edu/pettus/tom/courses/untitled%20folder/manual/Chem6BManual(Fall09).pdf
- **CCNY**: CHEM 26200. https://ccny.cuny.edu/chemistry/syllabus-26200
- **HAW**: CHEM 273L, Sp2011. https://manoa.hawaii.edu/chem/wp-content/uploads/CHEM_273L_201130_Hemscheidt.pdf
- **CSUN**: CHEM 334L, Su2024. https://csun.edu/~hcchm007/334Lsu24syl.pdf
- **SJSU**: CHEM 113A, Sp2022. https://www.sjsu.edu/chemistry/docs/Spring2022_Syllabi/CHEM%20113A_01_Kapitzky.pdf
- **MSUM**: Minnesota State Moorhead Chem 365 labbook, Sp2025. https://web.mnstate.edu/jasperse/chem365/Chem365-Labbook.pdf
- **UMI**: Michigan Chem 216, Sp2012.
  - Schedule: https://open.umich.edu/sites/default/files/downloads/01-sp12-chem216-gshultz-courseschedule-schedule.pdf
  - Experiment list from a snippet only (s): https://open.umich.edu/find/open-educational-resources/chemistry/chemistry-216-synthesis-characterization-carbonyl-compounds
- **MIT**: MIT 5.310, F2019.
  - Experiments: https://ocw.mit.edu/courses/5-310-laboratory-chemistry-fall-2019/pages/labs
  - Syllabus (2 × 4 h labs a week, 5 experiments): https://ocw.mit.edu/courses/5-310-laboratory-chemistry-fall-2019/pages/syllabus
- **MIT535**: MIT 5.35, F2012. https://ocw.mit.edu/courses/5-35-introduction-to-experimental-chemistry-fall-2012/pages/syllabus/
- **UCD105**: https://chem.libretexts.org/Courses/University_of_California_Davis/Chem_105%3A_Analytical_Chemistry/UCD_Chem_105%3A_Lab_Manual
- **TRU222**: https://chemlab.truman.edu/quantitative-analysis/
- **UNL**: CHEM 221, 2006. https://bionmr.unl.edu/courses/chem221/information/syllabus-2006.doc
- **UCI**: analytical lab, Sp2018. https://canvas.eee.uci.edu/courses/9100/assignments/syllabus
- **ED2**: Edinburgh Chemistry 2. https://www.drps.ed.ac.uk/24-25/dpt/cxchem08019.htm
- **STA**: St Andrews CH2501/CH2601. https://www.st-andrews.ac.uk/subjects/modules/catalogue/?code=CH2501
- **SYD2**: Sydney CHEM2521. https://www.sydney.edu.au/units/CHEM2521/2023-S1C-ND-RE
- **NUS**: https://api.nusmods.com/v2/2024-2025/modules/CM2143.json
- **BATH** (s): https://bath.ac.uk/catalogues/2017-2018/ch/CH20020.html

### 2.1 Organic chemistry I/II labs (10 courses with lists)

| Experiment | What is found | Sources | Count |
|---|---|---|---|
| Spectroscopic identification of unknowns (IR, ¹H/¹³C NMR, MS) | Structure | WIS, HAW, SJSU, CCNY, MSUM, UMI(s) | 6 |
| Grignard (triphenylmethanol and similar) | Yield and purity under dry conditions | WIS, UCSB, HAW, CSUN, MSUM, UMI(s) | 6 |
| Wittig or Horner–Emmons | Alkene yield, E/Z by NMR | WIS, UCSB, HAW, CSUN, MSUM, UMI(s) | 6 |
| Aldol condensation (dibenzalacetone, chalcone) | Yield, mp, structure | TORo, UCSB, CCNY, CSUN, MSUM, UMI(s) | 6 |
| Fischer esterification (isopentyl acetate and similar) | Yield; identity by NMR or GC | UCSB, CSUN, MIT, SJSU, MSUM, UMI(s) | 6 |
| Electrophilic aromatic substitution (nitration of methyl benzoate; bromination) | Regiochemistry, rates | WIS, CCNY, TORo, UCSB, CSUN | 5 |
| Acid/base/neutral extraction | Mass recovery | WIS, CCNY, TORo, SJSU | 4 |
| Chromatography (TLC, column, GC) | Rf, separation, purity | CCNY, MIT, WIS, SJSU | 4 |
| NaBH₄ reduction of a ketone | Diastereomer ratio | WIS, HAW, MSUM, UMI(s) | 4 |
| Alcohol oxidation | Conversion by TLC or IR | WIS, UCSB, TORo | 3 |
| Friedel–Crafts | Product, yield | UCSB, HAW, MSUM | 3 |
| Diels–Alder | Adduct stereochemistry, mp | UCSB, HAW, CSUN | 3 |
| E1/E2; dehydration of cyclohexanol | Product distribution by GC | WIS, CCNY, UCSB | 3 |
| Natural-product isolation (limonene, carvone, alkaloids) | Mass, purity, optical rotation | TORo, MIT, SJSU | 3 |
| Acetylation or amide (acetanilide, acetaminophen) | Yield, mp | TORo, UCSB, UMI(s) | 3 |
| Protection, acetals, sugar derivatives | Product, anomer | WIS, CSUN, UCSB | 3 |
| Simple or fractional distillation | Separation, checked by GC | CCNY, SJSU, MSUM | 3 |
| SN1/SN2 | Relative rates, yield | WIS, CCNY | 2 |
| Recrystallisation and melting point as a lab of its own | Purity from mp range | TORo, CCNY (routine everywhere) | 2 |
| Multistep synthesis | Overall yield | TORo, MSUM | 2 |
| Imines, reductive amination; bromination of an alkene; qualitative organic analysis | — | 2 each | 2 |
| Aspirin, azo dye, benzoin condensation, nitrile hydrolysis, polymers, chemiluminescence, Williamson ether, computational modelling | — | 1 each | 1 |

### 2.2 Analytical / quantitative analysis labs

| Experiment | What is found | Sources | Count |
|---|---|---|---|
| UV-vis determination (Fe with phenanthroline; Cr/Co; dye; indicator pKa) | Concentration; pKa | TRU222, UNL, UCD105, MIT | 4 |
| Gas chromatography | % ethanol, purity | TRU222, UNL, UCD105, MIT | 4 |
| Acid–base titration (KHP, soda ash, weak-acid Ka and equivalent weight) | %, Ka, molar mass | TRU222, UNL, UCD105 | 3 |
| AAS / AES / ICP-MS (Na in food, Pb in paint, metals in fish, soil and water) | Trace metals | TRU222, UCD105, MIT | 3 |
| Statistics; calibration of glassware and balance | Mean, SD, CI, Q- and t-tests | TRU222, UNL, UCD105 | 3 |
| Real-sample analysis (water, seawater, food) | Analyte in a matrix | MIT, TRU222, UCI, TOR217(s) | 3 |
| Potentiometric titration | End point from a pH or E curve | UCD105, UNL, MIT-2003(s) | 2 |
| EDTA titration (Mg, hardness) | Hardness | TRU222, UNL | 2 |
| Gravimetric (Ni-DMG, sulfate, Al) | Mass % | TRU222, UNL | 2 |
| Fluoride ISE; fluorometry; coulometry; enzyme kinetics; refractometry and polarimetry | — | 1 each | 1 |

At UNL the lab grade depends on how close the student's result is to the known composition.

### 2.3 Inorganic chemistry at year 2 (thin)

| Experiment | Sources | Count |
|---|---|---|
| Ferrocene synthesis; ferrocene/acetylferrocene separation | MIT 5.310, CCNY | 2 |
| Co(III) ammine (Werner) complexes and their visible spectra | MIT535; BATH(s) | 1 (+1 s) |
| Ligand-substitution / aquation kinetics, Ea | MIT535 (5.352); SYD2(s) | 1 (+1 s) |
| Organometallics; magnetic moment; characterisation by IR, NMR, UV-vis, AAS | BATH(s) | 0 (+1 s) |

UC Davis Chem 2C and Truman CHEM 131 already put a Co(III) synthesis in first year (§1.3).

Edinburgh (6 weeks of inorganic lab), St Andrews CH2501 and Toronto CHM237(s) run year-2 inorganic labs but publish no titles.

Not found in any source: Cr(acac)₃, linkage isomers, magnetic susceptibility as a named experiment, solid-state syntheses.

---

## 3. Third year (summary of sub-research B)

Sources (opened unless marked s):
- **BERK125**: https://axs.berkeley.edu/classdes/CHEM%20125.pdf
- **BERK105**: https://axs.berkeley.edu/classdes/CHEM%20105.pdf
- **UCD125**:
  - Syllabus: https://chemistry.sf.ucdavis.edu/sites/g/files/dgvnsk196/files/files/page/syllabusCHE125.pdf
  - Lab manual: https://chem.libretexts.org/Courses/University_of_California_Davis/Chem_125%3A_Lab_Manual
- **UCD115**:
  - Syllabus: https://chemistry.sf.ucdavis.edu/sites/g/files/dgvnsk196/files/files/page/syllabusCHE115.pdf
  - Lab manual: https://chem.libretexts.org/Courses/University_of_California_Davis/CHE_115%3A_Instrumental_Analysis_-_Lab_Manual
- **SJSU162**: https://www.sjsu.edu/chemistry/docs/Spring2022_Syllabi/CHEM%20162L_01_Esker.pdf
- **TRUpc**: https://chemlab.truman.edu/physical-chemistry/physical-chemistry-laboratory/
- **HEI**: Heidelberg PC_B2, SS2018. https://www.uni-heidelberg.de/md/chemgeo/pci/deschler/praktikum/pc_b2_ss18handreich.pdf
- **PAD**: Paderborn PC-I/II. https://chemie.uni-paderborn.de/fileadmin-nw/chemie/Praktikum/PC/GP_PCI_II_BACh.pdf
- **FUB**: https://bcp.fu-berlin.de/studium-lehre/chemie/studiengaenge/bcs-mono/modulbeschreibungen/modulbeschreibungen-als-pdf/pflicht_pc/pc_fortgeschrittenenpraktikum.pdf
- **TAU**: Tel Aviv Chemical Physics Lab. http://www.tau.ac.il/~phchlab/experiments.html
- **MIT**: MIT URIECA lab curriculum.
  - Overview: https://chemistry.mit.edu/academic-programs/undergraduate-programs/lab-curriculum
  - 5.36: https://ocw.mit.edu/courses/5-36-biochemistry-laboratory-spring-2009/pages/labs/
- **STAN131**: https://bulletin.stanford.edu/course/chem-131
- **TOR317/327**: https://artsci.calendar.utoronto.ca/course/CHM317H1
- **UBC**: https://www.chem.ubc.ca/chemistry-315-325-335-345-integrated-chemistry-laboratories
- **CAM II**: Part II course guide (practical arrangements only). https://teaching.ch.cam.ac.uk/files/Start%20of%20Term%20Arrangements/Part%20II%20Course%20guide%202026.pdf
- **SYD3**: https://www.sydney.edu.au/units/CHEM3116
- **MON3**: https://handbook.monash.edu/2025/units/BCH3052

### 3.1 Physical chemistry labs (8 universities with lists)

| Experiment | What is found | Sources | Count |
|---|---|---|---|
| Bomb calorimetry | ΔcH, ΔfH | BERK125, SJSU162, TRUpc, HEI, PAD | 5 |
| IR rotation–vibration of HCl/DCl | B, r_e, k, anharmonicity, isotope effect | BERK125, UCD125, SJSU162, TRUpc, PAD | 5 |
| Acetone iodination kinetics | Orders, rate law | BERK125, UCD125, SJSU162, TRUpc, TAU | 5 |
| I₂ visible spectrum (vibronic) | ω_e, D₀ | BERK125, UCD125, TRUpc, TAU | 4 |
| Particle in a box (cyanine dyes) | Box length against λmax | TRUpc, HEI, PAD, UCD | 4 |
| Physical NMR (keto–enol K; rotational barrier of DMA; Evans magnetic susceptibility) | K, ΔG‡, μ_eff | BERK125, UCD125, TRUpc, MIT | 4 |
| Vapour pressure and Clausius–Clapeyron | ΔvapH | TRUpc, HEI, PAD | 3 |
| Adsorption isotherms (Langmuir, BET, Freundlich on charcoal) | Isotherm constants | BERK125, HEI, TAU | 3 |
| Conductance (Kohlrausch), transference numbers | Λ°, t± | HEI, PAD, TAU | 3 |
| Sucrose inversion by polarimetry | k, Ea | UCD125, PAD, TAU | 3 |
| Computational / data-fitting labs | — | UCD125, SJSU162, TAU | 3 |
| Heat capacity of gases (γ by speed of sound) | Cp/Cv | SJSU162, PAD, UCD125 | 3 |
| Joule–Thomson coefficient | μ_JT | SJSU162, PAD | 2 |
| N₂O₄ ⇌ 2NO₂ | K(T), ΔH, ΔS | HEI, PAD | 2 |
| EMF of cells (concentration cells, Ksp, decomposition voltage) | E, Ksp | HEI, PAD | 2 |
| Ester saponification (2nd order, by conductance or titration) | k, Ea | HEI, PAD | 2 |
| Raman; quantum dots; photoelectric effect; AFM/STM | — | 2 each | 2 |
| Binary liquid–vapour diagram and azeotrope; solid–liquid eutectic; surface tension; flash photolysis; Franck–Hertz; nuclear counting statistics; light scattering; XRD | — | 1 each | 1 |

Not found in any source opened: partial molar volume, viscosity, Clément–Desormes, stopped-flow, activity coefficients from EMF.

### 3.2 Instrumental analysis

| Technique | Sources | Count |
|---|---|---|
| GC and GC-MS | BERK105, UCD (105/115/125), TOR317, STAN131, MIT; UBC311 topic | 5 |
| HPLC / LC-MS | BERK105, UCD, TOR317, STAN131, MIT | 5 |
| MS (ESI, MALDI) | BERK105, UCD, TOR317, STAN131, MIT | 5 |
| Atomic spectroscopy (flame AAS, AES, MP-AES, ICP) | BERK105, UCD, TOR317, STAN131 | 4 |
| Cyclic voltammetry | BERK105, UCD, MIT | 3 |
| Molecular fluorescence | UCD, TOR317, MIT | 3 |
| FTIR | UCD, TOR317, MIT | 3 |
| UV-vis quantitation | UCD, STAN131, MIT | 3 |
| Capillary electrophoresis | BERK105, UCD | 2 |
| XPS, surface methods; NMR for analysis; potentiometric titration; op-amp electronics; ion mobility | — | 1–2 |

Not found: anodic stripping, XRF.

### 3.3 Biochemistry labs (thin; essentially MIT alone)

Experiments, each from 1–2 sources (MIT 5.36/5.361/5.362; UCD 105/115; HEI):
- enzyme kinetics (Michaelis–Menten, inhibition)
- protein quantitation against a BSA standard curve
- protein MS
- recombinant expression and Ni-affinity purification
- SDS-PAGE
- plasmid miniprep and agarose gel
- PCR mutagenesis
- buffer preparation
- solid-phase peptide synthesis

Not named in any source: Bradford, BCA, Lowry, gel filtration, Western blot.

### 3.4 Polymer labs (effectively unverified)

Polymer experiments found:
- MIT 5.353 (macromolecular prodrugs)
- MIT 5.35 module 3 (polymer device)
- an OLED experiment at Paderborn

None of the classic polymer experiments appeared in an opened source: nylon rope, free-radical PS/PMMA, viscometric molar mass, GPC, DSC/Tg.

---

## 4. Graded "non-bench" competencies

| Competency | Evidence (URL) |
|---|---|
| **Safety training and a safety quiz before entry** (often 100% required); PPE rules; SDS use | ACS 2015 §7.3 (dchas URL). FSU: lab orientation quiz "with 100% score". MSUT: safety video and quiz. Truman: safety quiz at 100% (https://chemlab.truman.edu/chemical-principles/). UCD safety rules: goggles, 100% cotton coat. Moorpark: SDS workshop. QAA: risk assessment (qaa URL). SJSU113A: ≥80% safety quiz |
| **Pre-lab preparation that gates entry** (online quiz, outline, procedure written into the notebook) | UCD: 2-point online pre-lab quiz at least 1 h before; all three questions must be answered correctly to enter (2A/2B manuals). MSUT: graded outline. FSU: procedure in the notebook. Lakehead: pre-lab handed in on entry. WIS 344, UCI: no pre-lab, no entry |
| **Bound lab notebook, kept in ink, graded** | ACS §5.2 ("keeping a notebook"). Truman: bound, glued notebook (CHEM 131 manual, p.117). Lakehead: "lab book with bound paper". Monash: notebook a required resource (handbook). UCSB 6B: notebook 15%. UNL: notebook 100/1000. MIT 5.35: "factual record" 15–20 pts. SJSU162: bound ink notebook 5% |
| **Measurement uncertainty, significant figures, error propagation, statistics** | ACS §7.1 ("statistical methods … fundamental uncertainties"). UCD: "Statistical treatment of data" appendix. Lakehead: Appendix B "Propagation of experimental uncertainty", Appendix C "Equipment uncertainties", Exp 1 "accuracy and precision". Moorpark Exp 1: % error and statistics. Truman: "Introduction to statistics in chemistry". In years 2–3 it is formalised: SJSU162 makes 30% of each report quantitative uncertainty; UCD125 requires an error-propagation section |
| **Data handling and graphing (Excel, LoggerPro, Python)** | UCD: "An introduction to Excel" appendix. FSU: Excel workshop as Lab 1. Moorpark Exp 2: graphs in Excel. Truman: LoggerPro and graphs. Cambridge IB: Excel, Python on CoLab, ORCA (IB guide). Stanford 131: Python statistics |
| **Report writing**: data sheets → short reports → one formal report (abstract, introduction, method, results, discussion) → journal-style reports in year 3 | Lakehead: one formal report of five experiments, with sections listed. BU: "brief" and "full" reports, due 1–2 weeks after. MSUT: data sheets. UCD125: 3 ACS-style reports, 60%. SJSU162: J. Phys. Chem.-style report. QAA 3.23(c) |
| **Oral and poster communication** | ACS §7.4. MIT 5.310: oral report after the last experiment. UCD125: a 25-minute talk. Berkeley 125: oral exams and a presentation. Edinburgh 1B: group poster 5%. QAA 3.23(e,k) |
| **Results graded on accuracy, yield or purity** | QAA 3.23(p) "practical skills assessments based on outcomes (yield, accuracy, precision)". UNL 221: graded against the known composition. UCSB 6B: products 30% |
| **Practical exams** | Edinburgh 1A/1B: practical examination 35% of the course. BU CH102: lab exam. Michigan Chem 216: lab practical (s). UCD105: practical 100 pts |
| **Lab as a hurdle or required completion** | Monash CHM1011: lab 30%, a hurdle with no supplementary assessment. ANU CHEM1201: lab 25%, hurdle. Oxford: first-year practicals must be completed satisfactorily to progress; 2nd and 3rd-year practicals are 10% of the MChem (oxfaq). Cambridge IA: 20% practicals, missing write-ups lose marks |
| **Waste disposal and green chemistry** | ACS §7.3 disposal; 2023 green-chemistry requirement (s, communities.acs.org). QAA 3.3 (waste reduction). UCD's preface (greener experiments). MIT 5.35: waste inventory 5 pts |
| **Literature, ethics, plagiarism, teamwork** | ACS §7.2, 7.5, 7.6. Lakehead: plagiarism certificate before getting a lab card. SJSU162: peer review 8% |
| **Unknowns** | UCD "Unknowns" guideline. Hope: unknown crystals and qualitative unknowns. Bu, UCD 2C: qualitative unknowns. UNL: graded unknowns |

---

## 5. Session length and count

| Course | Session length | Sessions / experiments | URL |
|---|---|---|---|
| BU CH102 (Gen Chem II) | one 3-h lab a week | 7 experiments over about 13 weeks (some take 2 weeks) + lab exam | bu.edu (above) |
| Purdue CHM 11520 (Gen Chem I lab) | 2 h 50 min (s) | 12 experiments, 10 must be completed (s) | purdue packet (s) |
| MSUT CHEM 1141 | weekly | 10 experiments + check-in | msutexas (above) |
| FSU CHM1045L (summer) | — | 12 labs | fsu (above) |
| Lakehead CHEM 1110 | — | 5 experiments | lakehead (above) |
| UC Davis Chem 2A / 2B / 2C (quarters) | lab periods (length not read) | 2A: 8 periods; 2B: 9; 2C: 10 (per the allocation tables) | UCD manuals |
| MIT 5.310 | 2 × 4 h a week | 5 experiments | MIT syllabus |
| Monash CHM1011 | one 3-h lab a week | handbook lists 19 h of laboratories in total | monash handbook |
| ANU CHEM1101 / CHEM1201 | — | 27 h / 24 h of lab a semester | anu (above) |
| Toronto CHM135 | 18 h practical a term; every other week (s) | 5 experiments (s) | toronto calendar and (s) syllabus |
| Edinburgh Chemistry 1A, 1B | — | 30 h supervised practical/workshop each (of 200 h) | drps (above) |
| Cambridge Part IA | 13:30–18:00, every other week | year-long rota | Cambridge IA guide |
| Cambridge Part IB | 13:45–18:00 | Chem B: 8 afternoons in Michaelmas + 8 in Lent; Chem A alternates experiments and computer exercises | Cambridge IB guide |
| Year 2 (sub-research A) | — | — | — |
| WIS 344 | about 4 h, twice a week | — | — |
| CCNY 26200 | 2 h 50 min weekly | 13 sessions | — |
| UCSB 6B | up to 4 h | 14 experiments | — |
| SJSU 113A | 2 × 2 h 50 min a week | 6 experiments | — |
| UMI 216 | 4 h, twice a week (s) | — | — |
| UCI analytical | about 3 h 50 min | — | — |
| St Andrews | 2 × 3 h a week | — | — |
| Sydney CHEM2521 | 4 h | 6 sessions | — |
| Edinburgh year 2 | 3-h slots | 90 h of practicals a year | — |
| Year 3 (sub-research B) | — | — | — |
| Berkeley 125 | 4–5 h | 6 experiments, each over 3 weeks | — |
| UCD115 | 6 h per experiment | 7 labs | — |
| SJSU162 | 2 × 2 h 50 min | 7 experiments | — |
| MIT URIECA | 2 × 4 h a week | modules of about 6 weeks | — |
| Heidelberg, Paderborn | one day per experiment | 12 and 7 experiments | — |
| TAU | 2 days per experiment | 12–13 experiments a year | — |
| Cambridge Part II | 11:00–18:00 on the allotted day | — | — |
| Toronto CHM317, CHM327 | 52 h of lab each | — | — |
| ACS in-depth lab courses | typically at least 6 h a week | — | ACS 2015 §5.4 |

Typical patterns:
- **Year 1**: one session of about 3 h (2 h 50 min to 4.5 h) a week, or every other week in the UK. That gives 5–12 experiments a semester; 18–30 lab hours a semester outside the US.
- **Year 2**: 3–4 h, once or twice a week.
- **Year 3**: 4–6 h or full days, with fewer, longer experiments.
