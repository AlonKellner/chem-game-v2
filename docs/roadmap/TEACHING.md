# Teaching: what a professor needs from the game

> **Retired as a direction on 2026-12-06 (Stage 231, the community pivot).** The user turned the game from a
> classroom tool into a community sandbox: replays, levels as challenges, side-by-side replays and comparisons,
> settings, nothing tied to a class such as grading. What survives went to `COMMUNITY.md`. This document is kept as
> it was written; each section below is marked **kept**, **moved**, **retired** (built, then removed in Stage 231) or
> **dropped** (never built).
>
> | Section | Now |
> |---|---|
> | §1 The evidence | Kept as background |
> | §2 Tools without a bench (R-TOOL-*) | **Kept** (T-TOOL). Mostly **open**: a status in each row of §2 |
> | §3 Assessment | **Dropped** (T-TEACH-1); the seed per student **retired** in Stage 231 |
> | §4 Analytics | **Retired** in Stage 231; many players' replays are T-COM-3 |
> | §5 Lecture and demo mode | **Dropped** (T-TEACH-2); "jump to the next event" and a recorded demo moved to T-COM-3 (**done: Stage 243**) |
> | §6 Accessibility | **Moved:** T-COM-A11Y (`COMMUNITY.md` §6). **Partly: Stages 262, 273, 278, 288** |
> | §7 Localisation | **Moved:** T-COM-L10N. **Open** |
> | §8 Deployment | **Moved:** T-COM-DEPLOY. **Partly: Stages 239, 244, 251** |
> | §9 The trust page | **Kept** (Stage 223), for whoever plays or makes a level |
> | §10 Timetable fit, and groups | Each experiment's time **kept** (Stage 229); groups **retired** in Stage 231 |

**Requirements:** R-TOOL-1 to R-TOOL-4 and R-TEACH-1 to R-TEACH-11 (`REQUIREMENTS.md`).
**Status:** retired as a direction (Stage 231); see the note above. Built before then: §9 (Stage 223), §10 (Stage 229;
its groups retired), the seed per student of §3 (Stage 214; retired).
**Stage:** 141 (2026-12-02).
**Research** (the evidence on virtual labs, comparable products, accessibility, deployment, localisation, every
source): `research/R8_teaching.md`.

The user, 2026-12-02:
> "The lab game should provide the tools to apply lessons like error analysis and other concepts which are taught
> without a bench, but currently should not focus on actually teaching those aspects. That might come as a later
> stage of the game where these kinds of lessons are either baked into the experiments progression, or are just
> available in some format."

and "The rest of your ideas were good, so include them." Those ideas were:
- per-student unknowns and anti-copying;
- auto-graded reports and grades sent to the LMS (`EXPORTS_AND_REPLAY.md`);
- analytics from replays;
- theory against reality (`FEATURE_KNOBS.md`);
- a lecture and demo mode;
- a trust page per experiment;
- data export;
- deployment to student machines;
- accessibility;
- timetable fit;
- group work;
- a molecular-level view.

## 1. What the evidence says, and where the game stands

- **Virtual labs teach concepts about as well as hands-on labs, and hands-on skills less well.** Blended use does
  best (de Jong, Linn and Zacharia 2013; Brinson 2015).
- **Prediction before observation is the most robust single feature.** Watching a demonstration without predicting
  taught almost nothing measurable (Crouch et al. 2004, *Am. J. Phys.* 72, 835).
- **Realism alone does not teach.** Immersive VR raised presence and lowered learning (Makransky et al. 2019).
- **Measurement error matters.** Physical labs' value includes measurement errors. A simulation with perfect data
  loses that.

**What the game already has:**
- predictions (S6);
- instruments with seeded errors (T4);
- seeded unknowns (S7);
- reports checked to a tolerance (S5);
- a notebook with fits (S1);
- strict and free tutorials. Free mode is the "implicit scaffolding" that PhET's research favours.

The seeded instrument errors are a selling point to state plainly.

**What instructors value in other products.** They are studied for their gaps, not copied:
1. Authoring or modifying activities (`EDITOR.md`). Its absence is Labster's most cited limit.
2. Randomised unknowns per student.
3. Grades in the gradebook. ChemCollective's printed output shows the gap.
4. A log of what each student did, as in Late Nite Labs' Lab Log (`EXPORTS_AND_REPLAY.md`).
5. The freedom to make mistakes, with enough feedback to recover. Labster's click-through is the complaint; Beyond
   Labz's thin feedback is the other.
