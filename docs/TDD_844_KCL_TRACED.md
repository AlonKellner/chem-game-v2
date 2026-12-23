# Stage 844: the user's setup rule; the KCl-into-water validation case made an instrument gap

No behaviour of the lab and no record moves. The evaluation's protocol, its scorer, and one validation case's run.

## The rule (EVALUATION.md §4)

The user, 2026-12-22, through the inbox, verbatim: "I allow fixing the setup if it's really not matching the experiment
setup or if there's a bug in the setup or engine. I do not approve of exact calibration and setting values following the
values of the experiment. It could be used to try and find mistakes or inconsistencies with reality, but never for actual
fitting." Written into §4: a validation case's setup may be mended after a reading where it does not match the paper's
apparatus or procedure, or has a bug; never a value set to the experiment's own number. The test set's rule is unchanged.
§1 gains "Writing a case's run": a calorimeter calibrates its own energy equivalent in the bench and corrects its drift.

`tools/evaluate.py freeze CASE --setup WHY --e-before E`: validation cases alone; the session, bench and workings may
change; both setups' hashes (`parts_before`, `parts_after`), both workings and both scores (`E_before`, and `E_after` at the
next score) logged in `frozen.json`. `tools/test_evaluate.py`: a setup change refused as a harness mend, refused without
`--e-before`, logged with it, E_after written, a test case refused.

## The KCl case

Pack traced potassium-chloride-into-water-0.111-molal (E +5.31): the engine's heat is right (17.48 kJ/mol), the run's
stand-in was not the paper's calorimeter, and it was set by the paper's own numbers (583 g of glass chosen for 1732 J/K; the
formula's 1732.24). Mended to the paper's, it would calibrate electrically in a closed, insulated, stirred vessel: the lab
has no heater that heats a liquid and no such vessel (a survey of `data/glassware.json`, `native/core/src/circuit.cpp`:
a resistor's heat goes to the room). So (inbox q454 A) the case is an instrument gap, frozen by `--setup` with the
stand-in's hash and E in its history; counted not reproduced as before (headline 1 of 24 unchanged; the four run: median
|E| 1.25). The inbox asks Pack for the apparatus; when it lands, the case is mended to the paper's and scored once.

## An audit of the other runs (read only)

Every run checked for values set to the experiment's own numbers: the development case
copper-sulfate-heat-of-hydration-two-dissolutions multiplies by Thomsen's water equivalent (606, 608 x 4.184) with glass
sized to it (likely the same kind; development counts for nothing in the score); silver-chloride-in-ammonia-25c sizes its
ammonia's volume with the measured solubility (about 2 %; doubtful: the strength is a stated condition). Both told to the
inbox; nothing changed here.

## Phases

| # | Phase | State |
|---|-------|-------|
| 1 | §4 and §1; `evaluate.py --setup` and its tests (evaluate_scorer: ok) | done |
| 2 | The KCl case an instrument gap; frozen, scored; `evaluate.py check`: 36 runs, 0 refused | done |
| 3 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 456) |
