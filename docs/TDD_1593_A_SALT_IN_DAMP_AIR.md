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

## 3. Three faults this found
- **A trace that could not go.** Hydrogen chloride is a gas the reactions could make, but over dry table salt nothing could take its other half. It began
  as a trace, and halved for ever: no such cell came to rest, wet or dry. A sum of nought that only species of one sign could hold now holds none.
- **A solid was judged by a potential it did not have**: one that needs a sum nothing there holds cannot form alone, and is not asked.

- **A trace that grew without bound** (Stage 1589's rule for a species' change in a round): a seed of 1e-21 mol of hydrogen chloride asked to be 1e-15
  was made twelve moles, and the cell 3,200 K. A trace now comes to a ten-thousandth of what is there in a round, and to twice that at most.

## 4. Tests (`test_equilibrium_solve.cpp`), their limits set before the first run

| Test | Limit | Where the limit comes from |
|---|---|---|
| Ten salts' first humidity to take up water, 25 C, against Greenspan 1977 (J. Res. NBS 81A, 89), Table 1's equations | 2 points of humidity | his uncertainties, up to one (cobalt chloride 3.5), and our solubilities and activities |
| Air alone at 99 % makes no dew, nor does calcium carbonate there; at 105 % it does | exact | |
| Each threshold against the humidity over the model's own saturated solution, begun wet | 0.1 point | set before its first run; it judges the birth apart from the data |
| The same cell begun dry and begun wet: one answer, below, just over and over its humidity, a little salt and much | 10 quanta; 1e-6 K | one state of most entropy |
| Stage 1589's: the corpus, P1, scaling | unchanged | |

## 5. Results
Humidity in %, 25 C. The birth is exact: every threshold is its own saturated solution's within 0.006 points. What is left is the data's.

| Salt | Wet from | Its own solution's | Its molality | Greenspan 1977 | Off |
|---|---|---|---|---|---|
| MgCl2.6H2O | 29.43 | 29.43 | 6.12 | 32.79 | **-3.36** |
| CoCl2.6H2O | 64.76 | 64.76 | 4.08 | 64.92 | -0.16 |
| KI | 70.70 | 70.70 | 8.86 | 68.87 | +1.83 |
| SrCl2.6H2O | 68.31 | 68.30 | 3.75 | 70.86 | **-2.55** |
| NaNO3 | 75.00 | 75.00 | 10.78 | 74.25 | +0.75 |
| NaCl | 75.32 | 75.32 | 6.13 | 75.29 | +0.03 |
| NH4Cl | 74.56 | 74.56 | 8.34 | 78.57 | **-4.01** |
| KCl | 83.63 | 83.63 | 4.99 | 84.35 | -0.72 |
| KNO3 | 92.69 | 92.68 | 3.75 | 93.59 | -0.90 |
| K2SO4 | 97.53 | 97.52 | 0.69 | 97.30 | +0.23 |

**Three of the ten do not meet the limit of 2 points.** It is not widened: seven are held to it, and the three are listed in the test with the size of
their miss, no worse than it is, and the list fails once one of them comes within the limit. Their solutions are too strong and so too dry, which
`docs/DATA_SOURCES.md` had on record: ammonium chloride dissolves to 8.34 mol/kg against 7.39 measured, past its activity law's 6; the magnesium and
strontium salts' solubilities are fits over 0 to 80 and 61 C, up to 13 % off. The range's continuation (C-14) and those salts' data are where they are
mended.

The user approved the three as known wrongs on 2026-12-26 (via the Inbox, q1704): `saturated_salts_too_strong` in `native/tests/known_wrongs.json`,
Chem's, ending at C-14.

The test was changed after its first runs in that way, and one reaction's name in it was corrected (potassium nitrate's). Stage 1589's tests pass
unchanged: 1,373, 131 and 30 cells, none without an answer; P1 on 1,534; scaling on 1,502.

Puzzle 40's film of hydrochloric acid (2.5 mmol of water at 5.9 mol/kg, 302 K), which the settling's solve gives up on when it is run alone (21
rounds), has an answer here in 3 rounds, a test of its own.

## 6. Left
- What holds past the activities' range (C-14): the strongest solutions (calcium chloride's at saturation, 7.4 mol/kg, is past it). A stage of its own: it
  changes the activities the game reads now, and needs each salt pair's own measured range.
- A gas and a solid that could only form together, through a sum neither can hold alone, are not looked for; P1 sees such a pair.
- Dry solids gaining or losing water without a liquid (C-15) are reactions at rates, not this.
