> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R8: What chemistry instructors need, and how the game reaches their students

Research track R8 for the design document. Compiled 2026-12-02.

**How sure each claim is.** Every claim has a URL or a citation. A claim marked **[unverified]** comes from
background knowledge and was not checked against a source in this session (the session's shared web-search
budget ran out before the last few lookups). Treat those as leads to check, not as findings. Vendor pages are
marked as vendor material. Where search snippets were the only access to a paper (several RSC and Elsevier pages
refused automated fetches), the claim is limited to what the abstract or snippet says.

**Context read in the repo.** `docs/CURRICULUM.md` (principles 1 to 5, the capability codes T, S and C, and the 54
numbered experiments), `GAME_SPEC.md` §15 (micro-view lens, specified, not built) and §16 (substance
identification, partly built as instruments with seeded errors, Stage 50), and §13's notebook (`fit_line`: slope,
intercept and R², with no uncertainties) and report (truth as an expression over the lab's quantities, a tolerance,
the textbook's ideal and `why`; "typed numbers are not saved"). `engines/godot/project.godot` sets no
`rendering_method`, so the host runs on Godot's default Forward+ renderer, and its optical pass uses compute shaders.

---

## 0. Summary for the design document

1. **Virtual labs teach concepts about as well as hands-on labs, and they teach hands-on skills less well.**
   Blended use does best. Prediction before observation is the most robust single feature. A realistic look does
   not on its own add learning: immersive VR raised presence and lowered learning. (§1)
2. **The game already has the features the evidence favours.** It has predictions (S6), instruments with seeded
   errors (T4), seeded unknowns (S7), a report checked to a tolerance (S5), and a notebook with fits (S1).
   Instructors also need what lies around these features: unknowns drawn per student, grades sent to the LMS, a
   view of each student's attempts, a projector mode, and a page listing the model's limits. (§2 to §4, §8)
3. **Reports should be graded two ways.** One check compares the student's answer with what *their own* readings
   imply. The other compares it with the truth, within a tolerance set by the instrument errors. Significant
   figures should be a separate, switchable check. WebAssign's defaults show the convention: ±2 % generally, and
   ±1 in the last significant digit when significant figures are checked. (§3)
4. **Accessibility work starts with the Game Accessibility Guidelines' basic tier and WCAG 2.2 through
   WCAG2ICT.** The chemistry-specific needs are these:
   - A colour change must never be the only sign. Indicators, flame tests and complexes also need a named colour,
     an absorbance or emission readout, and a pattern or sound.
   - Every drag needs a single-pointer alternative (WCAG 2.5.7). The lab's typed amounts (`pour {ml}`,
     `tip {g}`) already provide one.
   - The screen reader sees nothing today. The host paints a single `Node2D`, while Godot's screen-reader support
     (AccessKit, since 4.5, experimental) covers Control nodes. (§5)
5. **The current build cannot run on Chromebooks or in a browser.** Godot's web export is limited to the
   Compatibility renderer (WebGL 2), which has no compute shaders, and official Godot has no WebGPU backend. The
   same renderer is also the fallback on low-end Windows GPUs without Vulkan or D3D12. A fallback for the optical
   pass is therefore a deployment requirement, not an option. The repo's single per-pixel source shared by GPU and
   CPU (`optics_pixel.glsl`) is the natural place to start. (§6)
6. **Localisation means more than translating text.** Students type numbers, so the game must parse a decimal
   comma, and the SI allows either marker. Each language names substances in its own way: German Natrium and
   Kalium, French noun order ("chlorure de sodium"). Formulas and symbols stay the same in every language. Spanish
   is the first target: it is PhET's second language and every vendor translates into it. (§7)
7. **The trust page can be generated from what the repo already keeps.** GAME_SPEC §20 lists the declared
   simplifications, `docs/DATA_SOURCES.md` gives each value with its confidence, and the report's `why` already
   holds reasons. PhET's teacher guides, with their "modeling notes / simplifications" section, are the model to
   follow. (§8)
8. **The notebook needs these error-analysis tools:** mean and standard deviation, a confidence interval,
   percent error and percent difference, propagation of uncertainty (GUM), a weighted straight-line fit with the
   standard errors of slope and intercept, Grubbs' outlier test (with Dixon's Q as a teaching option), and a
   significant-figures display. These are tools only, with no teaching attached, as the user directed. (§9)

---

## 1. Evidence on virtual and simulated labs

### 1.1 Overall comparisons

