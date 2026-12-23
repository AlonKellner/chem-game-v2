# The engine's evaluation: its protocol

How the chemical engine is judged against published experiments it was not fitted to. The user, 2026-12-21:

> Engine evaluation: this game has a chemical engine. I want to seriously evaluate this engine, by taking well recorded
> experiments which have been reproduced more than once, and try to reproduce them in our engine without and fitting, and
> see if the results reproduce. This should have a validation set for any fixes we want to make, and a test set, which is
> just to calculate the final score of the engine. The goal is for the engine to be able to reproduce reasonable
> reproducible experiments without fitting.

Approved before any run (the inbox's question 129, on the user's behalf, 2026-12-21). A change to it after the list is
frozen (§6) is written here with its date and its why, and the scores before and after it are not compared.

## 1. What qualifies

A case is one published experiment: a set-up, what was done, and what was read. All of these hold:
1. **Its conditions are published**: amounts or strengths, temperature, pressure and vessel where they matter, how and when
   it was read. What the lab needs and the paper does not give is listed; a case where a guess at it could move the result
   by more than its uncertainty does not qualify.
2. **It was repeated independently**, by two groups or more, or in an interlaboratory study. A paper quoting another's
   number is no repeat.
3. **It has an uncertainty U**, at 95 %: the stated one, or the spread between the repeats where that is wider. A repeat that
   disagrees is left out of the spread only for a reason a published paper gives, and is logged.
4. **It can tell a good model from a poor one**: the total uncertainty U_T = √(U² + U_c²) (§4) is within its kind's limit:

| What is read | U_T at most |
|---|---|
| pH | 0.15 |
| a voltage | 10 mV, and a fifth of the difference it is about |
| a boiling or freezing point's shift; a rise or fall of temperature | a tenth of it |
| an amount, a strength, a solubility, a yield, a mass, an absorbance | 10 % |
| a gas's volume or pressure | 5 % |
| a heat | 5 % |
| a conductivity; a diffusion | 5 %; 10 % |
| a share between two liquids; a distillate's make-up | 15 % |
| a time, a rate, a rate constant | 20 % |
| a viscosity; the temperature of a change (added 2026-12-21, after cases that read them were found) | 5 %; 2 K |

5. **The lab can show what was read**: a temperature, mass, volume, pH, voltage, absorbance, pressure or time.
   The limit above is held to what the paper's instrument read, not to a number worked out from it;
   what is read against the clock is a rate.
6. **Its result is not one batch's own property.** What a named clay, carbon or soil takes up is measured, not reckoned from
   what it is made of: the engine could only be given the answer. (Added 2026-12-21, during the search; two cases went by it.)
7. **Its source and its terms are recorded**, as any source's.

**Writing a case's run** (Stages 831, 844): the run does what the paper did, not only what it read. An amount weighed in is
taken from the bench, never from a first reading. A calorimeter's energy equivalent is measured in the run's own bench, as
the paper measured its own (an electrical heat, or a reaction of known heat, into the same vessel, read the same way), and
its drift is corrected as the paper corrected it (a blank run, or a fore and after period); a paper's own energy
equivalent is never carried into a stand-in vessel that is not its calorimeter.

## 2. Which experiments, and who chooses

60 cases, 5 from each of 12 areas: acids and bases; solubility and precipitates; complexes and colour; cells and
electrolysis; rates in solution; rates at a surface; heats of reaction and solution; boiling, freezing and vapour; gases;
diffusion and conductivity; extraction and distillation; heating, cooling and burning.

