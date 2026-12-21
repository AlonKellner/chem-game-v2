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

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The protocol | done |
| 2 | The topics drawn | done |
| 3 | A published experiment for each topic, the exclusions checked | |
| 4 | The list frozen by its hash, split, the test set encrypted | |
| 5 | Sign-off | |
