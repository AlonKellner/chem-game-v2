# Stage 690: the engine's evaluation, its scorer and its development cases

`docs/EVALUATION.md` §8, step 2 (the inbox, request 148, at Stage 681's sign-off). §1 to §4 are not changed: this stage
carries them out. No behaviour of the lab, no picture and no record moves.

## 1. The scorer

`tools/evaluate.py` (Python, no packages). A case's run is a file of `docs/evaluation/runs/`, format
`chem-evaluation-run/1`:
- `case`, its name in `docs/evaluation/cases.json`;
- `session`, a `chem-session/1` beside it with its own bench, written from the paper;
- `readings`, each with `name`, `after` (the note of the command it is read after), `value` (an expression of the
  instruments' readings: `{cell uS/cm}`, or `{a celsius @ before}` for another command's), `measured` and `U95`;
- `conditions`, each published condition's ends (`low`, `high`), set by JSON pointers into the bench or the session;
- `baseline`, the plain textbook result of each reading and how it was worked out;
- or, in place of the session, `gap`: `kind` (species, reaction, process, instrument, range) and `what` (§5).

Commands:
- `evaluate.py freeze CASE...` hashes a run's three files into `docs/evaluation/runs/frozen.json`, after opening its
  bench with an empty script (nothing played). A validation or test case is frozen once. A development case may be frozen
  again with `--again WHY`, kept in its history.
- `evaluate.py check` checks that every run is well formed and frozen as it is (ctest `evaluate_scorer` runs it).
- `evaluate.py score [--set S] [--json]` scores only runs frozen as they are.

What `score` does for each run:
- It plays the run with `chem_tool converge SESSION 0`, the lab's own guided steps, and reads every reading after each
  command (`CHEM_CONVERGE_SHOW=*`).
- It plays the run again at each condition's two ends. U_c is the root sum of squares of each condition's larger move.
- It plays the run again with the guide's four limits halved. A move of more than U/3 is reported as a fault (§4).
- E = (engine − measured) / √(U95² + U_c²), and the baseline's E the same way. A case with several readings takes their
  root mean square, with the sign of their mean.

What `score` prints:
- For the development set: each case, and no share (§4).
- For a validation set: the headline, the share reproduced with its Wilson 95 % interval, and on the next line what the 60
  do not cover. Then the share among the cases it could run, the share within U or 5 %, the median |E|, the median U_T,
  and how many the baseline reproduces.
- For the test set: that total alone, nothing of a case (§7).
- For mixed sets: no share.

Two changes in the game's code, both tooling:
- `converge` takes `CHEM_CONVERGE_SHOW=*` for every item.
- `converge_play` puts an instrument's own absorbance (a spectrophotometer's, a centrifuge's cursor; by its reading, not its kind: ctest `lab_kinds`) among a command's readings (`spec A`). The golden records'
  readings (`converge_readings`, `record.cpp`) are not changed.

## 2. The twelve development cases

| Case | Run | E | The baseline's E |
|---|---|---|---|
| pure-water-conductivity-closed | water at 25 C, a room without carbon dioxide | −0.07 | −0.01 |
| carbon-dioxide-in-water-20c | stirred under 10 % of the gas, brought to 1 atm | +0.39 | +0.13 |
| copper-sulfate-heat-of-hydration-two-dissolutions | Thomsen's two dissolutions | +0.35 (hydration +0.05, the anhydrous salt +0.49) | +6.69 |
| silver-100c-into-ice-calorimeter | 3.632 g of silver at 100 C into ice and its water | +0.01 | +0.40 |
| ammonium-chloride-solubility-25c | an excess stirred at 25 C | **+10.0** (30.84 against 28.34 mass %) | −0.16 |
| peroxide-iodide-oxygen-walton | 0.02317 M iodide, the peroxide left at 3 and 40 min | **+1.35** (0.0341 against 0.0309 per min) | +0.17 |
| weigert-copper-ammonia-normal-solution | Bjerrum's solution at 610 nm | **−2.89** (52.6 against 56.1) | −4.25 |
| ammonia-buffer-voltage-25c | gap: instrument, a silver-silver chloride electrode | | |
| hydrochloric-acid-concentration-cell-0.1-0.01 | gap: instrument, the same electrode | | |
| acetone-iodination-dilute-sulfuric-acid | gap: reaction, acetone's iodination | | |
| glauber-epsom-astrakanite-dilatometer | gap: species, astrakanite (and a dilatometer) | | |
| ammonia-water-chloroform-25c | gap: species, chloroform | | |

These count for nothing: a development case only tries the method (§6). The three not reproduced go to the sessions that
mend the engine with the validation cases' report (step 3), not from here. Year1 mends nothing in the engine.

## 3. Faults of the method found, and what was done

1. **A bench the lab cannot open was found only at the first run.** It named a bottle of 250 mL and a flask of 100 mL,
   which the glassware tables do not hold. `freeze` now opens the bench first, with nothing played.
2. **The scorer read only the vessels.** A spectrophotometer's absorbance, the reading of Weigert's case, was not among
   them. `converge_play` now reads it.
3. **The lab has no thermostat.** Several cases moved their own temperature:
   - ammonium chloride's dissolving cooled the water by 12 K, and it took the room seven hours to bring it back;
   - the peroxide's decomposition warmed its flask by 0.7 K (Walton's flask stood in a thermostat at 25.00 C);
   - a stirrer warms its water by some 0.05 to 0.13 K above the room in a few hours.

   The cases read where the water is back at the paper's temperature, and the peroxide's E holds the warming: at 54 kJ/mol,
   0.7 K is some 5 % of its 10 %. A validation case whose paper had a thermostat says so beside its E.
4. **A room holds at most 10 % carbon dioxide** (`co2_ppm`), so a gas at 1 atm cannot be set. The case is read at the
   room's 10.1 kPa and brought to 1 atm by Henry's law, the paper's own correction. It is named among the run's
   simplifications.
5. **Where to read was chosen after a first look at the run.** In development the trace was looked at before freezing:
   ammonium chloride's reading hour was chosen where the temperature came back to 25.0 C. In validation and test, where
   to read is written from the paper alone and frozen before any run (§4). The scorer cannot see a look, so this is a
   rule, not a lock.

## 4. The test set, encrypted

`docs/evaluation/sealed.tar.enc` (SHA-256 in `docs/EVALUATION.md` §7) holds the sealed folder's list, split,
exclusions, pool, topics, salt and the searchers' notes, encrypted with a key kept beside them on this Mac. Until the
environment `sealed-test` holds that key, the cases are on one Mac alone, though now also in the repository, encrypted.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The scorer, its formats and rules; ctest `evaluate_scorer` | done |
| 2 | The twelve development cases, frozen and scored; the faults of §3 | done |
| 3 | The sealed set encrypted; the user's set-up of `sealed-test` asked | done; set-up asked with the sign-off |
| 4 | Gate (the branch's, run 50937380826: ok, after `lab_kinds` named the kind by its reading), sign-off (inbox request 165) | done |
