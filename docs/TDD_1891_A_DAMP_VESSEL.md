# Stage 1891: a damp vessel's mouth

**PARKED (the Judge, 2027-01-02, question 2379).** Not asked, no run of its own. The next of Chem's stages that has every experiment
played anyway takes it along, asked there as a part of its own, its moved readings listed. Its row: until 2027-02-01.

`reported:1798129923`: copper_cycle's emptied beaker, damp with 0.6 ug of salty water, read 55.0 C where it had read 44.4.

## 1. What is there now

In the record of 2027-01-02 the beaker is dry at those steps (15 to 17) and reads 60.18 C. The record's history has it at 44.28 C until the
records of Stage 773, 62.46 C from them. Why it changed there was not looked for. It is not this rule: a dry beaker is not under it.

## 2. The rule

A vessel that holds a liquid keeps to diffusion (Stage 111, the user's choice of 2026-12-01), all but under a millionth of its vapour
(Stage 548). A trace that an acid or a salt keeps wet never falls under that.

The beaker set out as the lesson empties it, 80 g of glass at 82.8 C, 0.1027 g of steam in it, with none or with 10 nmol of sulfuric acid and 0.6 ug of water:

| after | dry | damp, main | damp, this |
|---|---|---|---|
| 60 s | 67.39 C | 67.41 | 67.41 |
| 150 s | 51.78 | 52.30 | 51.81 |
| 300 s | 37.81 | 38.31 | 37.85 |
| 600 s | 26.70 | 26.88 | 26.72 |

Without the steam there is no difference to see (38.37 and 38.36 C after 300 s from 70 C, on main): it is the steam, kept in, that gives the glass its heat as it condenses.

## 3. The mend

How far a vessel keeps to diffusion is the share of its floor its liquid covers, by the law its walls are heated by (`film_covers`, Stages 160 and
548): all of it from a micron deep. Stage 548's constant goes. A pool counts as before, and so does a beaker's last tenth of a gram, some 30 um deep.

## 4. What it costs

copper_cycle played alone: it completes, 2 s later. Its readings move by 13.9 of their resolution at most: the dish as it dries in the oven, 78.46 to
77.06 C; the water of the flask and the funnel, by 0.06 g at most. No other experiment was played.

## 5. Left

GAME_SPEC's clause (§7, "A vessel's mouth"), ARCHITECTURE and the CHANGELOG are written when it is taken along. `test_damp_vessel_1891.cpp` fails on main's rule.
