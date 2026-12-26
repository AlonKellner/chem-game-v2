# TDD 1536: puzzle 73, more than it can eat, by three measured goals

**Spec:** `docs/roadmap/PUZZLE_WALKTHROUGHS.md` 73 (iteration 4; the user's round 3: "three numbers that can be read and checked").

## What changes

- `data/puzzles/blue_no_acid.json`: the bench as Stage 1320 built it; its one goal becomes three, each judged on the flask where it
  stands (Stage 1169): at least 9.5 mmol of copper dissolved; pH 3.5 or above; at least 30 mL of liquid with at most 0.001 mL of
  solid (6 mg of the black) and at most 0.1 mmol of sodium ("add nothing else"). Set before the run.
- `data/puzzles.json`: 73's summary is the walk-through's "Asked"; its hints and explanation name the pH and the soda's new salt.
- `data/sources.json`: the bench's design row gives the goals and their reasons.
- No lab or screen code: `solid_ml`, `liquid_ml`, `ph` and a species' `mol` are goal quantities already.

## Runs (`native/tests/game/test_puzzles_1536.cpp`)

| Way | Copper (mmol) | pH | Solid (mL) | Sodium (mmol) | Goals |
|---|---|---|---|---|---|
| All 2 g, hot, filtered | 9.95 | 3.68 | 0 | 0 | all three met |
| Just enough, 0.8 g | 8.15 | 1.97 | 0 | 0 | copper and pH not met |
| 0.8 g, then all the soda (10 mmol) | 4.99 | 4.88 | 0 | 10.0 | copper and "nothing added" not met |
| 0.8 g, then soda by 0.5 mL to pH 3.5 and a little over | 8.48 | 3.97 | 0 | 3.0 | copper and "nothing added" not met |
| All 2 g, unfiltered | 9.96 | 3.90 | 0.19 | 0 | "no solid" not met |

The careful-soda way fails on copper too (8.48 mmol: soda has taken the acid's place, and brochantite and flakes have carried some copper
out), so the sodium term is not what stops it; it names the lesson, "add nothing else", and costs nothing. Kept.

Stage 1320's case for 73 still holds on the new goals.

No record moves: a puzzle's bench is not digested.
