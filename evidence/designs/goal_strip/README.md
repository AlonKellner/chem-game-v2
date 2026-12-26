# Stage 1513: the goal strip, two variants

The design: `docs/TDD_1513_GOAL_STRIP.md`. Drawn by `make_svg.py` (`python3 -I make_svg.py`), flat, at the screen's
own pixels (1920 x 1080), the top bar, booknotes and bench as laid out today (`native/game/src/ui_impl.hpp`).

- `variant_a.svg`: a strip along the top, 8 px under the top bar, centred (976 x 52 px for three goals).
- `variant_b.svg`: a stack in the top-left corner, at (12, 76) (320 x 168 px for three goals).

Each shows puzzle 57 (Everything back) on the screen: "the table salt, dry and alone" met (green, ticked), "the chalk,
alone" at half, "the rust, alone" open (nothing handed in). The band under the screen shows the same chip on two other
benches: puzzle 77's "at least 0.9 g of red copper" at 60 % (0.54 g handed in, pure; its bench is not secret, so a
proportional bar), and puzzle 52's "all of the chalk dissolved in one cup" (a secret bench: segments that count terms
met, "1 of 2", then met; never an amount).

The chip is one design for both: opaque 0x23272d, a 1 px edge 0x4a525c (Stage 1427's), the goal type's target sign,
the goal's words, an 8 px bar, its state ("open", "NN %" or "n of m", a tick and "met"). No glow; colour never alone.

## Comparing

| | A: along the top | B: top-left stack |
|---|---|---|
| Footprint (three goals) | 976 x 52 px | 320 x 168 px |
| Over the bench at 1x | no (the wall above it) | no (left of the bench, x < 400) |
| Zoomed in | covers a 976 px band of the room's top, where tall glass and its labels go | covers a 320 px corner |
| Panels | the details (and its tutorial card) and the notebook take its right; it re-centres and wraps into two rows (two a row with the notebook and details open) | only left panels move it (Supplies: to x 376; debug: to x 656); never meets the tutorial's card or the details |
| Long goal names | 36 characters a chip, as B; wider chips cost the whole row | the same; a longer chip costs only the corner |
| More goals | a row past the screen's middle third at four (1304 px) | four fit above Supplies' booknote; a fifth wraps to a second column |
| Read first | prominent, by the clock: "the objective" of many games | where a left-to-right reader starts; beside the booknotes |
| Moves while playing | often (every right panel opened) | seldom (left panels only) |

## Recommendation: B

The corner stack is a third of A's area, stays put while the details, the tutorial's card and the notebook open on the
right (all three are opened often in a puzzle; A moves with each, and SM1 wants as little moving as can be), keeps the
whole top of the room free for tall glass and the labels over it, and grows by rows without crossing the screen. A is
the stronger signal for a beginner, which is the need (57's and 76's players missed the goals): if the user finds B
too quiet, A is the fallback, with the same chip.

## Asked of the user (from the TDD's §10)

1. A or B.
2. Dark chips (Stage 1427's look) or the goal label's light blue arrow tag.
3. Whether dropping a vessel onto a chip hands it in.
4. Percent or grams on a bench that tells contents freely.
5. Only handed-in goals, or every game goal.
