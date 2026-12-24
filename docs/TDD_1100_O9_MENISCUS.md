# TDD 1100: O9 at a liquid surface's edge, and Stage 530's rule for a ray's chords (Stage 1100)

O9 (GAME_SPEC §18): the pass's rays are the truth's. On main, 287 of 25,662 rays of the freezing point's ice bath went
another way than the truth's (under the 1% allowed), at grazing turns at a liquid surface's edge (its meniscus).

| Phase | What | Done |
|---|---|---|
| 1 | The pass's tracer leaves the surface's edge from its own side of the edge's bracket (`optics_pixel.glsl`) | yes |
| 2 | The edge's next search starts past the solver's own error (no shift of where it is met) | yes |
| 3 | O9 over the ice bath once, on four threads (`check_O9`'s rows on `in_pieces`), not again in each of three parts | yes |
| 4 | Stage 530's rule for a ray's passing and chords (the user's q1062) | yes |
| 5 | Sign-off | |

## The one ray left, and the user's rule

With the routes now the truth's, one ray was judged where before it had gone another way and was counted astray:
(917, 699) at 550 nm lands at (179.55, 686.93) against the truth's (174.68, 670.26), with a chord of 23.7713 cm against
23.8051 cm, the same on main. That is 1.42e-3 against THROWN's 1e-3. It is magnified past any tracer: the truth's own
ray, started 1e-6 px aside, moves its chord by up to 0.23 cm and its landing by up to 100 px, and started 0.25 px aside
it lands 200,000 px away.

The need was seen on this one ray, after its numbers had been looked at. The bound is Stage 530's (its landing's), not
one chosen for this ray. Asked as inbox q1062; the user, 2026-12-24 ~09:55: "Recommendation approved" (a): "Stage 530's
rule extended to the chord and the pass, excused only within what the truth's own ray moves at +-1e-6 px; excused rays
counted and printed for each scene; self-tests as proposed."

Watch's three conditions, as built:

1. **The bound is 530's.** `ray_moves` (optics_reference.cpp): how far the truth's ray, started 1e-6 px to each of four
   sides and going its own way, passes otherwise and meets each body along another chord. A ray thrown past THROWN is
   excused only where each body's passing and chord are no further off than that.
2. **Counted and said.** `check_O9(..., int64_t *excused)` counts the rays excused by either rule (landing, or passing
   and chords). The ice bath's case says it: 5 rays of the bath's sample on this branch. Main had no count; there the
   one ray went another way and was among the 287 astray.
3. **Self-tests** (test_next_body.cpp, "a ray's passing and chords magnified past any tracer..."): the pixel at
   (917, 699) holds, 2 of its 6 rays excused; with every chord a centimetre longer there, O9 fires; with every chord
   longer by two thousandths of itself (of a centimetre, where shorter) over ordinary rays of the bath, O9 fires at the
   thousandth as before.

No limit is widened: PLACE, FAR, PASS, CHORD, THROWN and LOOSE are as they were.

## Time

`next_body.8` timed out at 900 s on main beside other cases (550 s alone): each of its three parts ran O9 over every ray
before its own share of pixels. O9 is now its own case (`// ctest: threads 4`), its rows dealt to the reference's
threads and joined in order: the same rays, the same counts, the same first failure.

## The shader's budget

`tools/shader_budget.json` raised by what phase 1 adds to `optics_pixel.glsl`: `edge_settle` (a thread's global, read
where a ray leaves the edge: `thread_globals` 72 to 74, as counted), 10 lines of code (10,416 to 10,426), and the
writing out of `step_pixel`, `relay_step` and `corner_step` by 90, 15 and 15.
