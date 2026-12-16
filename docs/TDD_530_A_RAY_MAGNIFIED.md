# TDD 530: a ray its vessel magnifies a million times (Stage 530)

GAME_SPEC §18 O9. Main's thorough runs (every sample) failed in the freezing point's ice bath: "the ray at (669.5, 499.5), 700
nm lands at (1357.638476, 200.425626), the truth's at (1357.588082, 200.480678)", found by Stage 521's run and the same on main
alone. The user, 2026-12-16: "start the ice bath fix". **In short:** the picture was right and the check was not; no pixel
changes, no record, no digest.

## 1. What was found

- **Since Stage 490 crushed ice is seen through.** A ray that came to the bath's ice ended in it; it goes on now, and some are
  guided round the bath's wall before they leave it (that one through 23 cm of it). With the bed said to be opaque as before
  (`lie[19]`), each of the rays below ends in it.
- **Such a ray is magnified.** Moved a millionth of a pixel of the screen, it lands 1.5 pixels from where it did. The two tracers
  are 0.05 of a pixel apart on the wall: the place of a ray 4e-8 of a pixel to one side, a twenty-fifth of what O9 allows.
- **O9 read its slope wrong.** It allows a millionth of a pixel of the screen "times how fast the landing moves there", and reads
  how fast between the pixel's two sides. There those rays go other ways or never land, the slope read 1, and what was left was
  a twenty-thousandth of the ray's length: 0.04 of a pixel.

Every ray of the bath, every other pixel, two places in each and three wavelengths (52,662 rays): six past O9's reach.

| The ray | Apart on the wall, px | Pixels of the wall a pixel of the screen, there | Apart on the screen, px |
|---|---|---|---|
| (669.5, 497.5), 700 nm | 0.098 | 7.1e6 | 1.4e-8 |
| (669.5, 499.5), 700 nm | 0.055 | 1.5e6 | 3.7e-8 |
| (673.0, 499.0), 550 nm | 0.343 | 1.3e7 | 2.6e-8 |
| (779.0, 499.0), 550 nm | 12.4 | 6.3e8 | 2.0e-8 |
| (679.5, 501.5), 700 nm | 0.108 | 1.3e7 | 8.4e-9 |
| (777.5, 501.5), 400 nm | 0.576 | 1.1e6 | 5.0e-7 |

A train samples sparsely and met none of them.

## 2. The rule

A ray past O9's reach is held by the truth's own: started a millionth of a pixel of the screen to each of four sides, and going
the same way through the same surfaces, the truth's ray must land as far off as the pass's did (`landing_moves`). The bound is the
one O9 states, read where the ray is. It is asked only of a ray past the old reach, so every other ray is held as it was; such a
ray still counts among the one in fifty that may be loose, and what it passes and its chord are held as before.

## 3. Tests

`test_next_body.cpp`, "a ray guided round the ice bath's glass and its crushed ice": every pixel of the bath whose middle's red
ray is magnified 500,000 times and more (15) is held (O9); and O9 fires at every one of them on a tracer whose rays start a
hundred-thousandth of a pixel off, where that ray still goes the truth's way (it lands 8 to 11 times past what the rule allows). In
more than half it goes another way, by a surface met or missed at its edge: O9 counts those, as it did, and compares none of their
landings. It reads every pixel at every sampling, so a train holds it. "next body: the freezing point's ice bath" at every sample.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 1 | The cause: the ray, the two tracers and the slope | done |
| 2 | The rule, its test | done |
| 3 | Every sample on the runners: `next_body.7.0` to `.2`, which failed on main, pass (2026-12-16) | done |
| 4 | The sign-off | signed off (2026-12-16) |
