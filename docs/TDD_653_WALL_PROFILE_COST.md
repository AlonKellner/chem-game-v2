# TDD 653: a wall's profile for less (Stage 653)

Stage 591 made a vessel's wall three cells and a profile and cost 26 % more instructions a step than main on the demo
(docs/TDD_591_WALL_PROFILES.md §10.8). At its sign-off the inbox, on the user's behalf (2026-12-21, inbox request 83),
asked for the two savings 591 had named, each measured on `make demo-bench`, the records it moves judged by their
readings, one ask: WP3's bounds found in closed form, and two Simpson parts to a decay length.

**Status: built** (records: §3).

| Phase | What | Status |
|---|---|---|
| 653.1 | WP3's bounds in closed form: each piece's ends and its one turn (lab, `wall_profile.cpp`) | Done (§1) |
| 653.2 | Two Simpson parts to a decay length, not four (lab, `Profile::quad`) | Done (§2) |
| 653.3 | Records, cost | §3, §4 |

## 1. WP3's bounds in closed form

591 decided whether a profile leaves its bounds (the lowest and highest of what its glass touches and holds) by reading
the cells' own profile at 65 heights over each cell and at each of its 32 knots: 162 reads of every profile made, each
a piece found and two exponentials. The profile is a closed form by pieces, and each piece turns once at most:

- a piece that exchanges (its decay length m L of one or more) is two decaying waves, `far + a e^-mx + b e^-m(L-x)`:
  its slope is nought where the two fall alike, `e^2mx = (a/b) e^mL`, there only where a and b have one sign;
- a short one is `far + theta0 cosh mx - F0/K sinh(mx)/m`: nought where `tanh mx = F0 / (K theta0 m)`, where that is
  under one;
- one that exchanges nothing is a parabola by its source (`x = -(F0/K) / src`), or a line.

Its lowest and highest are then its ends and that turn, exact (`walls::extremes`, `Profile::fitted_range`): where the
162 heights could miss a dip between two of them, this cannot. A profile within its bounds is the cells' own, bit for
bit, as before. A piece with a source and an exchange together is made by nothing (a source is given only where a piece
exchanges nothing, `sourced`); should one be, it is read at 63 heights as before. Held by a test against 20 000 heights
of seven walls (a crucible over a burner, the same mild, a beaker half in hot water, one cooling from a cold floor, a
foam cup, the burner-warmed flask's long piece, a short stretch turning inside it): none past the closed form's, each
within a micro-kelvin of it.

## 2. Two Simpson parts to a decay length

`Profile::quad` reads a bounded profile's means, pulls and shares by Simpson's rule over each piece's stretch, eight
parts, or four to each decay length where the stretch is longer (591 §10.12: the burner-warmed flask's 14 cm piece, its
decay length 9 mm, found no shares at eight). Two parts to a decay length hold that flask too (its test passes, its
means to 1e-9) and every WP1 and WP3 test; 591 measured them and kept four only because its records were made with four.

## 3. Records

Every record and session made again against 591's (`make records`, `make sessions`). Two moved beyond their
instruments' resolution, listed for the user (`make approvals`, Stage 597: land first, approve after):

| record | reading | 591 | 653 | resolutions |
| --- | --- | --- | --- | --- |
| ammine | its ice bath's water from step 23 (its ice the same, down) | 160.5287 g | 160.5625 g | 3.37 |
| session pressure | the burst bottle 112 s after it burst | 104.589 C | 104.281 C | 3.07 |
| | its nitrogen, steam | 0.2095, 0.2151 g | 0.1992, 0.2238 g | 1.03, 0.87 |

Both are where 591's own largest moves were (its ice baths, the burst bottle's dew evaporating into its own gas), each
a reading that follows a wall's profile over many steps. Which of the two changes moves them is not isolated: a bounded
profile's means read by fewer parts, or a profile now bounded where a dip lay between two of 591's heights.
The rest within their resolution: the demo's session 959 readings, the most by 0.74 of one.

## 4. What it costs

`make demo-bench` (the demo's session, 7192 steps, this machine; 591's tip 668122ed0 built in this tree):

| | instructions a step |
| --- | --- |
| main (869e73f64, without 591; 7243 steps) | 5.40 M |
| Stage 591 (668122ed0) | 6.94 M (+28.6 % over main) |
| WP3's bounds in closed form | 6.55 M (+21.4 %) |
| and two parts to a decay length | 6.26 M (+16.0 %) |

Each change measured alone, on the one before it: the closed form saves 0.39 M (591 estimated most of its 0.54 M),
two parts 0.29 M (591 measured 0.24 M). Main's tip was built in a scratch tree of its own; its 51 steps more are the
demo as main steps it without 591's walls.

## 5. Open

- What is left over main is 591's model: the profile's solve, its knots, and where a profile is bounded its means by
  Simpson's rule.
