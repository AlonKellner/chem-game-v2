# Stage 1517: a secret bench's goal slot tells no live value it keeps

**Found by:** Screen, designing Stage 1513 (the goal strip, `docs/TDD_1513_GOAL_STRIP.md` §5), 2026-12-25; built by Puzzle.

## The leak

Storage's slot paints, under each term of its goal, the live value of what is handed in ("now 0.0198 mol"). It was
withheld only where the open file's limits set `card_values: false` (Stage 214), not where the bench is secret
(Stage 1170, R-LESSON-2). Puzzle 52 (`sharp_or_deep.json`, `secret: true`): hand in a cup and its slot told the calcium
it holds, which of the two acids took the chalk: the answer.

## The change

`ui_paint.cpp` `paint_slots`: a term's "now" line is drawn only when `!(view.secret && view.limits.hides(held, class))`,
where `secret_class(quantity)` maps a goal term to §13.10's class:

| term reads | class |
|---|---|
| `colour`, `labelled`, `celsius`, `tap`, `valve`, `holder`, `hand_n`, `tubes` | none: told (the eye, the thermometer, the apparatus) |
| `ph` | ph |
| `kpa`, `pressure` | pressure |
| `conductivity`, `us_cm` | conductivity |
| `reads_g`, `mass` | mass (told by default since Stage 1424) |
| measure `mL`, or a quantity ending `_ml` | volume |
| anything else (a species, an ion, `absorbance`, `flame_umol`, `suspended`) | contents: the strict side |

The slot's words, its terms and "met / not met" stay: they are the goal's own, not a reading. A solved bench
(`secret` false) tells all again. Stage 1513's strip takes the same function for its bars.

## Tests (`test_goals.cpp`, failing first)

- 52's cup carried by hand (Pupil, a person's drag) to slot 1: "not met" drawn, no "now" line.
- The self-test: the same bench with its `limits` taken off draws the "now" line, so the check sees one when it is there.

## Records

None move: a value not painted on a secret bench; no lab state.
