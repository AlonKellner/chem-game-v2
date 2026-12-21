# TDD 653: a wall's profile for less (Stage 653)

Stage 591 made a vessel's wall three cells and a profile and cost 26 % more instructions a step than main on the demo
(docs/TDD_591_WALL_PROFILES.md §10.8). At its sign-off the inbox, on the user's behalf (2026-12-21, inbox request 83),
asked for the two savings 591 had named, each measured on `make demo-bench`, the records it moves judged by their
readings, one ask: WP3's bounds found in closed form, and two Simpson parts to a decay length. The first is this
stage's; the second was built and measured and waits (§2, inbox request 106): with it a flicker of 591's junctions
crossed Stage 411's limit.

**Status: built** (records: §3).

| Phase | What | Status |
|---|---|---|
| 653.1 | WP3's bounds in closed form: each piece's ends and its one turn (lab, `wall_profile.cpp`) | Done (§1) |
| 653.2 | Two Simpson parts to a decay length, not four (lab, `Profile::quad`) | Measured, held back (§2) |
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

## 2. Two Simpson parts to a decay length: measured, held back

`Profile::quad` reads a bounded profile's means, pulls and shares by Simpson's rule over each piece's stretch, eight
parts, or four to each decay length where the stretch is longer (591 §10.12: the burner-warmed flask's 14 cm piece, its
decay length 9 mm, found no shares at eight). Two parts to a decay length hold that flask too (its means to 1e-9) and
every WP1 and WP3 test, and save 0.29 M instructions a step (§4). They were built (a97bdba96) and taken out again:

- **Stage 411's test failed on the branch's gate** (`lab_tests.walls.14`: a warm tube cooling in ice water, and the
  same in a room a billionth of a kelvin warmer, part by 7.75e-6 K, its limit 1e-6).
- **The cause is 591's, on main today.** The junction between a wall's floor and its wet wall is the steady profile's
  heat through it over the steady means' difference (`lab_vessels.cpp`, `junction`). As the tube's floor comes within
  0.1 K of its wet wall's steady mean while heat still runs between them, the conductance climbs (0.07 to 0.23 W/K
  over 4 s), the difference changes sign, and it falls to 0.03: the floor goes 12.35, 13.22, 11.84, 12.38, 10.61, 12.03,
  11.42, 9.73 C over steps 53 to 61, a flicker step to step. With four parts the same flicker comes and the two labs
  part by 2.6e-8 K; two parts' slightly other means make the flicker's jumps grow the billionth past the limit.
- **Decided** (the inbox on the user's behalf, request 106: "a cost stage stays a cost stage"): this stage lands the
  closed form alone; the junction made continuous where the two means meet is the next stage, a fix-forward of 591,
  with a test that a cooling tube's floor never jumps and Stage 411's limit as it is; the two parts come back after it,
  once they hold.

## 3. Records

Every record and session made again (`make records`, `make sessions`) on main merged (14576b6b5). None moved a reading
beyond its resolution: the closed form decides only whether a profile is bounded, and where 591's 162 heights and the
exact range agree the profile is the same bits. Three records' digests moved, their readings within a hair of their
resolutions: emulsion (24 readings, the most by 1.1e-10 of one), extraction (73, the most by 4.8e-8: funnel 2's
temperature), soap (its digests alone). The sessions as main's. Nothing listed for the user.

(With two parts as well, §2, ammine's ice bath melted 0.034 g more, 3.37 of its resolution, and the pressure session's
burst bottle read 104.28 C, was 104.59, 3.07 of its: both the two parts', gone with them.)

## 4. What it costs

`make demo-bench` (the demo's session, 7192 steps, this machine):

| | instructions a step |
| --- | --- |
| main (869e73f64, without 591; 7243 steps) | 5.40 M |
| Stage 591 (668122ed0) | 6.94 M (+28.6 % over main) |
| **this stage: WP3's bounds in closed form** (main merged) | **6.54 M (+21.2 %)** |
| and two parts to a decay length (§2, held back) | 6.26 M (+16.0 %) |

The closed form saves 0.40 M a step (591 estimated most of its 0.54 M); two parts would save 0.29 M more. Main's tip
was built in a scratch tree of its own; its 51 steps more are the demo as main steps it without 591's walls.

## 5. Open

- **The junction's fix-forward** (next, the inbox's order, request 106): the floor's and the wet wall's junction (and
  the wet's and the dry's, the same rule) continuous where the two steady means meet, with no special case; a test, or
  a §18 invariant on a wall's cells with its self-test, that a cooling tube's floor never jumps; Stage 411's limit kept.
- **Two Simpson parts to a decay length** (§2), back after it once Stage 411's test holds with them: 0.29 M a step.
- What is left over main is 591's model: the profile's solve, its knots, and where a profile is bounded its means by
  Simpson's rule.
