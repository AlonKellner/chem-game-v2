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
| 622.2 | The rule in the game: the second colour by ratio, read exactly one change in 16 | |
| 622.3 | Its O-check and self-test | |
| 622.4 | Governed frames, turn about with main and with `LAB_SECOND_COLOUR=0` | |
| 622.5 | The user's look at fizz's bubbles seen close | |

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
