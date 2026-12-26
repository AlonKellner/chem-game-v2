# Stage 1593: a salt in damp air: a liquid is born at its own best composition

T-CORE-5, its second half's first part; the review's finding C-9.

## 1. What was wrong
Both solves let a liquid begin only pure: water condenses where the air is past 100 %. A soluble salt takes up water long before, from the
humidity over its saturated solution on (magnesium chloride's from 33 %, table salt's from 75 %). So calcium chloride dried nothing.

## 2. The law (GAME_SPEC §8, The solve's slope)
At rest every species that is there has a potential. A solution that is not there would stand if, at some composition m (moles to one of its liquid),

    sum_i m_i (g_i + ln a_i(m) - what its parts have where they are)  <  0.

- **Its solutes** at the least of it have the activity their parts' potentials ask: `ln m_i = pull_i - ln gamma_i(m)`.
- **A sum that nothing there holds** has no potential (over a dry salt: the charge; sodium apart from chloride). In the solution that sum must be
  nought, and its potential is the one that makes it so: the least of `sum_i m_i exp(y N_i)`, convex, so Newton finds the one there is.
- The two are found in turn, the activities at the last composition, halfway each time. Past the activities' range the same solutes are taken as
  strong as the range lets them be, and the sum above is still what judges.

No number is fitted and none names a salt. The liquid begins as a pure one's does (a quantum, or a thousandth of what is there), at that composition,
and the rounds give it its size.

## 3. Two faults this found
- **A trace that could not go.** Hydrogen chloride is a gas the reactions could make, but over dry table salt nothing could take its other half. It began
  as a trace, and halved for ever: no such cell came to rest, wet or dry. A sum of nought that only species of one sign could hold now holds none.
- **A solid was judged by a potential it did not have**: one that needs a sum nothing there holds cannot form alone, and is not asked.

## 4. Tests (`test_equilibrium_solve.cpp`), their limits set before the first run

| Test | Limit | Where the limit comes from |
|---|---|---|
| Ten salts' first humidity to take up water, 25 C, against Greenspan 1977 (J. Res. NBS 81A, 89), Table 1's equations | 2 points of humidity | his uncertainties, up to one (cobalt chloride 3.5), and our solubilities and activities |
| Air alone at 99 % makes no dew, nor does calcium carbonate there; at 105 % it does | exact | |
| The same cell begun dry and begun wet: one answer, below, just over and over its humidity, a little salt and much | 10 quanta; 1e-6 K | one state of most entropy |
| Stage 1589's: the corpus, P1, scaling | unchanged | |

## 5. Results
RESULTS

## 6. Left
- What holds past the activities' range (C-14): the strongest solutions (calcium chloride's at saturation, 7.4 mol/kg, is past it). A stage of its own: it
  changes the activities the game reads now, and needs each salt pair's own measured range.
- A gas and a solid that could only form together, through a sum neither can hold alone, are not looked for; P1 sees such a pair.
- Dry solids gaining or losing water without a liquid (C-15) are reactions at rates, not this.