6. Accessibility and languages, which are procurement items.

## 2. Tools for what is taught without a bench (R-TOOL-1 to R-TOOL-4)

**Tools now, lessons later**, as the user directed. Nothing below explains *why* n−1, when to reject an outlier, or
what a confidence interval means. Those lessons are a later phase (R-TOOL-4), in the experiments' progression or
offered as their own format.

### 2.1 Error analysis (R-TOOL-1)

**Partly: Stages 145, 205; left: every row marked open, and the noise under it** (T-TOOL-1, T-TOOL-2).

| Tool | Year | Where |
|---|---|---|
| Significant figures: show a value to n figures; count a typed value's figures; round a result to its least precise input. The rule is shown, and a typed value is never rounded silently | 1 | calculator, report. **Partly: Stage 205 (a lab report's values written to their uncertainty's digits); left: the tool** |
| Percent error (against the textbook) and percent difference (between trials) | 1 | report, notebook. **Open** |
| Mean, SD (n−1), standard error and range of a column or of replicates (entries with one label) | 1 | notebook. **Open** |
| 95 % confidence interval of a mean (Student's t, built-in table) | 1–2 | notebook. **Open** |
| Propagation of uncertainty (GUM 5.2.2): quadrature sums, relative for products and quotients, general by partial derivatives. A ± column on each calculator quantity, defaulting to the instrument's resolution and error | 1–2 | calculator. **Open** |
| Instrument uncertainty as an input (GUM type B; resolution as a/√3). The game knows each instrument's class (`instruments.hpp:16-43`) | 1–2 | readout, notebook. **Done: Stage 145** (each entry's stated uncertainty, in the exports) |
| A line fit with the standard errors of slope and intercept, and residuals. Today `fit_line` gives slope, intercept and R² only (`notebook.hpp`) | 1–2 | notebook. **Open** |
| Weighted least squares (1/σ²) and error bars | 2 | notebook. **Open** |
| The uncertainty of a value read off a calibration line (an unknown from a Beer–Lambert line) | 2 | notebook. **Open** |
| Grubbs' outlier test (recommended; ISO 17025 superseded Dixon's Q), with Q as an option since many manuals use it. It only flags; an exclusion is the student's and is logged | 1–2 | notebook. **Open** |
| t-tests: two means, or a mean against a reference | 2 | notebook. **Open** |
| Derived columns carry their uncertainty (ln x: σ/x; 1/T: σ/T²) | 2 | notebook. **Open** |
| Export (`EXPORTS_AND_REPLAY.md` §3) | 1 | notebook. **Done: Stage 145** |

**The precondition: readings must vary. Open.** Today each instrument has a fixed seeded offset and no repeatability
noise, so a repeated reading is identical (`research/R3_analytical_physical.md`, statistics section). Statistics need
a per-reading noise drawn deterministically from the seed and the reading's index.
- **The user approved it, 2026-12-02**, "as long as we also add a randomness seed which makes CPU sessions fully
  deterministic (or at least optionally fully deterministic)" (R-SEED-1).
