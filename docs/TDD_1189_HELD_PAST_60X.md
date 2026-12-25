# TDD 1189: held past 60x

The user tried q1104's samples ("they're all good") and chose as recommended: **B**, a vessel's events at the lab's
rate up to 60x and held as at 60x beyond, with **A's slow motion**, each sound as it is, only rarer (the inbox,
2026-12-24). Stage 1182 built the part A, B and D share and held past 60x as B while the user listened; this stage
holds the choice at a person's pace and says it in the spec. The code is 1182's: `events_x = min(clock_speed,
events_speed_most)` scales only how often a vessel's events come, never a ring's pitch or decay.

## Tests (`test_sound.cpp`, the screen played from 1x by the clock's keys)

- Past 60x: a fizzing beaker's power over its gas's rate (power as the rate of incoherent rings) at 100x (`]]`) is six
  times 10x's, and at 1000x (`]]]`) the same as 100x's, within 35 %.
- Slow motion: at 1/10x (`[`) its power at its bubbles' Minnaert pitch (a band-pass of quality 2 about it, over its
  gas's rate) is a tenth of 1x's, within 35 %, and at a tenth of that pitch, where a recording played slow would put
  them, it is under half of 1x's (a tape would make it some ten times).

## Measured

| | expected | measured |
|---|---|---|
| 100x over 10x | 6 | 7.00 |
| 1000x over 100x | 1 | 1.31 (the fizz falling fast at 1000x, its rates gliding 0.1 s behind the lab's) |
| 1/10x at the bubbles' pitch, over 1x | 0.1 | 0.094 |
| 1/10x at a tenth of their pitch, over 1x | < 0.5 | 0.091 |

The mixer's draws are seeded and the lab's steps portable, so each test plays the same every time.
