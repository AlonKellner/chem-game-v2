# TDD 681: how the engine is evaluated, and on what (Stage 681)

**In short:** the protocol of the engine's evaluation (`docs/EVALUATION.md`), and the 60 published experiments it is
judged on, chosen and split into three sets before any of them is run. The 24 of the test set are sealed.

Documents only: no behaviour of the lab changes, and no record does.

The user (2026-12-21): "I want to seriously evaluate this engine, by taking well recorded experiments which have been
reproduced more than once, and try to reproduce them in our engine without and fitting, and see if the results reproduce.
This should have a validation set for any fixes we want to make, and a test set, which is just to calculate the final score
of the engine. The goal is for the engine to be able to reproduce reasonable reproducible experiments without fitting."

## 1. Decisions (the inbox's question 129, on the user's behalf, 2026-12-21)

| Question | Decision |
|---|---|
| How the test set is sealed | Encrypted; its key in a GitHub environment, for a run the user approves. What that does not close is said in EVALUATION §7 |
| How many | 12 for development, 24 for validation, 24 for the test |
| An experiment the engine cannot run | Counts as not reproduced in the headline; the share among those it can run is printed beside it |
| A wide uncertainty makes a pass easy | A limit on the total uncertainty for each kind of reading, set before the list; the median printed beside the score |
| What the engine adds | A baseline: the plain textbook calculation of the same cases |
| Which of several published experiments | By a rule written before the search (EVALUATION §2) |
| Who mends the engine | Not the session that makes the list (Year1) |

## 2. How the list was made

1. The experiments named in the contents of printed laboratory courses were sorted into the 12 areas: 238 in all.
2. The pool's hash was committed; then the salt was made; then the first five of each area were drawn. The commits show the
   order.
3. Optical rotation, refraction, surface tension, the density of solids and liquids, and radioactivity are in none of the 12
   areas, so they are not judged. The engine does little of these, so leaving them out favours it: the score says nothing
   of them.

4. Six searchers (subagents of this session, reading only) looked for a published experiment for each topic, by one written
   brief: no number that was not read in a source opened, every candidate passed over logged with its reason. Year1 checked
   every case and decided the exclusions. No case was run, and none was passed over for what the engine lacks.
5. The list was frozen by its hash, pushed before the land that split it.

## 3. What changed while searching

Each is dated or said so in EVALUATION. None was made with a result of the engine known.
- **A limit for a viscosity and for the temperature of a change**, after cases that read them were found.
- **The exclusion got stricter**: a case is out also where a test already holds the engine to the same reading, by any source;
  and one published after an evaluation closed cannot be in it.
- **A repeat that disagrees is left out only for a reason some paper gives.** One case went by it.
- **The limit is held to what the paper's instrument read**; what is read against the clock is a rate.
- **One batch's own property is no case** (what a named clay or carbon takes up): the engine could only be given the answer.
  Two cases went by it. This leaves adsorption nearly out of the list.

## 4. What the list is, and is not

- **Nine areas' development case is one our data already holds**, so development says little of the score: it is for finding
  faults of the method.
- **Heats of reaction were the hardest to keep**: the old measurements are in the tables the engine reads. What is left is
  newer, or at strengths no table gives.
- **Many uncertainties are the spread between two to five groups**, worked out here, and wide where there are few. The median
  is to be printed beside the score (EVALUATION §4).
- **Many cases are old** (1853 to 1930), as their papers are open. Some repeats were read as a later paper prints them; how
  each was seen is in the searchers' notes, kept with the test set.
- **The list is on one Mac** (`~/Library/Caches/chem-game-v2/evaluation/sealed`, read-only) until it is encrypted into the
  repository, before step 4 of EVALUATION §8.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The protocol | done |
| 2 | The topics drawn | done |
| 3 | A published experiment for each topic, the exclusions checked | done |
| 4 | The list frozen by its hash (`0578769f3`), split by the next land (`b77c8bcd2`), the 36 cases published | done; the test set is encrypted before its first score (EVALUATION §8, step 4): until then it is on one Mac alone |
| 5 | Sign-off | signed by the inbox, on the user's behalf (2026-12-21; request 148) |
