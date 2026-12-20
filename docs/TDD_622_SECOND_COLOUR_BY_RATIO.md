# Stage 622: a changed pixel's second colour by its first's change (T-REN-ZOOM-19)

Stage 610 found a fifth of fizz's frame seen close in a changed pixel's second colour: its fixed estimate read again with
its bubbly body's bubbles left out (Stage 233, GAME_SPEC §12.2), every band's light read twice (TDD 610 §3, §4). Held at
6x, governed: 9.5 ms with it, 7.6 without. The Inbox, on the user's behalf (2026-12-20, question 26): take the second
colour from the first by the pixel's own ratio, as its own stage. First measure the approximation's error over every
fizz mark on the CPU frames, and stop if its worst pixel is visible. Then an O-check with a self-test and its bound
named, the timing against `LAB_SECOND_COLOUR=0`, and the user's look at fizz's bubbles seen close, before and after.

| Phase | What | Status |
|---|---|---|
| 622.1 | The ratio's error, every fizz mark, CPU frames (`LAB_SECOND_RATIO`, a study's) | Done (§1): worst 0.43, none visible |
| 622.2 | The rule in the game: the second colour by ratio, its changes counted by how far its colour moved | Done (§2) |
| 622.3 | Its O-check and self-test (O51) | Done (§3) |
| 622.4 | Governed frames, turn about with every second colour read | Done (§4): held 6x 7.8 ms from 8.9 |
| 622.5 | The user's look at fizz's bubbles seen close | signed off by the user through the inbox (2026-12-20; inbox request 45: "Approved, proceed with your recommendation") |

## 1. The ratio's error

The rule: where a pixel's content changed, its beam was kept (its colour alone changed: `beam_held` after its first
read), its bubbly body is the one its last second colour was of, and its last fixed estimate is lit in every colour,
its second colour is its last one times the first colour's change, new over old in each colour (linear sRGB):
`none = none_was * now / was`. At most 15 changes after one read exactly (their count kept in `anim.w`'s fraction, in
sixty-fourths, which everything that reads it rounds away), then the exact one again.

`LAB_SECOND_RATIO=16 chem_tool study pass --limits --play census_close_fizz.json --step 8` (Stage 537's census play
of fizz, every eighth pixel; the limits' build, single precision as the GPU): where the rule takes a pixel, the exact
second colour is read as well and the two compared on the eye metric (GAME_SPEC §12.2: 8 visible, 1 an eighth of it),
as the pixel shows them with no bubbles in front of it (its estimate's history added; there the two colours lie
furthest apart: what it shows at any phase lies on the line between them).

| Mark | Exact | By ratio | Worst | Over 0.25 |
|---|---|---|---|---|
| person acting | 766 | 1,728 | 0.00 | 0 |
| person waiting | 18,746 | 65,473 | 0.43 | 3 |
| held fit | 1,320 | 4,902 | 0.00 | 0 |
| arrive 2.4x | 4,543 | 5,198 | 0.00 | 0 |
| settle 2.4x | 7,811 | 33,771 | 0.00 | 0 |
| held 2.4x | 15,570 | 15,608 | 0.00 | 0 |
| arrive 6x | 5,280 | 5,435 | 0.00 | 0 |
| settle 6x | 1,382 | 42,545 | 0.00 | 0 |
| held 6x | 5,806 | 49,188 | 0.00 | 0 |

(0.00: under 0.005.) No pixel is over 1, at any number of changes since an exact read (1 to 15). Seen close, 85 to
97 % of the second colours could go by ratio. A ratio taken where the beam was traced again (the view's own change,
not its colour's) is not that: without `beam_held` some 400 of the sampled pixels at 6x lay 8 to 154 apart (their last
second colour was of other rays). The rule keeps to kept beams.

## 2. The rule in the game

`step_pixel`'s second part (`native/game/shader/optics_pixel.glsl`): where the rule of §1 takes a pixel, its second
colour is not read (no band's light, no walk of its kept beams); `ratio_none` stands for it. A flame's second colour
(Stage 314, read without the flame) is read as before. `SECOND_RATIO_MOST` 16, `LAB_SECOND_RATIO=N` a study's (1: every
second colour read, the colour of main; the GPU's host writes it as `OPTICS_SECOND_RATIO_ASKED`, the CPU's limits
build reads it from the environment).

A change counts one, and one more for each hundredth its most changed colour moved by (in its log; `SECOND_RATIO_STEP`):
an exact read when the count would reach 16. Counting changes alone let a fast change go too far: a beaker whose blue
deepened 3 to 15 % a step (copper sulfate 4 to 18 mmol in 24 steps) went 14 changes by ratio with 673 of 8,720 second
colours over 1 from the exact, the worst 1.39. What a ratio misses is the bubbles' own light, which does not change as the
liquid's colour does; it grows with how far the colour has gone since its exact read. Counted by that, the same beaker
reads nearly every change exactly (168 by ratio, the worst 0.20), and fizz, whose colour moves less than a hundredth a
change, goes by ratio as in §1, count for count (every mark's the same, the worst 0.43).

## 3. O51

GAME_SPEC §18 O51 (`lab::check_O51`, `OpticsFrames::ratio`): with the exact colour read as well where a second colour is
taken by ratio (`ratio(1)`), none lies over 1 on the eye metric from it, as the pixel shows them with no bubbles in
front, and none is taken once its changes since an exact read count 16. The bound is an eighth of what is visible
(8), the same as a picture held to another (`make pass-ab PICTURE=1`). `test_bubble_texture.cpp` (Stage 622): a boiling
beaker of copper sulfate deepening 1 % a step for 24 steps of 6 frames, seen through its own bending liquid: 15,774 by
ratio, 2,178 read, the worst 0.16, at most 15. **Self-test:** a ratio a quarter too bright (`ratio(2)`) fires on every
one (the worst 113), and a count of 16 after an exact read fires. `chem_tool study pass --limits` with `LAB_RATIO_STUDY`
holds every mark of a play to it and says so.

## 4. A player's frames

Governed, three turns about, the census play of fizz cut to 20 s steps: the tree against `LAB_SECOND_RATIO=1` (every
second colour read, as on main), a mark's mean frame and the turns' range:

| Mark | Every second colour read | By ratio (the tree) | |
|---|---|---|---|
| held fit | 7.83 (5.49..7.85) | 6.70 (6.43..7.48) | overlap |
| arrive 2.4x | 10.25 (9.83..10.39) | 9.46 (9.32..9.79) | -0.79 ms, apart |
| settle 2.4x | 6.36 (6.27..6.43) | 5.40 (5.36..5.59) | -0.96 ms, apart |
| held 2.4x | 6.34 (6.23..6.35) | 5.73 (5.63..5.80) | -0.61 ms, apart |
| arrive 6x | 14.65 (14.45..14.97) | 13.92 (13.84..15.28) | overlap |
| settle 6x | 9.84 (9.68..9.87) | 8.54 (8.53..8.84) | -1.30 ms, apart |
| held 6x | 8.90 (8.87..8.92) | 7.82 (7.81..7.83) | -1.08 ms, apart |
| restart | 76.06 | 45.86 | -30 ms |

Significant at every close mark settled or held (over a tenth of the mean, a millisecond over 8.33). Held at 6x fizz is
under 8.33 ms; settling there 8.54, 0.2 over. No second colour at all (TDD 610 §4, `LAB_SECOND_COLOUR=0`, another
session of the machine) was 7.56 held and 8.08 settling: the ratio takes most of what there was to take.