- **The design:**
  - Noise is drawn from (seed, the reading's key, its index), as the hand's miss already is (`instruments::share`).
  - A file may fix the seed, which gives the same session on every machine.
  - Or a session starts from a fresh seed, which is then saved, digested and written in the journal's header. Its
    replay is still exact.
- **The goldens move once,** re-recorded with their evidence. ROADMAP orders this first in the tools track (T-TOOL-1).

**Gates.** NIST's Statistical Reference Datasets are certified answers for the fits; for example, Norris's slope is
1.00211681802045. They become measured gate tests for the notebook's statistics, by the repo's rule for fetched data.

### 2.2 Other concepts taught without a bench (R-TOOL-2, R-TOOL-3)

- **The micro-view lens** (GAME_SPEC §15, specified, not built; T-TOOL-3). **Open.** A submicroscopic overlay. What
  the evidence asks of it:
  - **Ask for a prediction before it opens,** as VisChem does (Tasker and Dalton 2006).
  - **List what the picture leaves out.** §15 scales particle counts by the log of the mole fraction and speed with
    temperature; each choice is a representation a student may read literally. The list goes on the trust page.
  - **No "directed intent".** Particles meet by chance, weighted by the rate. They never move toward a partner.
  - **Link the three levels on one screen:** the vessel, the lens, and the species card or balanced equation (S4).
  - Per the user's rule, the lens is an overlay: flat, not spectral.
- **The reference (S4)** already gives periodic-table and species cards from the game's own data. **Molecular
  geometry, VSEPR and Lewis structures** need structure per species, which is the organic track's first step
  (`UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §2) and landed in Stage 470 (a species' `smiles`). A "model kit" view is a tool on
  the same data (T-TOOL-4). **Open.**
- **Substance identification** (GAME_SPEC §16, specified): tests and spectra as tools (T-TOOL-4). **Open.**
- **Lessons on these concepts** (R-TOOL-4): a later phase; recorded so it is not lost. **Deferred by the user.**

## 3. Assessment (R-TEACH-1, R-TEACH-2)

**Dropped 2026-12-06 (T-TEACH-1).** The seed per student (Stage 214) was retired in Stage 231: a level's seed is its
bench's. A file's limits stay, as a level's rules (`EDITOR.md` §2.7).

- **A seed per student.**
  - It is derived from the course key, the assignment and the student's id, so the instructor can regenerate any
    student's bench. The seed is in the save and the digest already.
  - Two students with the same unknown still read differently, through their instruments' offsets. Copied numbers
    then fail the consistency check below.
  - A shared seed stays available for group work and lectures.
- **Two kinds of correctness in a report.** Today a report has one tolerance against one truth.
  1. **Consistency:** does the answer follow from the student's own recorded readings, recomputed by the calculator?
  2. **Accuracy:** is it within a tolerance of the truth, widened by the instrument errors in play (propagated as in
     §2.1)?

  Homework systems check only the first, and only for fixed problems. A simulation that knows the student's data
  can do both.
- **Significant figures are a separate, switchable check,** with its rule named. WebAssign's defaults are ±2 %, or
  ±1 in the last digit when figures are checked. "Value right, precision wrong" is reported apart from "value
  wrong".
- **Typed answers and attempts are kept.** Today they are not saved (`ui_impl.hpp:474-513`). Attempts are capped or
  shown to the instructor, since repeated checking against a tolerance is a search.
- **Rubrics.** The report items are the machine-graded rows. "Why they differ" answers are graded by hand, with the
  tutorial's `why` as the key. The LMS's own rubric holds the hand-graded part.
- **Pre- and post-lab.** `predict` items are a pre-lab already. A short post-lab set ("what would change if…") uses
  the same report machinery.
- **Limits declared by the assignment's file** keep the answer out of an honest student's view (`EDITOR.md` §2.7).
  The user's design: one sandbox build, limits only from files, and anyone can author them. **Integrity does not
  rest on hiding:**
  - each student has their own seed;
  - the answer must agree with the student's own readings;
  - the grade comes from a replay on the instructor's side (`chem_tool grade`, or the LTI service:
    `EXPORTS_AND_REPLAY.md` §5).

## 4. Analytics (R-TEACH-3)

**Retired in Stage 231** (built in Stages 211, 218, 222). R-TEACH-3 now asks for many players' replays loaded and
navigated (T-COM-3 to T-COM-5; done: Stages 243, 249, 250, 255).

Analytics come from replays (`EXPORTS_AND_REPLAY.md` §4): a timeline per student, mistakes across a class, time on
task, instrument use, and integrity flags.

## 5. Lecture and demo mode (R-TEACH-4)

**Dropped 2026-12-06 (T-TEACH-2).** Items 2 ("jump to the next event") and 8 (a recorded demonstration) moved to the
replay library (T-COM-3, done: Stage 243); item 3 (side by side) to T-COM-4 (done: Stage 250) and T-KNOB-3 (done: Stages
300, 301).

1. **A prediction gate.** The lecture mode pauses before the outcome and shows a prompt for clicker or peer voting,
   driven by `predict` items.
2. **Jump to the next event.** Speed already runs from 1e-6× to 1e6× (Stages 115–117). The mode adds "jump to the
   next event" (the endpoint, the boil, the precipitate), pause and step.
3. **Side by side:** two benches, or a real lab against a shadow lab (`FEATURE_KNOBS.md` §6).
4. **Legible on a projector.**
   - A light or high-contrast frame around the bench, larger readouts and labels, and bold vessel outlines.
   - A "show values" overlay, so a colour change is also a number. This serves colour vision too (§6).
   - Projectors wash out dark scenes; PhET's `colorProfile=projector` is the precedent.
5. **Annotation:** a pen, arrows and labels pinned to vessels, as an overlay.
6. **A live plot, full screen**, as a titration curve draws.
7. **The answer hidden** from the room: truth, debug and the report's ideal.
8. **A recorded demonstration**, replayed on any machine from its journal, for runs too slow or risky to do live.

## 6. Accessibility (R-TEACH-5)

**Moved to the community area: T-COM-A11Y** (`COMMUNITY.md` §6). The design below stands. **Partly:
Stages 262 (the semantic tree, the keyboard, speech), 273 (colour named, every slider by the arrows, readings said), 278 (every drag's twin, 24 px targets),
288 (absorbance and lightness as quantities, every tutorial played by keys); left: sound by hue, patterns, a
colour-vision preview.**

**Standards:** the Game Accessibility Guidelines' basic tier, and WCAG 2.2 applied through WCAG2ICT.

**Colour is never the only sign.**
- About 8 % of men of Northern European descent have a red–green deficiency: about 8 students in a lecture of 200.
- The game leans on colour for indicators, complexes, flame tests, FeSCN²⁺, hydrates, Le Chatelier and crystal
  violet.
- Because everything physical is spectral, the game holds the physics behind each colour and can show that, not a
  recoloured picture. In order of cost:
  1. a named colour and lightness on hover ("pale pink, lightness 82"), as Wright 2022 (*J. Chem. Educ.* 99, 1149)
     did with an app;
  2. absorbance at a chosen wavelength, or a mini-spectrum, in the readout;
  3. a colour quantity a logger can record, so an endpoint is a jump on a plot;
  4. an optional sound mapped to hue or absorbance;
  5. patterns over coloured regions, as overlays;
  6. a colour-vision preview for authors.
- A recolouring filter conflicts with realism. If offered, it is a host post-filter, off by default and labelled.

**Every drag has a single-pointer twin** (WCAG 2.5.7):
- pick and place by click;
- typed or stepped amounts for every continuous control (`pour {ml}` and `tip {g}` exist as commands);
- a precision mode;
- the speed slider, so the endpoint becomes a matter of timing rather than dexterity;
- targets of at least 24×24 px (WCAG 2.5.8). Small items on the 56 × 30 bench drawn at half scale (Stage 134) need
  checking.

**Screen readers and keyboard-only play.**
- Before Stage 262 a screen reader saw nothing. The host paints one `Node2D`, while Godot's AccessKit support (4.5+,
  experimental) covers Control nodes.
- The native `Ui` already knows every element (`Ui::locate`). The path is a **semantic tree through the C API**
  (each element's role, name, value, state and actions), published by the host as accessibility nodes. Logic stays
  native and the host stays thin.
- A keyboard bench: Tab between items, Enter for an item's actions, the target picked from a list, amounts typed.
- Instruments **speak** their readings, as talking lab instruments do for blind chemists. Readings are first-class
  data here.

**Tests.** A person-paced accessibility variant plays each tutorial with keyboard or single-click gestures only.

## 7. Localisation (R-TEACH-6)

**Moved to the community area: T-COM-L10N.** The design below stands; "a course setting" reads "a setting".
**Open.**

- **The text is native,** so translation lives in the native layer: a string table by message id, plurals, number
  formatting, and bidirectional text (or text runs handed to the host). Most text is drawn by `Ui`, not by Godot
  Controls.
- **Decimal marks.** Typed numbers (report, calculator, note, the pour box) accept the locale's decimal mark, as the
  SI allows either (CGPM 2003, Resolution 10). Grouping separators are refused in input. Display groups digits with
  a thin space. A CSV export uses a semicolon when the decimal mark is a comma.
- **Names are generated, not concatenated.** Substance names are built per language from structured data (cation,
  anion, charge, hydrate): sodium chloride, chlorure de sodium, Natriumchlorid. Formulas, symbols, units and state
  symbols are never translated. The concentration unit (M, mol/L, mol dm⁻³) is a course setting.
- **Order:** Spanish first (PhET's second language), then Portuguese (Brazil), French and German, Simplified
  Chinese, and Arabic as the right-to-left case. Beyond Spanish the order is judgement.

## 8. Deployment (R-TEACH-7)

**Moved to the community area: T-COM-DEPLOY.** The design below stands; "grades sent later or a submission bundle"
no longer applies. **Partly: Stages 239 (packages for macOS, Windows and Linux), 244 (OFF without a compute device),
251 (a web build at OFF); left: signing and publishing.**

**Where students are:**
- Chromebooks are about half of US K-12. The exact 2025 share is unverified.
- University students mostly bring Windows or macOS laptops.
- Low-end Windows laptops have Intel integrated GPUs, usually with Vulkan but little throughput.

**What Godot 4.7 allows:**
- Compute only in Forward+ and Mobile.
- Compatibility (OpenGL, WebGL 2) has none.
- The web export is Compatibility only, and official Godot has no WebGPU.
- A machine without Vulkan or D3D12 falls back to Compatibility, where the bench is drawn flat (OFF, Stage 244).

| Path | Reaches | The optical pass |
|---|---|---|
| Native desktop, Forward+ (today) | own laptops, lab PCs | GPU tiers (`GPU_QUALITY.md`) |
| Native desktop without Vulkan or D3D12 | old lab PCs | **OFF** (`GPU_QUALITY.md` §3.1) |
| Android, Mobile renderer | managed Chromebooks and tablets that allow Android apps | LOW at most; touch-first screen |
| Web, official Godot | any browser, locked-down Chromebooks | **OFF**, or the pass as a fragment shader (the shared per-pixel source makes it plausible; whether the pass needs what WebGL 2 lacks is unreviewed) |
| Web, unofficial WebGPU fork | WebGPU browsers | compute, at high risk |

**So the GPU-off tier is a deployment requirement, not an option.** The other deployment needs:
- installers and code signing;
- MSI packaging for managed Windows;
- offline use, which is native by nature, with grades sent later or a submission bundle;
- a licensing decision.

## 9. The trust page (R-TEACH-8)

**Kept. Done: Stage 223**, for whoever plays a level or makes one; each reason's measured share since Stage 332. Left: what
is on by the knobs, and the GPU tier in use.

One page per experiment, **generated** from data so it stays true as the code changes. A ctest checks that every
experiment has one. It is for the instructor, as PhET's teacher guides are, and an instructor may turn it into a
student activity ("find the simplification"). Its sections:
1. **What the experiment models:** species, reactions, processes. With the feature knobs it is also "what is on".
2. **Where it differs from the textbook, as reality does:** from the report's `why`. With knobs, each reason's
   measured share (`FEATURE_KNOBS.md` §6).
3. **Where it differs from reality:** the GAME_SPEC §20 rows that touch it, with their size where known (water boils
   at 100.44 °C).
4. **The data behind it:** each value used, its source and confidence (`data/sources.json`,
   `docs/DATA_SOURCES.md`), and whether it is tested at the source's conditions.
5. **What the pictures are not:** the spectral rendering is physical; overlays and the micro-view are illustrations,
   with their choices listed. With the GPU knob, the tier in use.
6. **The instruments' errors:** resolution and class.

## 10. Timetable fit, and groups (R-TEACH-9, R-TEACH-10)

**Each experiment's time kept** (Stage 229, `data/times.json`). **Groups retired in Stage 231** (`seed: per_group`,
the merged notebook, D17); R-TEACH-10 dropped.

**Fitting a timetable.**
- Each experiment states its expected time at a person's pace. The person-paced tests can measure it.
- Long experiments split into resumable parts; save and load exist.
- Waiting phases (cooling, crystallising) use the speed slider.
- A lecture version fits in 10 minutes with "jump to the next event".
- The curriculum research found first-year labs to be about one 3-hour session a week, and third-year labs 4–6 hours
  or whole days (`research/R1_curricula.md`).

**Groups.**
- A shared seed lets a group work one unknown on several machines.
- A shared or merged notebook pools the data.
- Roles (operator, recorder, analyst) then cost nothing.
- No study of online group chemistry labs was found.

## 11. Open: questions for the user

(Questions 3 to 5 travel with §6 to §8 to the community area.)

1. ~~Student or instructor build?~~ **Answered 2026-12-02:** one sandbox build; limits only from files; a teacher mode
   in the settings only if teacher features would clutter the student's screen (`EDITOR.md` §2.7). **Amended
   2026-12-06:** no teacher mode; a published level's rules are held, and a player edits a copy (`EDITOR.md` §2.7).
2. ~~Statistics and repeatability noise?~~ **Answered 2026-12-02:** noise, with a determinism seed (§2.1).
3. Should the web route be OFF only, or should the fragment-shader port of the pass be planned?
4. Is it acceptable that a colour-blind filter is offered only as a labelled host post-filter?
5. Which language comes first, if any, before the tools and the editor?