- **de Jong, Linn and Zacharia (2013)**, "Physical and Virtual Laboratories in Science and Engineering Education",
  *Science* 340(6130), 305–308, DOI 10.1126/science.1230579
  ([PDF](https://users.gw.utwente.nl/jong/dejonglinnzacharia%20science.pdf)).
  - It is a review, not a meta-analysis.
  - Each kind of lab has its own affordances. Physical labs expose students to measurement error and to handling
    real apparatus. Virtual labs can remove distractions, make the invisible visible, and run fast.
  - The authors recommend combining the two.
- **Brinson (2015)**, a review of comparative studies from 2005 to 2015 that sorted outcomes by the NSTA's lab
  goals. Its findings, as summarised by later work:
  - Non-traditional labs (simulated and remote) did as well as or better than traditional labs on knowledge and
    understanding.
  - Traditional labs were stronger on hands-on technical skills.
  - Blended labs seem more effective than non-traditional labs alone, and the order of the two components made
    little difference.
  - Sources: secondary summaries found via
    [core.ac.uk](https://core.ac.uk/display/89848744) and
    [Faulconer & Gruss 2018, IRRODL 19(2)](https://www.erudit.org/fr/revues/irrodl/2018-v19-n2-irrodl03962/1051246ar.pdf).
    Brinson's own text was not retrieved; its journal (*Computers & Education* 87, 218–237) is **[unverified]**.
- **Faulconer and Gruss (2018)**, *International Review of Research in Open and Distributed Learning* 19(2)
  ([PDF](https://www.erudit.org/fr/revues/irrodl/2018-v19-n2-irrodl03962/1051246ar.pdf)). Non-traditional
  approaches are "as effective at achieving the learning outcomes as traditional labs" (as quoted in search
  results).
- **Li and Liang (2024)**, "Effectiveness of virtual laboratory in engineering education: a meta-analysis",
  *PLOS ONE* 19(12), DOI 10.1371/journal.pone.0316269
  ([EconPapers record](https://econpapers.repec.org/RePEc:plo:pone00:0316269)).
  - 46 studies from 22 publications.
  - Hedges' g = 0.686 (95 % CI 0.414–0.959).
  - The largest effects were on motivation and engagement.
  - The authors conclude that virtual labs cannot yet fully replace hands-on labs.
  - This is engineering, not chemistry.
- **Chemistry-specific primary studies.**
  - Marino (2026), *Chem. Educ. Res. Pract.*, DOI 10.1039/D5RP00293A: 70 first-year students, similar overall
    performance in hands-on and virtual environments, examined against prior chemistry knowledge
    ([RSC](https://pubs.rsc.org/en/content/articlelanding/2026/rp/d5rp00293a); abstract only).
  - A quasi-experiment at Dilla University with 60 students found virtual labs a viable alternative
    ([PMC11607574](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC11607574/)).
  - A South African study found virtual labs work best as a complement, especially for abstract concepts
    ([journals.ufs.ac.za](https://journals.ufs.ac.za/index.php/pie/article/download/4030/3624/7751)).
- **Order of use.** A Montana State study found students did better when the virtual lab came *after* the
  hands-on lab than before it
  ([scholarworks.montana.edu](https://scholarworks.montana.edu/bitstreams/298eb2c2-00cb-44a5-9130-0ded21272335/download)).
  This differs from Brinson's "order makes little difference", so order is not settled.

**For the design.** The defensible claim is: "conceptual and data-analysis learning comparable to a wet lab;
a complement for technique, not a replacement." Instructors will buy it on that basis: as a prelab, as a
replacement when a wet lab is impossible (cost, safety, distance, scale), and for experiments a teaching lab cannot
run.

### 1.2 Features that correlate with learning

- **Prediction before observation.** Crouch, Fagen, Callan and Mazur (2004), "Classroom demonstrations: Learning
  tools or entertainment?", *Am. J. Phys.* 72(6), 835–838, DOI 10.1119/1.1707018
  ([Mazur group](https://mazur.harvard.edu/presentations/classroom-demonstrations-learning-tools-or-entertainment);
  [ComPADRE](https://www.compadre.org/portal/items/detail.cfm?ID=2329)).
  - Students who only watched a demonstration did not understand it measurably better than students who never
    saw it.
  - Students who predicted the outcome first understood it significantly better.
  - The team's slides give correct rates of about 61 % (no demonstration), 70 % (observed) and 77 % (predicted),
    p < 0.001, N = 179; these figures are from slides, not the paper.
  - This supports S6, and a prediction gate in lecture mode (§4).
- **Prelab preparation.** Agustian and Seery (2017), "Reasserting the role of pre-laboratory activities in chemistry
  education: a proposed framework for their design", *Chem. Educ. Res. Pract.* 18, 518–532, DOI 10.1039/C7RP00140A
  ([RSC](https://pubs.rsc.org/en/Content/ArticleLanding/2017/RP/C7RP00140A)).
  - It reviews more than 60 reports and groups prelab activities into three kinds: concept (lecture, quiz,
    discussion), technique (videos, simulations), and affective (confidence, motivation).
  - It grounds its design framework in cognitive load theory.
  - Makransky, Thisgaard and Gadegaard (2016), *PLoS ONE*
    ([PMC4890735](https://pmc.ncbi.nlm.nih.gov/articles/PMC4890735)): Labster as microbiology lab preparation
    gave the same lab scores as conventional preparation, with similar gains in self-efficacy and knowledge.
  - A *J. Chem. Educ.* 99, 1383–1391 (2022) study of technique-based prelab simulations reports better
    preparedness and emotional state as students perceived them
    ([Birmingham accepted manuscript](https://research.birmingham.ac.uk/files/168899974/Pre_laboratory_technique_based_simulations.pdf)).
- **Implicit scaffolding over heavy written guidance.**
  - Moore, Herzog and Perkins (2013), *Chem. Educ. Res. Pract.*, DOI 10.1039/C3RP20157K
    ([RSC HTML](https://pubs.rsc.org/en/content/articlehtml/2013/rp/c3rp20157k)): 80 general chemistry students
    used a PhET simulation with no instructions and worked productively.
  - Podolefsky, Moore and Perkins describe implicit scaffolding as guidance built in through affordances,
    constraints, cueing and feedback ([arXiv 1306.6544](https://arxiv.org/pdf/1306.6544)).
  - Chamberlain, Lancaster, Parson and Perkins (2014), *Chem. Educ. Res. Pract.* (n = 210), compared heavy,
    moderate and light written guidance with the same simulation
    ([RSC HTML](https://pubs.rsc.org/en/content/articlehtml/2014/rp/c4rp00009a)). Their result, that heavier
    guidance narrowed exploration, is from memory **[unverified]**.
  - For the design: the game's strict and free tutorial modes map onto this axis. Free mode is the
    implicit-scaffolding one.
- **The macroscopic, submicroscopic and symbolic levels (Johnstone).**
  - The model is described by the RSC
    ([Education in Chemistry](https://edu.rsc.org/feature/improve-students-understanding-with-johnstones-triangle/4019740.article)).
  - Students struggle to move between levels even after much training
    ([RSC](https://edu.rsc.org/education-research/students-struggle-with-multiple-representations/4011073.article)).
  - The RSC advises building the macroscopic level first and adding the others once it is secure.
  - The game is strong at the macroscopic level (spectral rendering) and has some symbolic content (reaction
    cards in the reference, S4). §15's lens would supply the submicroscopic level. See §1.4 for its risks.
- **Data analysis by the student.** The ACS approval guidelines expect data analysis, error sources and statistics
  in the curriculum (§9). The evidence that labs teach data analysis well when students handle real variance is
  in de Jong et al. 2013 (above): physical labs' value includes "measurement errors". **A simulation that gives
  perfect data loses this. The game's seeded instrument errors (T4) restore it, and this should be stated as a
  selling point.**

### 1.3 Known pitfalls

- **Realism is not learning.** Makransky, Terkildsen and Mayer (2019), "Adding immersive virtual reality to a
  science lab simulation causes more presence but less learning", *Learning and Instruction* 60, 225–236,
  DOI 10.1016/j.learninstruc.2017.12.007
  ([record](https://test01.ku.dk/:obvius/pureproxy/3974268/en/publications/adding-immersive-virtual-reality-to-a-science-lab-simulation-caus)).
  - Compared with a desktop display, VR gave more presence (d = 1.30), less learning (d = 0.80) and more
    EEG-measured cognitive load (d = 0.59).
  - Lesson for the design: rendering fidelity must not add load to the task. Keep the instruments, the notebook
    and the readout uncluttered, and let the student turn effects off.
- **No room for mistakes.** An instructor's review of Labster notes that students "are not able to make
  mistakes" and cannot proceed until they choose the correct step. Beyond Labz lets students make mistakes and
  "higher-level thinking skills are activated", but needs more support
  ([USC Dornsife, 2021](https://dornsife.usc.edu/teaching-in-dornsife/?p=400)). The game's free mode and closed
  world allow real mistakes. The strict mode should not turn into a click-through.
- **Passive watching.** Crouch et al. 2004 (above): a demonstration watched without a prediction adds little.
- **Molecular pictures can create misconceptions.**
  - Tasker and Dalton (2006), *Chem. Educ. Res. Pract.* 7, 141–159
    ([RSC](https://pubs.rsc.org/en/content/articlehtml/2006/rp/b5rp90020d)): showing a better model does not
    by itself change a student's mental model. Simplified animations brought their own errors, such as
    "directed intent" in molecular motion.
  - Kelly and Jones (2007), *J. Sci. Educ. Technol.*
    ([Springer](https://link.springer.com/doi/10.1007/s10956-007-9065-3)): explanations improved after the
    animations, but some misconceptions remained and new ones appeared.
  - Kelly et al. (2015), *Chem. Educ. Res. Pract.*
    ([RSC](https://pubs.rsc.org/en/content/articlehtml/2015/rp/c4rp00229f)): misconceptions remained among
    155 students.
  - See §1.4.
- **Cookbook labs.** The classic critique, Hofstein and Lunetta (2004), *Science Education* 88(1), 28–54, is
  **[unverified]**: labs that follow a recipe give little inquiry. The relevance is that strict tutorials risk
  becoming recipes.
- **Gaming the system.** In tutoring systems, students who abuse hints or guess systematically learn less (Baker
  et al., c. 2004–2008) **[unverified]**. The design implication is to log attempts: a report checked by trial
  and error should be visible to the instructor (§3, analytics).
- **Technical friction.** Labster "heats up their phone and laptop very quickly"
  ([U of T event page](https://edtech.engineering.utoronto.ca/?p=22964)). A Trustpilot reviewer could not
  re-enter a finished lab to retrieve data and had to replay an hour-long lab
  ([Trustpilot](https://ca.trustpilot.com/review/labster.com); a single user review). For this game, the
  notebook must persist and be exportable after an experiment ends.

### 1.4 The molecular-level overlay (GAME_SPEC §15): what the evidence asks of it

- **Probe before showing.** VisChem's learning design asks students to draw or predict the particle picture
  first, then compare it with the animation (Tasker & Dalton 2006, above;
  [RSC feature](https://edu.rsc.org/feature/representing-molecular-behaviour/2000109.article)). §15's lens
  could take a prediction before it opens, as S6 does.
- **State what the picture leaves out.**
  - §15 already scales particle counts by the logarithm of the mole fraction, speed with temperature, and
    "liquids flocking". Each of these is a representational choice that students may read literally.
  - PhET's guides list such choices, for example "the collision model is simplified to be a basic elastic
    collision" ([Reactions and Rates guide](https://clixplatform.tiss.edu/phet/files/teachers-guide/reactions-and-rates-guide.pdf)).
  - The lens needs its own trust-page entry (§8).
- **Avoid "directed intent".** Particles must move by the state's statistics, not purposefully toward a partner.
  §15's "a reaction shows as particles meeting and changing" should come from random encounters weighted by the
  rate.
- **Link the three levels on one screen.** The macroscopic view (the vessel), the lens (the particles) and the
  symbolic level (the species card and balanced reaction from S4) should appear together, so the student can
  move between them (RSC guidance above).

---

## 2. Instructor products: features, complaints, gaps

The products are studied for what instructors value and dislike. None of them is to be copied.

| Product | What instructors get | Reported complaints and gaps | Sources |
|---|---|---|---|
| **ChemCollective Virtual Lab** (CMU, free) | Open-ended bench with stockroom; "autograded Virtual Lab problems" with "randomized generation of unknowns"; activities modifiable, over half of them from user requests; online HTML5 and an offline download (Windows/Mac, older Java builds); many languages (Español, Català, Português (Br) and others); Moodle filter | Authoring tool "being revamped" (teachers send ideas to the team instead); autograded work is "printed and turned in" (no LMS gradebook mentioned); dated look; Java dependence in older builds | [teachers](https://chemcollective.org/teachers/index), [vlab](https://chemcollective.org/chem/common/vlab/vlab.php), [download](https://chemcollective.org/vlab_download), [Moodle](https://docs.moodle.org/es/Filtro_Lab_Virtual) |
| **Labster** (commercial) | High-production 3D simulations; automatic scores in the LMS ("can be fully integrated into Blackboard"); accessibility mode (screen reader, keyboard, text size) on 160+ simulations; Spanish, French, German and Italian on 100+ simulations; apps for iPad and Chromebook | Students "are not able to make mistakes"; instructors "cannot change what students do in the simulation"; heats devices; cannot re-enter a finished lab for data; "virtual labs are not a replacement for hands-on practice" (Labster's own survey); accessibility covers only part of the catalogue | [USC](https://dornsife.usc.edu/teaching-in-dornsife/?p=400), [accessibility](https://help.labster.com/en/articles/4596032-accessibility-commitment-at-labster), [Leeds statement](https://desystemshelp.leeds.ac.uk/labster-guides-for-staff-and-students/labster-accessibility-statement/), [devices](https://labster.com/blog/device-support), [languages](https://help.labster.com/en/articles/1309415-can-i-play-a-simulation-in-another-language), [U of T](https://edtech.engineering.utoronto.ca/?p=22964) |
| **Beyond Labz** (BYU / Woodfield; Pearson in the UK) | Students "select their own equipment and chemicals" and design experiments; instructors write their own instructions; organic module has 300+ qualitative-analysis unknowns; assignable unknowns in titrations | "does not provide the same level of feedback"; used in scheduled sessions with a TA | [USC](https://dornsife.usc.edu/teaching-in-dornsife/?p=400), [organic](https://beyondlabz.freshdesk.com/support/solutions/articles/63000017909-organic-chemistry-virtual-labs), [titrations](https://beyondlabz.freshdesk.com/support/solutions/articles/63000265166-titrations-the-laboratory), [Pearson](https://www.pearson.com/en-gb/higher-education/products-services/beyond-labz.html) |
| **Late Nite Labs** (now part of McGraw Hill, **[unverified]**) | About 600 materials and 100+ simulations; a **Lab Log** of every step "helps students and instructors identify any mistakes … and provide real time feedback"; instructors use, modify or write labs; online report submission | Doubt about replacing face-to-face labs; little independent evaluation | [Getting Smart 2011](https://www.gettingsmart.com/2011/10/26/review-virtual-labs-provide-increased-access-to-learning-on-a-budget/), [Inside Higher Ed](https://www.insidehighered.com/index%2ephp/node/71474), [MERLOT course](https://awsprod.merlot.org/merlot/viewSite.htm?id=9163754) |
| **PhET** (Colorado, free) | Focused simulations with teacher guides and "Tips for Teachers"; activity library; whole-class strategies; projector colour profile (`?colorProfile=projector`); keyboard access, description and sonification on some simulations; 100+ languages through volunteer translators | Not a bench (one phenomenon per simulation); accessibility coverage varies by simulation | [teacher tips](https://serc.carleton.edu/sp/library/phet/how.html), [whole class](https://phet.colorado.edu/en/teaching-resources/teaching-with-phet/whole-class), [projector issue](https://github.com/phetsims/joist/issues/371), [accessibility paper](https://link.springer.com/chapter/10.1007/978-3-319-92049-8_28), [translation](https://link.springer.com/content/pdf/10.1007%2Fs10956-010-9275-y.pdf) |
| **Model ChemLab** (Model Science Software) | Predefined general chemistry labs; Lab Wizard to author labs (Professional edition); student notebook; reports sent to the instructor; network install from a server | Windows v3.0 last updated February 2024, with v5 for macOS only; no independent review found | [versions](https://www.modelsciencecom.baremetal.com/versions.html), [CCL readme](https://ccl.net/cca/software/MS-WINDOWS/chemlab/README.shtml), [products](https://modelsciencecom.baremetal.com/products.html) |

**Patterns across products: what instructors repeatedly value.**

1. **Authoring or modifying activities.** ChemCollective, Late Nite Labs, Beyond Labz and Model ChemLab all offer
   it, and its absence is Labster's most cited limit. For this game, benches and tutorials are already data
   (`data/` JSON). An instructor-facing editor, or at least documented JSON with a validator (the `chem_tool`
   checks), meets this need.
2. **Randomised unknowns.** ChemCollective and Beyond Labz have them, and they support integrity (§3).
3. **Gradebook integration.** Labster has it. ChemCollective's printed output shows the gap.
4. **A log of what the student did.** Late Nite Labs' Lab Log does this. The game's command stream and digest
   (`Lab`, "a bench driven by JSON commands") is already such a log. Exposing it to instructors as a timeline is
   cheap.
5. **The freedom to make mistakes, together with enough feedback to recover.** Beyond Labz has the first and
   Labster the second. The game's free and strict modes can offer both.
6. **Accessibility and languages.** These are procurement items. Labster publishes a VPAT and an accessibility
   mode.

**What COVID showed.** Instructors moving chemistry labs online named four common challenges (an organic and
analytical labs paper in the *J. Chem. Educ.* COVID special issue): "experimental implementation, assessments and
postlab activities, technological inequalities, and synchronization of student attendance"
([search summary of the JCE special issue; NSF PAR copies](https://par.nsf.gov/servlets/purl/10469529)). A
physics survey of 106 instructors (129 courses) gives a parallel picture
([Fox et al., arXiv 2007.01271](https://arxiv.org/pdf/2007.01271)). Technological inequality is the deployment
question of §6.

---

## 3. Assessment

### 3.1 Per-student randomised unknowns and integrity

- **Current state in the game.** Unknowns are drawn from a bench's seed (GAME_SPEC §13 Readings; S7). "The same
  bench holds the same unknown on every machine", which is reproducible but the same for every student.
- **What instructors do.** They give each student or group a different unknown, so that results cannot be copied
  from a neighbour ([York University, Academic Dishonesty in Laboratory Environments](https://edudev-cookbook.info.yorku.ca/2015/04/academic-dishonesty-in-laboratory-environments)).
  ChemCollective's autograded problems randomise unknowns
  ([chemcollective.org/teachers](https://chemcollective.org/teachers/index)).
- **How common lab dishonesty is.** Estimates range from 9 % to 95 % (Del Carlo & Bodner 2004, *J. Res. Sci.
  Teach.*, [Purdue PDF](https://chemed.chem.purdue.edu/chemed/bodnergroup/PDF_2008/87%20Delcarlo%20Bambe.pdf)).
  A survey of 635 general chemistry students on practices including "fudging data" is in *Chem. Educ. Res. Pract.*
  2018 ([RSC](https://pubs.rsc.org/en/content/articlehtml/2018/rp/c8rp00058a)). Fabricated or falsified results
  are named in departmental policies
  ([Binghamton](https://www.binghamton.edu/chemistry/about/academic-integrity.html)).
- **Design for per-student unknowns.**
  - Derive the student's seed as a hash of the course key, the assignment and the student's id, so that the
    instructor can regenerate any student's bench, and the seed stays in the save and the digest (§16 already
    digests the seed).
  - The grader then knows each student's truth.
  - Because readings carry seeded instrument offsets, two students with the same unknown still get different
    readings. That is a second layer of integrity: copied numbers fail the self-consistency check below.
  - A shared seed for a whole section stays available for group work and lecture.

### 3.2 Auto-grading against a tolerance, with significant figures

- **Conventions in homework systems.**
  - WebAssign:
    - Default tolerance ±2 %.
    - When significant figures are checked, the default is ±1 in the last significant digit, and an answer key
      with one significant figure is graded exactly.
    - Instructors may turn the check off because "If you teach using different rules, consider turning off
      significant figure checking."
    - WebAssign advises against widening the tolerance to hide question errors.
    - Sources: [WebAssign sig figs](https://www.webassign.net/manual/instructor_guide/webassign/t_i_setting_significant_figure_checking_options_for_assignments.htm),
      [tolerance](https://webassign.net/manual/instructor_guide/webassign/c_i_numerical_tolerance.htm),
      [how it counts](https://www.webassign.net/manual/instructor_guide/webassign/c_a_how_webassign_calculates_sigfigs.htm).
  - Pearson Mastering: default tolerance 2 %, and it "does NOT grade the number of significant figures" when the
    answer is within tolerance
    ([Mastering](https://help.pearsoncmg.com/mastering/instructor/ccng/Topics/grading_tolerance_and_sig_figs.htm)).
  - Students struggle with strict checking, for example "500." against "500"
    ([UW physics](https://courses.washington.edu/phys121z/common_policies/WA_sig_figs.php)).
- **Implications for the report (S5).**
  1. **Two kinds of correctness.** In a measured lab the answer depends on the student's own data.
     - Grade *consistency*: does the answer follow from the student's recorded readings, recomputed by the
       game's calculator?
     - Grade *accuracy*: is the answer within a tolerance of the truth, where the tolerance is widened by the
       instrument errors in play (propagated as in §9)?
     - Today the report has one `tolerance` against one `truth` expression.
     - Commercial systems check consistency only for fixed problems. This is where a simulation that knows the
       student's data can do better than a homework system.
  2. **Significant figures as a separate, switchable criterion,** with the rule set named (count of digits, or
     ±1 in the last digit), as WebAssign does. Report "value correct, precision wrong" separately from "value
     wrong".
  3. **Keep the typed answers.** Today "typed numbers are not saved". A graded report needs the submitted values,
     each attempt, and the time.
  4. **Limit or log attempts.** Repeated checking against a tolerance can be used to search for the answer
     (gaming, §1.3). Either cap the attempts or show the attempt count to the instructor.
- **Rubrics.** No source retrieved addresses rubrics in virtual labs specifically.
  - A practical design: a per-experiment rubric whose rows are the report items (machine-graded), plus
    free-text "why they differ" items the instructor grades by hand. The `why` field already lists the expected
    reasons, so it serves as an answer key for the instructor.
  - The LMS's own rubric tools can hold the hand-graded part once grades are passed back (§3.3).
- **Pre- and post-lab quizzes.** Concept quizzes are the most common prelab type in Agustian and Seery's review
  (§1.2). The game's `predict` items are already a prelab question. A short post-lab item set ("what would change
  if…") fits the same report machinery.

### 3.3 Delivering grades: LTI 1.3 Advantage

- **What LTI 1.3 Advantage provides.** It is the 1EdTech standard for tools inside an LMS:
  - **Deep Linking 2.0**: the instructor picks an experiment from inside the LMS.
  - **Names and Role Provisioning Services 2.0**: the roster and roles.
  - **Assignment and Grade Services 2.0**: gradebook columns and score passback.
  - Certification requires LTI Core 1.3, Deep Linking 2.0 and NRPS 2.0.
  - Sources: [1EdTech implementation guide](https://standards.1edtech.org/lti/specifications/guides/implementation_guide/implementation-guide),
    [Canvas](https://developerdocs.instructure.com/services/canvas/external-tools/lti/file.assignment_tools),
    [Open edX](https://docs.openedx.org/en/latest/educators/references/course_development/exercise_tools/use_lti_advantage_features.html).
- **Implication.** LTI needs a web service, either a launch page or a small server, even if the lab itself runs
  natively.
  - One workable shape: the LTI launch issues a signed assignment token (the course, the student, the experiment
    and the seed).
  - The native game opens the bench from that token.
  - The game uploads a signed result: the report values, the attempts, the digest, and optionally the save.
  - The game's deterministic digest lets the server *replay* a submission to verify it, which is an integrity
    check most products cannot offer.

### 3.4 Analytics

- **What instructors already get.**
  - Labster records scores automatically ([USC](https://dornsife.usc.edu/teaching-in-dornsife/?p=400)).
  - Late Nite Labs' Lab Log lets instructors find mistakes
    ([Getting Smart](https://www.gettingsmart.com/2011/10/26/review-virtual-labs-provide-increased-access-to-learning-on-a-budget/)).
- **Suggested analytics, built from data the game already has.**
  - Time on each tutorial step.
  - Checks failed and retried.
  - Predictions against outcomes, per class.
  - Report errors grouped by kind: precision, a units slip, a factor of 10, an off-by-stoichiometry ratio.
  - Instruments used.
  - A class distribution of each reported value, with the truth marked.
- **Privacy.** Student data across an LMS integration falls under FERPA in the US and GDPR in the EU; institutions
  will ask for a data processing agreement **[unverified: not researched in this session]**. Keep analytics on the
  institution's side, or collect the minimum.

---

## 4. Lecture and demo use

- **The evidence: prediction makes a demonstration teach.**
  - Crouch et al. 2004 (§1.2).
  - PhET's whole-class guidance builds on this. It recommends "Interactive lecture demonstrations: Students
    predict outcomes, discuss them, and reflect", concept questions with peer instruction, and whole-class inquiry
    from one projected simulation
    ([PhET whole class](https://phet.colorado.edu/en/teaching-resources/teaching-with-phet/whole-class)).
- **Legibility.**
  - PhET simulations have a projector colour profile, a query parameter `colorProfile=projector` standardised
    across simulations ([phetsims/joist#371](https://github.com/phetsims/joist/issues/371)).
  - Desmos offers a "Projector Mode" that enlarges fonts and components
    ([Amplify/Desmos help](https://my.amplify.com/help/en/articles/10073637-projector-mode)).
  - Room light floods the dark parts of a projected image, so contrast is lost
    ([West Texas A&M, how projectors show black](https://wtamu.edu/~cbaird/sq/mobile/2015/06/16/how-do-projectors-project-the-color-black/index.html)).
  - The game's dark clear colour (`0.165` grey in `project.godot`) and its subtle spectral colours will wash out on
    a projector. A lecture mode needs these:
    - a light or high-contrast background around the bench;
    - enlarged readouts and labels;
    - bold outlines on vessels;
    - a "show values" overlay, so that a colour change is also a number on screen (this also serves colour vision
      deficiency, §5).
- **Lecture-mode feature list** (derived from the evidence above; no source lists these for chemistry
  specifically):
  1. **A prediction gate.** Pause before the outcome and show a prompt for clicker or peer voting. The game's
     `predict` items can drive it.
  2. **Fast-forward with markers.** The game already runs from 1e-6× to 1e6× (adaptive steps, Stages 115 to
     117). Lecture use needs a "jump to the next event" control (the endpoint, boiling, the precipitate), plus
     pause and step.
  3. **Side by side.** Two benches at once (with and without a catalyst; two concentrations; ideal against real).
     The C API's labs are independent objects, so two can run at once.
  4. **Annotation.** A pen layer over the screen, as an overlay (the user's rule: overlays are flat and do not go
     through the optics). It should also offer arrows and labels pinned to vessels.
  5. **Large live plots.** The notebook's plot, projected full-screen as it records (a titration curve drawing
     live).
  6. **Hide the answer.** Hide the truth, the debug panel and the report's ideal in front of students.
  7. **Replays.** Record a demonstration once and replay it deterministically on any machine, from the command
     log and the seed. This is useful when a live run is slow or risky in class.

---

## 5. Accessibility

### 5.1 Which standards apply

- **WCAG 2.2** became a W3C Recommendation on 5 October 2023
  ([W3C What's new](https://w3.org/WAI/standards-guidelines/wcag/new-in-22/)). The criteria that matter most here:
  - **1.4.1 Use of Color (A).** No information conveyed by colour alone.
  - **1.4.3 / 1.4.11 contrast (AA).** 4.5:1 for text and 3:1 for UI components and graphics.
  - **2.1.1 Keyboard (A).**
  - **2.5.7 Dragging Movements (AA, new).** "All functionality that uses a dragging movement for operation can
    be achieved by a single pointer without dragging", unless dragging is essential. Keyboard equivalence alone
    does not satisfy it. Sliders should accept a click on the track
    ([Understanding 2.5.7](https://www.w3.org/WAI/WCAG22/Understanding/dragging-movements)).
  - **2.5.8 Target Size (Minimum) (AA, new).** 24×24 CSS px, or enough spacing
    ([Understanding 2.5.8](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html)).
  - **2.2.2 Pause, Stop, Hide** (for animation) **[criterion number from memory, unverified]**.
- **WCAG2ICT** applies WCAG 2.0, 2.1 and 2.2 to non-web software, including native applications. It was published
  as a W3C Group Note in 2024 and updated in 2025. It is informative, but Section 508 relies on WCAG for non-web
  software
  ([W3C WCAG2ICT overview](https://www.w3.org/WAI/standards-guidelines/wcag/non-web-ict/),
  [Access Board](https://www.access-board.gov/news/2024/10/08/wcag2ict-published-as-w3c-group-note/)). **A
  native Godot application is assessed this way.**
- **Procurement law (US public institutions).** The DOJ's ADA Title II rule (April 2024) adopts WCAG 2.1 AA for
  state and local governments' web content and mobile apps, including those contractors provide. Public
  universities are covered. An interim final rule on 20 April 2026 extended the compliance dates by one year
  ([ADA.gov compliance guide](https://www.ada.gov/resources/small-entity-compliance-guide),
  [Federal Register 2026-07663](https://www.govinfo.gov/content/pkg/FR-2026-04-20/html/2026-07663.htm)).
  - Whether a natively installed game is "web content or mobile app" under the rule is a legal question this
    research did not settle. Institutions will in any case ask for a **VPAT/ACR**, as Labster provides
    ([Labster accessibility](https://help.labster.com/en/articles/4596032-accessibility-commitment-at-labster)).
  - The EU's European Accessibility Act (in force June 2025) and EN 301 549 are **[unverified: not researched]**.
- **Game Accessibility Guidelines.** Six categories in three tiers. The basic tier is "easy to implement, wide
  reaching" ([GAG basic](https://gameaccessibilityguidelines.com/basic/),
  [intermediate](https://gameaccessibilityguidelines.com/intermediate/)). The basic items most relevant to the
  game:
  - "Ensure no essential information is conveyed by a fixed colour alone"
  - "Provide high contrast between text/UI and background"
  - "Use an easily readable default font size"
  - "Include an option to adjust the game speed"
  - "Ensure interactive elements / virtual controls are large and well spaced"
  - "Ensure that all areas of the user interface can be accessed using the same input method as the gameplay"
  - "Allow controls to be remapped / reconfigured"
  - "Allow players to progress through text prompts at their own pace"
  - "Include interactive tutorials"
  - "Ensure that all settings are saved/remembered"
  - "Provide details of accessibility features in-game" and "on packaging and/or website"

  Intermediate items that matter here:
  - "Avoid / provide alternatives to requiring buttons to be held down"
  - "Ensure that multiple simultaneous actions (eg. click/drag …) are not required"
  - "Make interactive elements that require accuracy … stationary"
  - "Allow interfaces to be resized"
  - "Provide an option to adjust contrast"
  - "Include a means of practicing without failure, such as a practice level or sandbox mode" (the free lab)
- **Xbox Accessibility Guidelines** (Microsoft):
  - XAG 102 Contrast: 4.5:1 for text.
  - XAG 103: "additional channels for visual and audio cues", so no cue relies on one sense.
  - XAG 107 Input: avoid long holds and rapid multi-press.
  - Sources: [XAG 102](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102),
    [103](https://learn.microsoft.com/en-gb/gaming/accessibility/xbox-accessibility-guidelines/103),
    [107](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107).

### 5.2 Colour vision deficiency in colour-dependent chemistry

- **Prevalence.** About 8 % of men and 0.4 to 0.5 % of women of Northern European descent have a red-green
  deficiency. Among men of Chinese and Japanese ethnicity it is 4 to 6.5 %, and lower in other populations
  ([Birch 2012, PubMed 22472762](https://pubmed.ncbi.nlm.nih.gov/22472762/);
  [2025 global review, PMC12385717](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC12385717/)). In a lecture of
  200, expect about 8 students with CVD.
- **In chemistry teaching.**
  - Wright (2022), *J. Chem. Educ.* 99(3), 1149–1154, DOI 10.1021/acs.jchemed.1c00664
    ([supporting PDF](https://qubeshub.org/app/site/collections/30935/acs.jchemed.1c00664.pdf)), supported
    students with CVD in online general chemistry titrations (phenolphthalein, bromocresol green) with a
    smartphone app that names colours aloud ("Faint Red").
  - A 2023 ChemRxiv preprint by authors three of whom have CVD examines how readable indicators are
    ([ChemRxiv](https://chemrxiv.org/engage/chemrxiv/article-details/64472667df78ec5015563fa7); not peer reviewed).
  - Titration apps that turn the colour change into beeps and vibration exist for students with vision impairment
    ([Science in School](https://scienceinschool.org/?p=363049)).
- **Where the game leans on colour.**
  - Indicators (C2) and the titration endpoint.
  - Copper complexes and the copper–ammonia complex (C3).
  - Flame tests and emission lines (C14, experiment 54b).
  - FeSCN²⁺ (experiment 43).
  - Thermochromic and hydrate changes (CuSO₄ white to blue).
  - Le Chatelier colour shifts (experiment 42).
  - Crystal violet fading (experiments 37 and 39).
- **The game's advantage.** Because everything physical is spectral, the game holds the physical quantity behind
  every colour (an absorbance spectrum, an emission spectrum). It can therefore show the *physics* rather than a
  recoloured picture. Options, in increasing order of cost:
  1. **Named colour and lightness on hover** (as Wright's app does): "pale pink, lightness 82".
  2. **Absorbance at a chosen wavelength, or a mini-spectrum,** in the readout. This is the spectrophotometer
     (T5) and viewer, made available as an accessibility readout and not only as an instrument.
  3. **A hue or absorbance trace in the notebook** (a logger on the colour quantity), so the endpoint is a jump
     on a plot.
  4. **A sound for a change,** a pitch mapped to hue or absorbance, as in the titration beep apps. This is
     optional and off by default.
  5. **Patterns or texture overlays on coloured regions** (GAG: "no essential information conveyed by a fixed
     colour alone"). Per the user's rule these must be overlays, not physical.
  6. **A CVD-simulation preview for authors,** so experiment designers can check a lesson.
- **A recoloured "colour-blind mode" (a daltonisation filter) changes the scene, which conflicts with the game's
  realism.** It is better offered as a host post-filter that is off by default and clearly labelled, while the
  readouts above carry the information.

### 5.3 Screen readers and keyboard-only play

- **Godot's support.** Godot 4.5 added screen-reader support through AccessKit "to Control nodes" and "screen
  reader bindings" for any node, and calls it experimental
  ([Godot 4.5 release](https://godotengine.org/releases/4.5/)). Godot 4.7 added landmark navigation
  ([Godot 4.7 release](https://godotengine.org/releases/4.7/)). Forum reports: it works with Orca on Linux, while
  Narrator read decorative Controls on Windows
  ([forum](https://forum.godotengine.org/t/how-to-hide-control-from-screen-reader/124650)).
- **The game's gap.**
  - The host is "one `Node2D` that forwards input, calls a frame and paints". The bench, readouts and tutorial
    card are pixels, invisible to a screen reader.
  - The engine-free `Ui` already knows every element and gesture (`Ui::locate`, the screen tested natively).
  - The design path: expose a **semantic tree** through the C API (each element's role, name, value, state and
    actions), and have the host publish it as accessibility nodes through Godot's bindings.
  - This keeps logic native and the host thin, which matches the project's architecture rule.
- **What PhET learned.**
  - PhET's accessible simulations use a parallel DOM, keyboard navigation and "interactive description".
  - Arrow keys clashed with the screen reader's own use of them, so moving objects needed a different scheme.
  - Design came from interviews with screen-reader users.
  - Sources: [Springer chapter](https://link.springer.com/chapter/10.1007/978-3-319-92049-8_28),
    [UBC scenery docs](https://phas.ubc.ca/~sqilabs/phetsims/scenery/doc/accessibility.html),
    [SNOW article](https://snow.idrc.ocadu.ca/articles/the-phet-interactive-simulations-project-working-to-increase-access-to-interactive-stem-simulations-part-2-of-2/).
- **Labster's model.** Lab rooms are navigated by arrow keys with Enter to select, a built-in reader, and toggles
  for voice and sound effects. On tablets an external keyboard is required
  ([Labster keyboard navigation](https://help.labster.com/en/articles/3095203-accessibility-keyboard-navigation)).
- **Blind chemists in real labs.** Talking instruments (Sci-Voice Talking LabQuest) let blind and low-vision
  students work independently
  ([Nature Rev. Chem. 2023, s41570-023-00559-x](https://www.nature.com/articles/s41570-023-00559-x);
  [Sydney](https://educational-innovation.sydney.edu.au/teaching@sydney/access-for-all-in-the-chemistry-laboratory-the-case-of-blind-students);
  note the disclosed commercial interest of Supalo). A simulation whose instruments already produce numbers with
  stated resolution can *speak* them. This is a strong case for blind access, because readings are first-class
  data in this game.
- **A keyboard-only bench, proposed.**
  - Tab or arrows move between items on the bench.
  - Enter opens the item's actions: pour, tip, stopper, heat, attach.
  - The target is chosen from a list of vessels.
  - Amounts are typed. The lab already has `pour {ml}` and `tip {g}` as commands, and T1 plans "an amount typed
    in a pour".
  - The `Ui`'s gestures need a menu-driven twin.

### 5.4 Motor accessibility (drag precision)

- **The requirements.**
  - WCAG 2.5.7: every drag needs a single-pointer alternative.
  - GAG intermediate: no simultaneous click and drag, no held buttons, and accurate elements kept stationary.
  - XAG 107: avoid long holds.
- **Where the game demands drags.** Carrying a vessel, pouring by tilt, a burette's stopcock, a slider of share,
  stirring, and positioning a vessel over a burner.
- **Proposals.**
  - **Pick and place by click:** click a vessel, then click the destination, as in WCAG's kanban example.
  - **Typed or stepped amounts** for every continuous control. A burette drop adds one drop per key or click,
    with hold-to-repeat as an option, never a requirement.
  - **A precision mode:** slow-down by modifier, or a configurable gain, as in GAG "adjust the sensitivity of
    controls".
  - **Game speed.** GAG basic includes "adjust the game speed". The game's exponential speed slider already
    provides it. A titration near the endpoint at 0.1× makes stopcock control a matter of timing, not dexterity.
  - **Target sizes** of at least 24×24 px at the screen's scale (WCAG 2.5.8). The 28:15 screen drawn at half
    scale (Stage 134) needs checking against this for small items (test tubes, droppers).
- **Person-paced tests.** The project already tests at a person's pace. An accessibility variant would run each
  tutorial with only keyboard or single-click gestures.

---

## 6. Deployment

### 6.1 What machines students have

- **Chromebooks dominate US K-12** and appear in some community colleges.
  - Futuresource figures are quoted widely, but the 2025 numbers found are from aggregator sites and conflict:
    "42 % primary student device", "52 % of US K-12 shipments", and "60.1 % of global K-12" (attributed to
    Mordor Intelligence)
    ([commandlinux](https://commandlinux.com/statistics/chromeos-market-share-in-education/),
    [aboutchromebooks](https://www.aboutchromebooks.com/chromebook-vs-ipad-adoption-in-schools-statistics/)).
  - A 2015-era Futuresource report put Chromebooks at about half of US classroom devices
    ([GSMArena](https://www.gsmarena.com/nearly_50_of_all_of_us_classroom_devices_are_now_chromebooks-blog-15333.php);
    [THE Journal 2016](https://thejournal.com/Articles/2016/04/14/Chromebooks-Account-for-Half-of-K12-Device-Shipments.aspx)).
  - **The order of magnitude is clear (about half of US K-12). The exact 2025 share is unverified.**
  - First-year university students mostly bring their own Windows or macOS laptops. No source was retrieved for
    university device mix **[unverified]**.
- **Low-end Windows laptops have Intel integrated GPUs.**
  - Intel lists Vulkan 1.3 for 10th-generation-and-newer UHD and for the UHD 610/620/630 family. Some older parts
    (Pentium UHD 610, UHD 605) are Vulkan 1.2
    ([Intel API support table](https://www.intel.com/content/www/us/en/support/articles/000005524/graphics.html)).
  - Integrated graphics are the "graphics system of last resort … on budget laptops"
    ([PCGamesN](https://www.pcgamesn.com/intel/arc-gpu-steam-survey)).
  - The Steam survey under-represents school machines and is not a guide here.
  - **Compute capability is usually present, but throughput is low. The optical pass's cost on a UHD 620 class
    GPU must be measured** (`make pass-cost` on such a machine).
- **Managed devices.**
  - On school Chromebooks the Linux container (Crostini) "is disabled by default on managed Chrome OS devices"
    and needs an admin ([Chrome Unboxed](https://chromeunboxed.com/enabling-linux-for-your-managed-chromebooks/);
    [Google admin help](https://support.google.com/chrome/a/answer/1289314?hl=en)).
  - Android apps are pushed by admins through the Admin console (same help page).
  - On managed Windows, students usually cannot install software. Institutions deploy via MSI, Intune or SCCM,
    or lab images **[unverified: not researched]**.
  - Model ChemLab's "install on your server and add a shortcut on each networked computer" shows that this
    expectation is old ([CCL readme](https://ccl.net/cca/software/MS-WINDOWS/chemlab/README.shtml)).
  - Seattle Central ran Beyond Labz through a lab-computer availability system
    ([LabStats PDF](https://seattlecentral.edu/sites/default/files/2021-08/BeyondLab_Using_BeyondLabz_Software_on_Labstats.pdf)).

### 6.2 Godot 4.7 export targets and compute shaders

- **Renderers.** Compute shaders are "Supported" in Forward+, "Supported, but with a performance penalty on older
  devices" in Mobile, and "Not supported" in Compatibility (OpenGL)
  ([Godot 4.7 renderers](https://docs.godotengine.org/en/4.7/tutorials/rendering/renderers.html)).
- **Fallback.**
  - Since 4.4, if neither Vulkan nor D3D12 is available, Godot falls back to Compatibility. "The project may
    then look different". This can be disabled (Rendering > Rendering Device > Fallback to OpenGL 3) (same page).
  - **On a machine without Vulkan or D3D12 the game would start with no optical pass.** That is either a crash
    path or a blank bench, and it needs an explicit decision and a test.
- **Web.**
  - "Godot 4 can only target WebGL 2.0 (using the Compatibility rendering method)". Forward+ and Mobile are not
    supported on the web. "Godot currently does not support WebGPU", which is the prerequisite for them.
  - GDExtensions must be compiled for the web and need "Extension Support" enabled.
  - Threads and extensions need cross-origin isolation headers (COOP and COEP), or a PWA service-worker
    workaround. Single-threaded is now the default export.
  - Safari has WebGL 2 issues.
  - Source: [Godot web export docs](https://docs.godotengine.org/en/latest/tutorials/export/exporting_for_web.html).
  - The Godot 4.7 release page mentions no WebGPU work ([4.7 release](https://godotengine.org/releases/4.7/)).
- **Unofficial WebGPU.**
  - A third-party fork of Godot 4.6.2 ("Godot WebGPU", public beta May 2026) implements a WebGPU
    RenderingDeviceDriver with compute shaders. It claims Chrome 113+, Firefox 120+ and Safari 18+
    ([github.com/dwalter/godotwebgpu](https://github.com/dwalter/godotwebgpu);
    [GodotCon Boston 2026 talk](https://talks.godotengine.org/godotcon-boston-2026/talk/CT739D/)).
  - The claims are unverified, it is not upstream, and its own table marks Windows and Linux as TODO.
  - Browser WebGPU itself is broadly shipped: "WebGPU is now supported in major browsers"
    ([web.dev](https://web.dev/blog/webgpu-supported-major-browsers?hl=en)).
- **ChromeOS.**
  - There is no native ChromeOS export.
  - The paths are web (Compatibility, so no compute), Android (Mobile renderer), or Linux (Crostini, often
    disabled).
  - ChromeOS brought Vulkan into ARCVM, the Android VM, through the Venus virtualised driver. Support depends on
    the device, and budget Chromebooks remain weak
    ([chromeos.dev, Venus](https://chromeos.dev/en/posts/improving-vulkan-availability-with-venus)).

**Deployment options for the design document.**

| Path | Reaches | Optical pass | Effort and risk |
|---|---|---|---|
| Native desktop (Windows/macOS/Linux), Forward+ | BYOD university laptops; lab PCs | GPU compute as today | Installer, code signing, managed-device packaging (MSI); verify on Intel UHD 620 class |
| Native desktop on hardware without Vulkan/D3D12 | old lab PCs | **none** (Compatibility fallback) | Needs a fallback pass (below) or a clear refusal screen |
| Android (Mobile renderer) on Chromebooks and tablets | managed Chromebooks that allow Android apps | compute "with a performance penalty"; Vulkan via ARCVM where present | Touch-first UI, 2.5.8 targets, performance on weak SoCs |
| Web, official Godot (Compatibility, WebGL 2) | everything with a browser, including locked-down Chromebooks | **no compute**: needs the pass as a fragment shader (one full-screen quad per pass) or on the CPU in WASM | GDExtension in WASM, COOP/COEP hosting, download size; the per-pixel source must compile to GLSL ES 3.0 |
| Web, WebGPU fork | as above, on WebGPU browsers | compute as today | Depends on an unofficial fork; high risk |
| Server-side render or stream | anything | server GPU | Cost per student; latency; offline impossible |

- **Why the fragment-shader route is plausible.** `native/game/shader/optics_pixel.glsl` is "one per-pixel
  source for the GPU and the CPU". A per-pixel function with no cross-pixel communication can usually move from a
  compute dispatch to a fragment shader over a full-screen quad. The CPU path already exists as the truth.
  Whether the pass uses shared memory, atomics or storage-image writes that WebGL 2 lacks needs a code review
  **[not checked here]**.

### 6.3 Licensing, installation and offline use

- **What exists.** ChemCollective offers both online HTML5 and offline downloads
  ([download](https://chemcollective.org/vlab_download)). Model ChemLab offers server installs. Labster is online
  only, with apps for Chromebook and iPad ([devices](https://labster.com/blog/device-support)).
- **Offline matters** for distance learners, low-connectivity regions and exam rooms. A native build is offline
  by nature. Grade passback (§3.3) then needs a deferred upload, or a signed result file the student submits
  through the LMS.
- **Institutional licensing.** Site licences, per-seat licences, or free; SSO; rostering via LTI or OneRoster.
  Not researched in detail **[unverified]**.
- **The determinism and digest are a deployment asset.** A submitted save file can be replayed server-side to
  check that it is genuine, whatever machine produced it.

---

## 7. Localisation

### 7.1 Which languages

- **What comparable products localise.** No market-size data was retrieved, so this is inferred from vendors.
  - PhET: over 120 languages through volunteers; "Spanish is PhET's second most-used language"
    ([CU Boulder](https://www.colorado.edu/asmagazine/2018/02/27/grad-student-helps-science-sims-break-language-barriers);
    [Wikipedia](https://en.wikipedia.com/wiki/PhET)). There are African-language networks (Swahili, Amharic,
    Hausa, Yoruba)
    ([PhET annual report 2021](https://phet.colorado.edu/files/Yidan.Annual.Report.Jan-Dec.2021.pdf)).
  - Labster: Spanish, French, German and Italian (100+ simulations)
    ([Labster help](https://help.labster.com/en/articles/1309415-can-i-play-a-simulation-in-another-language)).
  - ChemCollective: Español, Català, Português (Br) and others
    ([vlab](https://chemcollective.org/chem/common/vlab/vlab.php)).
- **A suggested order.**
  1. **Spanish:** US Hispanic-serving institutions plus Latin America and Spain.
  2. **Portuguese (Brazil).**
  3. **French and German.**
  4. **Simplified Chinese.**
  5. **Arabic,** as the right-to-left test case.

  Beyond item 1, the order is judgement, not data **[unverified]**.
- **The PhET model for scale.** Instructors volunteer translations through a translation utility, "a contributor
  model similar to the Wikipedia editing model"
  ([Adams et al. 2010, J. Sci. Educ. Technol.](https://link.springer.com/content/pdf/10.1007%2Fs10956-010-9275-y.pdf)).
- **Godot's support.**
  - Gettext PO with plurals, and Controls translate their own text keys.
  - Automatic mirroring for right-to-left layouts.
  - Pseudolocalisation, including `fake_bidi`, to catch layout problems early.
  - Source: [Godot 4.7 i18n docs](https://docs.godotengine.org/en/4.7/tutorials/i18n/internationalizing_games.html).
  - **Most of the game's text is drawn by the native `Ui`, not by Godot Controls.** Translation therefore belongs
    in the native layer: a string table keyed by message id, plus plural and number formatting. The native layer
    then also needs bidirectional text shaping, or it must hand text runs to the host.

### 7.2 Chemistry notation pitfalls

- **Decimal marker.** The 22nd CGPM (2003, Resolution 10) allows "either the point on the line or the comma on
  the line". The SI Brochure uses a point in English and a comma in French. Digits are grouped in threes by a
  space, never by a comma or a point
  ([BIPM Resolution 10](https://www.bipm.org/en/-/resolution-cgpm-22-10);
  [NIST SP 811 style](https://www.nist.gov/document/j-032-writing-si)). Consequences:
  - Typed input in the report, the calculator, `note` and the pour box must accept the locale's decimal marker.
    It must never read "1,500" as ambiguous; refuse grouping separators in input.
  - Display should group with a thin space.
  - CSV export from the notebook must not use a comma separator when the decimal marker is a comma. Use a
    semicolon, as European spreadsheets expect **[unverified convention]**.
  - Significant-figure checking (§3.2) must count digits independently of the marker.
- **Substance names.**
  - IUPAC writes in English, and national bodies translate its recommendations for "only … a subset of
    languages". German has the GDCh; Spanish and French have published editions
    ([IUPAC Empfehlungen](https://iupac.org/publications/pac/empfehlungen.html);
    [IUPAC bibliography](https://iupac.qmul.ac.uk/bibliog/books.html)).
  - An EU workshop named German word concatenation the main difficulty (as summarised in search results from the
    IUPAC pages above).
  - Practical consequences **[examples from general knowledge, unverified]**:
    - Element names differ (Na: sodium, Natrium, sodio; K: potassium, Kalium; W: tungsten, Wolfram).
    - Word order of salts inverts in Romance languages (sodium chloride, chlorure de sodium, cloruro de sodio).
    - Trivial names differ (blue vitriol, Kupfervitriol).
    - So names must be generated per language from structured data (cation and anion with their charges, the
      hydrate count), never by string concatenation of English parts.
  - **Formulas, element symbols, units and state symbols are invariant.** Keep them out of translation.
  - The species cards (S4) are "generated from the simulation's own data". Per-language name rules can be added
    there.
- **Units and symbols.** "L" against "l", and "M" against "mol/L" or "mol dm⁻³", vary by country and textbook
  **[unverified]**. Make the concentration unit a locale or course setting.
- **Number words and plurals** in instructions ("3 drops"): use the PO plural forms that Godot supports.

---

## 8. A trust page: how simulations state their limits

- **PhET's practice.**
  - Each simulation's "Tips for Teachers" has a teacher's guide whose standard section is "Important modeling
    notes / simplifications"
    ([SERC: how to teach with PhET](https://serc.carleton.edu/sp/library/phet/how.html)).
  - Examples: "the collision model is simplified to be a basic elastic collision"
    ([Reactions and Rates guide](https://clixplatform.tiss.edu/phet/files/teachers-guide/reactions-and-rates-guide.pdf)),
    and "not designed to be used as a comprehensive tool"
    ([Energy Forms and Changes guide](https://clixplatform.tiss.edu/phet/files/teachers-guide/energy-forms-and-changes-guide.pdf)).
  - PhET's facilitation guide asks students to reflect on "limitations and advantages" and "the nature of
    science" ([PhET strategies guide](https://phet.colorado.edu/files/guides/TeacherGuide_StrategiesForFacilitation_en.pdf)).
  - NSTA suggests activities in which students identify a simulation model's simplifications and compare its data
    with other sources ([NSTA teaching simulations](https://www.nsta.org/teaching-simulations)).
- **What the game already has.**
  - GAME_SPEC §20 lists the declared simplifications.
  - CURRICULUM principle 1 distinguishes a difference *from theory that reality has* from a difference *from
    reality itself*.
  - `docs/DATA_SOURCES.md` and `data/sources.json` record every value's source and confidence.
  - The measured-kinetics tests (`test_measured.cpp`) hold values to their sources.
  - The report's `why` lists reasons.
- **A generated trust page per experiment.** The content can be assembled from data, so it stays true as the code
  changes, and a ctest can check that every experiment has one.
  1. **What this experiment models:** the species, reactions and processes it uses.
  2. **Where it agrees with the textbook and where it should not.** These are real effects: heat lost to the
     glass, activities, vapour pressure. Generated from the report's `why`.
  3. **Where it differs from reality:** the declared simplifications that touch this experiment (from §20),
     with their size where known (for example, "water boils at 100.44 °C").
  4. **The data behind it:** each value used, its source and its confidence (from `sources.json`), with a "tested
     at the source's conditions" mark.
  5. **What the visuals are not.** The spectral rendering is physical. Overlays and the micro-view lens (§15)
     are illustrations, and their representational choices are listed.
  6. **The instruments' errors:** each instrument's resolution and error class (§13 Readings).
- **The audience is the instructor, not the student,** matching PhET's teacher-guide placement. Instructors may
  turn the page into a student activity ("find the simplification"), as NSTA suggests.

---

## 9. Error-analysis tools for the notebook (first and second year)

The user's direction is to provide tools that apply these concepts without teaching them yet.

- **What courses expect.** The ACS's 2023 guidelines (updated 2025) govern approved programmes
  ([ACS guidelines](https://www.acs.org/education/policies/acs-approval-program/guidelines.html)). ACS analytical
  guidance lists "hypothesis testing, outliers, confidence intervals, errors, analysis of variance"
  ([ACS analytical guidance 2025](https://www.acs.org/content/dam/acsorg/education/standards-guidelines/approval-program/resources/analytical-guidance-2025.pdf)).
  Programme outcomes include identifying "the main possible sources of error in laboratory measurements" (as
  summarised from a university's ACS-aligned goals in search results).
- **How students reason about variance.** Students tend toward "point" reasoning, where one measurement is the
  true value, rather than "set" reasoning about a spread. When comparing data sets they compare means and ignore
  spread
  ([Buffler, Allie, Lubben; summarised in arXiv 1707.01980](https://ar5iv.arxiv.org/html/1707.01980);
  [arXiv 2306.14997](https://arxiv.org/pdf/2306.14997)). That is physics education research, but chemistry labs
  report the same values. Tools that make spread visible (replicates plotted with their mean ± s) support set
  reasoning without a lesson.
- **Standards for uncertainty.**
  - The GUM, JCGM 100:2008, defines the combined standard uncertainty and the law of propagation (5.2.2; Annex E)
    ([BIPM/Oxford copy](https://users.physics.ox.ac.uk/~palmerc/Datafiles/BIPM.pdf);
    [ISO-hosted §4](https://www.iso.org/sites/JCGM/GUM/JCGM100/C045315e-html/C045315e_FILES/MAIN_C045315e/04_e.html)).
  - JCGM GUM-1:2023 is the newer introduction ([BIPM](https://bipm.org/documents/20126/2071204/JCGM_GUM-1.pdf)).
- **Outliers.** Dixon's Q "has been superseded as the recommended method (ISO 17025) by the Grubbs test". Dixon's
  Q is "deprecated in favour of Grubb's test" in at least one course
  ([RSC Analytical Methods Committee brief](https://pubs.rsc.org/en/content/articlehtml/2015/ay/c5ay90053k);
  [U of Toronto notes](https://sites.chem.utoronto.ca/chemistry/coursenotes/analsci/stats/Outliers.html)).
  Published Q tables have contained errors (Rorabacher 1991, *Anal. Chem.*, as cited there).

**Proposed tool set.** Each item gives the tool, then the year it is used in **[the year mapping is from
background knowledge, unverified]**, then where it lives.

| Tool | Year | Where | Notes |
|---|---|---|---|
| Significant figures: display a value to n figures; count a typed value's figures; round a computed result to the inputs' least precise | 1 | calculator and report | Show the rule applied; never silently round a typed value |
| Percent error (against the textbook) and percent difference (between trials) | 1 | report and notebook | The report already shows the student's value beside the ideal and the truth |
| Mean, standard deviation (n−1), standard error, range, of a selected column or of replicate entries | 1 | notebook | Replicates are notes or records with the same label |
| Confidence interval of the mean (Student's t, 95 %) | 1–2 | notebook | Small-n t table built in |
| Propagation of uncertainty: sum or difference in quadrature, relative for products and quotients, a general function by partial derivatives (GUM 5.2.2) | 1–2 | calculator | The calculator already "shows each step"; add a ± column to each quantity, with instrument resolution and error as default inputs (§13 Readings knows them) |
| Instrument uncertainty as an input: a reading's resolution (rectangular, a/√3) and stated error class | 1–2 | readout and notebook | GUM Type B; the game knows each instrument's class |
| Least-squares line with standard errors of slope and intercept, and residuals | 1–2 | notebook (`fit_line` gains σ_slope, σ_intercept and a residual plot) | Today the fit gives slope, intercept and R² only. Beer–Lambert, Clausius–Clapeyron, Arrhenius and kinetics plots all need the slope's uncertainty |
| Weighted least squares (1/σ² weights) when points carry uncertainties; error bars on plots | 2 | notebook | Needed once readings carry ± |
| Uncertainty of an interpolated or extrapolated value from a calibration line (an unknown's concentration from a Beer–Lambert line) | 2 | notebook | Experiment 34 |
| Outlier test: Grubbs (recommended), with Dixon's Q as an option since many first-year manuals use it | 1–2 | notebook | Flag only; the student decides to exclude, and the exclusion is logged |
| t-test comparing two means, or a mean against a reference value | 2 | notebook | "Is my value consistent with the textbook's?" |
| Derived columns with propagated uncertainty (ln x with σ/x; 1/T with σ/T²) | 2 | notebook | The transforms ln and 1/x exist already |
| Export of the notebook (CSV with the locale's separator; plot images) | 1 | notebook | So students can use their own spreadsheet, as courses often require |

**Not as tools for now, per the user:** explanations, quizzes or lessons on why n−1, when to reject an outlier,
or what a confidence interval means. These can come later with the experiments' progression.

---

## 10. The remaining requests, briefly

- **Timetable fit.**
  - Labster's labs run about an hour (one user complaint about replaying "an hour-long lab",
    [Trustpilot](https://ca.trustpilot.com/review/labster.com)).
  - Teaching-lab periods are typically 2 to 4 hours, and lecture demonstrations 5 to 10 minutes
    **[unverified: no source retrieved]**.
  - Design implications:
    - Each experiment should state its expected time at a person's pace. The person-paced tests can measure it.
    - Split long experiments into resumable parts. Save and load exist.
    - Use the speed slider for waiting phases (cooling, crystallising).
    - A lecture version needs to run in under 10 minutes using fast-forward and "jump to event" (§4).
- **Group work.**
  - PhET's chemistry studies used self-selected groups at one simulation (Moore et al. 2013, §1.2). Whole-class
    inquiry with one projected simulation is a documented mode (PhET whole class, §4).
  - A shared seed lets a group work on one unknown across several machines. A shared notebook, or a merge of
    notebooks, lets them pool data.
  - Roles (operator, recorder, analyst) cost nothing to support if the notebook can be shared.
  - No source retrieved on online collaborative chemistry labs **[gap]**.
- **Molecular-level overlay.** See §1.4. Probe before showing, list what the picture leaves out, avoid directed
  intent, and link the three levels on one screen.

---

## 11. Gaps in this research

- The search budget ran out before these could be checked:
  - Hofstein and Lunetta 2004.
  - Baker's gaming-the-system work.
  - Chamberlain et al.'s guidance result.
  - FERPA and GDPR specifics.
  - The European Accessibility Act and EN 301 549.
  - Managed-Windows deployment practice.
  - University device mix.
  - The 2025 Chromebook share from a primary source.
  - Lab-period lengths.
  - Language-market sizes.
  - Studies of online group lab work.

  Each is marked **[unverified]** where used.
- Several RSC and Elsevier full texts refused automated fetches. Claims from them are limited to abstracts and
  snippets.
- Brinson (2015) was read only through secondary summaries.
