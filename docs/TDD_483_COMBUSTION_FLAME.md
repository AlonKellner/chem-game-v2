# TDD 483: combustion's pace, the spirit lamp's flame

GAME_SPEC §3, the guide; R-CORE-1 (pace). After Stage 479, the slowest experiment by its steps: combustion, 27,789
steps at 100x, every sample of its burning 2,400 steps of 1/240 s (the guide's least).

## 1. What holds the flame

`CHEM_GUIDE_TRACE=1 chem_tool pace combustion -v`: from "Light it" to "Cap it", every step held by the lamp's own
cell (cell 2, the flame's gas) by its hidden heat (note −2), its share 1.27 to 1.29 at 1/240 s throughout.

The flame's gas holds 0.028 J/K at 1,316 K. `ethanol_combustion`, rated, puts 0.344 J into it a step of 1/240 s
(82 W); the heat solve conducts 0.293 J out. The hidden heat's limit is its largest floor, a hundredth of the
difference that drives its heat (954 K: 9.5 K): 0.344 / 0.028 = 12.3 K against 9.5 K, 1.29. The combustion's heat
grows with the step, and so does the share: no step the lab allows meets it.

`data/converge/combustion.json` (new): the lamp under the flask of water, lit, read at 30, 90 and 210 s, guided
against 1/120 s: the guided run takes 50,397 steps to the reference's 25,200, and reads within 0.182 of a resolution
(the flask's water 28.027 C against 28.008).

## 2. What was tried

- **Stage 471's bound on the hidden note** (noted only where it would be met at the least): the steps barely fell
  (49,297), and the flask's water read 27.728 C, 2.81 resolutions off. With the note off, the flame's temperature
  (note −1, cell 2) and the wick's (cell 3) held every step instead, and the trace showed why: a relaxation
  oscillation. Each step the guide grows (0.0054 s) kicks the flame's temperature by twenty times its limit (10 K),
  which then decays by about a third a step, back at the least. The note is not futile here: it keeps a stiff
  flame stable.

## 3. The cause

The flame is a cell of 0.028 J/K whose rated combustion (its rate from the state as the step began) and its heat
(the step's implicit solve) are split: its own time against its links is 0.38 s, and its combustion's rate turns
with its temperature and with the wick's vapour faster than that. A step past the least is outside the split's
stability, not outside what the heat solve resolves.

## 4. Open: what would hold it

- **The flame solved with its heat**: the combustion's heat as a source in the heat solve, its rate's dependence on
  the cell's temperature linearised into the solve's matrix (a source term and its slope, as the conductances are),
  so the flame's temperature and its burning settle together over a step of any length. A kernel change (§5 the
  heat solve, §7 rated reactions): every flame (the spirit lamp's, the Bunsen's if it burns by a reaction), its
  converge case the judge.
- **The guide's floor for the flame alone**: none: the guide's least is what it already holds.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The flame traced: the hidden note at 1.29 at the least, the converge case | done |
| P2 | Stage 471's bound tried: a relaxation oscillation, 2.81 resolutions off | done (rejected) |
| P3 | The user's choice of the remedy | waiting |