**So that easy ones are not picked:**
1. The topics are drawn, not chosen. Every experiment listed in the contents of five printed courses is put in its area,
   without asking whether the engine can do it: Findlay, *Practical Physical Chemistry* (1915); Gray, *A Manual of Practical
   Physical Chemistry* (1914); Spencer, *An Experimental Course of Physical Chemistry*, I and II (1911); Lamb, *Laboratory
   Manual of General Chemistry* (1916). An area with fewer than ten is filled from one more course of its own field: rates at
   a surface from Holmes, *Laboratory Manual of Colloid Chemistry* (1922), extraction and distillation from Cohen,
   *Practical Organic Chemistry* (1913). All were printed before 1929 and so are out of copyright in the United States; read
   at archive.org, and only titles are taken from them. Left out, each logged: what is no experiment on matter (an
   instrument's setting up), a survey of an element's reactions that names no measurement, and what belongs to none of the 12
   areas (density of solids and liquids, surface tension, refraction, the rotation of light, radioactivity).
   In each area the titles are sorted by SHA-256(salt + title): the first five are its topics, the rest its replacements in
   that order. The pool was fixed first, then the salt was made, once, and the list drawn. All three stay secret until the
   test set is retired, for with them anyone could draw the topics again. Their SHA-256:
   - the pool: `4da1f9ad8fa45fc99ab43c24b898ceadb47648ef4766bd03d828d30b0dcca69f`
   - the salt: `4f5a80f1500d84ddcf509effaa3c6c70fe830eadc006dfa03df86d952227c998`
   - the list: `32d67c565e70433a458d007a7b6cd72044629d9c4587a86f43d4fa24dfbe29c0`

   One reading serves one topic only, even from two papers: of two topics, the one whose title it meets less takes its next.
2. For each topic the candidates are taken in this order: an interlaboratory study or a certified value with its method; then
   the one with the most independent repeats; then the earliest published.
3. The first that qualifies (§1) and is not excluded (§3) is the case. Each one passed over is logged with its reason.
4. A topic with no such experiment is replaced by its area's next, and logged.
5. No candidate is run, nor its result estimated with the engine, before the list is frozen.

## 3. What our data already holds

A case is excluded from the validation and test sets where any of these holds:
- its paper or its measurement is cited in `data/sources.json`, `docs/DATA_SOURCES.md` or a test;
- a test or a record already holds the engine to the same reading at the same conditions, by whatever source;
- a value its run uses was calibrated on it;
- a value its run uses comes from an evaluation that took in the same measurements, and the case's result is that value or
  follows from it alone.

It is checked by listing the run's species and reactions, reading each value's source (`chem_tool tables --provenance`), and
looking through each evaluation's references. One whose references cannot be read counts as holding the case, unless the case
was published after the evaluation closed. An excluded
case may be its area's development case, marked so; an area has at most one.

## 4. The score

- **The bench is written from the paper and frozen by its hash before its first run.** No value of the engine is set for a case.
  (Stage 707, the inbox's request 192) A validation or test case written wrong may be mended and frozen again, its why in
  `frozen.json`, only before any reading of it: the scorer marks a case read at its first reading and refuses it after.
  (Stage 831; the user, 2026-12-22, inbox q421: A) **A validation case's harness error may be mended after a reading**: a
  reading taken at the wrong moment or of the wrong quantity, its working changed and nothing else (never a value, a
  constant, the setup, the session or the bench; the scorer holds this by the run's other parts' hashes). Its why, the
  working before and after and the score before and after are logged in `frozen.json` and `docs/evaluation/VALIDATION.md`
  (`evaluate.py freeze CASE --harness WHY --e-before E`). The test set's rule is unchanged: frozen once.
  (Stage 844; the user, 2026-12-22, through the inbox, verbatim: "I allow fixing the setup if it's really not matching the
  experiment setup or if there's a bug in the setup or engine. I do not approve of exact calibration and setting values
  following the values of the experiment. It could be used to try and find mistakes or inconsistencies with reality, but
  never for actual fitting.") **A validation case's setup may be mended after a reading** where it does not match the
  paper's apparatus or procedure, or where the setup or the engine has a bug: its session, bench and workings made to do
  what the paper did. **Never is a run's value set to the experiment's own number**: not the paper's energy equivalent, not a
  mass, a time or a grain moved toward a match; a quantity the paper measured in its apparatus (an energy equivalent, a
  cell constant) is measured in the run's own, by the paper's procedure. A comparison with the paper's numbers may find a
  mistake or an inconsistency with reality, never fit. Its why, both setups' hashes and both scores are logged in
  `frozen.json` and `docs/evaluation/VALIDATION.md` (`evaluate.py freeze CASE --setup WHY --e-before E`). The test set's
  rule is unchanged: frozen once.
- **U_c** is what the uncertainty of the published conditions does to the result: the engine run at their ends.
- **E = (engine − measured) / √(U² + U_c²).** A case is reproduced where |E| ≤ 1; one with several readings, where the root
  mean square of its E is.
- **The headline is the share of all the set's cases reproduced**, a gap (§5) counted as not reproduced, with its 95 %
  interval (Wilson). For 24 cases it is wide: at half reproduced, 31 to 69 %.
- **Beside the headline, wherever it is printed, one line says what the 60 do not cover**: optical rotation, refraction,
  surface tension, density, radioactivity, and nearly all adsorption. Leaving them out flatters the engine.
- No share is ever printed for the development set: it says little of the score (§6).
- **Beside it**: the share among the cases the engine could run; the share within U_T or 5 %, whichever is wider; the median
  |E|; and **the median U_T**, for a wide uncertainty makes a pass easy.
- **The baseline**: the plain textbook calculation of each case (ideal laws, the same tabulated constants, no engine),
  written before the case is run and scored in the same way. It says what the engine adds.
- A result that moves by more than a third of U at half the time step is a fault of the run, and reported as one.

## 5. Gaps

Decided from the paper and the engine's lists before the run. **A gap** is a species, a reaction, a process or an instrument
that is missing, or a condition outside a law's stated range. It is reported by its kind, never replaced by something
like it, never dropped. **A simplification GAME_SPEC §20 declares is not a gap**: the case is run, scored, and the
simplification named.

## 6. The three sets

12 for development, 24 for validation, 24 for the test: 1, 2 and 2 of each area.
1. The list of 60 is finished and its SHA-256 committed: the list is frozen. Frozen 2026-12-21:
   `12f00faeb013a99c33f88c21b8a41a698010c83d2c68a1eb70d72b99112afaf6`.
2. The seed is the hash of the first land on main after that commit (main then stood at `16722d01584374d202d673ffca7f306d51deba8f`).
   It is Stage 685's land, 2026-12-21 20:17 UTC: `b77c8bcd2bfb465f4363ef45eb8613eb6dd73234`.
3. In each area the cases are sorted by SHA-256(seed + the case's name). An excluded case is the area's development case; else
   the first is. The next two are validation, the last two the test.

**The development and validation cases are in `docs/evaluation/cases.json`** (36): each with its area, what is set up and
done, what is read, the result with its uncertainty and where that comes from, who repeated it, the source and its terms,
and what the paper does not say. `held_already` marks the nine development cases whose reading the game's data or tests
hold already: they try the method and count for nothing. The list of topics, the list of cases and the searchers' notes are
not published, for what is left of them would be the test set.

## 7. The test set, sealed

- Its cases, benches and results are kept encrypted. The repository holds the encrypted file and its hash.
- The key is a secret of a GitHub environment, `sealed-test`, open to main alone and to a run **the user approved**.
- The run prints the total (§4's numbers for the whole set) and nothing else: no area, no case, no gap. Results by case leave
  it encrypted.
- It is run at the first score and then at most once a milestone, each run logged here.
- (Stage 690) **The sealed set, encrypted**: `docs/evaluation/sealed.tar.enc`, SHA-256
  `f57e61e74691505ca53eaf922e2688d7f866149084eec49682dfb453a3e1966a` (Stage 713; Stage 690's was `2a5c4942...0b2b`), AES-256-CBC with PBKDF2 (600 000 rounds; `openssl enc
  -d -aes-256-cbc -pbkdf2 -iter 600000`). It holds the list of 60, the split, the exclusions, the pool, the topics, the
  salt and the searchers' notes; not the papers. (Stage 713) And `test/`: the test set's own `cases.json` and its 24 runs,
  written from the lab's tables alone and frozen (`test/runs/frozen.json`) before their first run. Its key is the environment's secret `SEALED_TEST_KEY`.

**What this does not close.** Sessions on this project use the user's own GitHub login, so a session could technically approve
such a run itself: that is forbidden, and would show in the environment's log. The session that made the list (Year1, with its subagents) has
read the test cases, and its transcript is on this Mac under the same user as every other session: no session reads its
transcript or its files, and Year1 mends nothing in the engine. These are rules, not locks.

## 8. The order of work

§1 to §4 stand still from the list's split on (the inbox, request 148): a change to them is a question first.

1. This protocol, the list, the split.
2. The scorer, and the development cases: faults of the method found, not the engine's. (Stage 690: `tools/evaluate.py`;
   the twelve in `docs/evaluation/runs/`; what they found, `docs/TDD_690_EVALUATION_SCORER.md`.)
3. The validation cases, reported in full to the sessions that mend the engine. (Stage 707: `docs/evaluation/VALIDATION.md`,
   1 of 24 reproduced.)
4. The first score of the test set. It is encrypted (§7) as soon as the environment exists, not only just before the score:
   until then its 24 cases are on one Mac alone.
   (Stage 713: the runs written, frozen and sealed; `.github/workflows/sealed-test.yml` scores them, run by hand on main
   in the environment, once the user has made it and approves the run.)
