# SM1: the 25 rows of `smooth-split/sep.txt` (alum's, the 26th, skipped), their causes and owners (diagnosis, 2026-12-24)

This note is diagnosis only: nothing here is fixed, and no row is recorded. The rows come from
`~/Library/Caches/chem-game-v2/smooth-split/sep.txt`, walked on origin/main e4f1e74e93.

## How the causes were found

- **Every row reproduced.** All 25 rows came back exactly on origin/main e4f1e74e93, walked on the runners in run
  `run/stage-sm1-sep/0f76f1e4a`. The walk is deterministic.
- **Pictures.** A second walk ran in text mode with `--shots --pictures 40` (GitHub run 51528622307). It gave the
  truth's before and after picture of each found frame.
- **When the rows appeared.** `tools/smooth_blame.py` (run 51504903909) gives the same good commit for all 25
  rows: c699e243c3, the 12-23 02:40 walk. The rows were present by the 08:40 walk, bc1bd1ebc0. Alum is the exception:
  its good commit is 0931013f87.
- **Walks either side of Stage 679.** Two walks narrowed it down:
  - before Stage 679: 2db758b72c, run 51530952768;
  - at Stage 679: fc16fbfbd3, run 51530957432.

  Stage 679, "the lab across the screen", landed in that window. Its `default_view` fits what is placed in a room that
  is all of the screen, so the opening view's scale is larger. The walk before it has none of the new rows. The walk
  at it has the rotor rows, the filtration beaker and crucible rows, and the yield flask row.
- **What Stage 679 did.** It made no change of its own at once. It made changes that were already at once, but under
  the measure's tolerance, large enough to be seen. It never made `bench/smooth` again either. Each cause below is a
  change that is at once in its own right; Stage 679 is only what showed it.

Skipped, as told: alum's step 16 crucible row. Wall has it in Stage 1049 (Stage 591's wall knots).

## Cause 1: a tube on a rotor's way snaps its axis to whole layout pixels (12 rows)

**Rows (12):**
- spin_law step 6 a, step 9 b, step 12 c (by 131.1, 11 tiles).
- spin_law balance at steps 6, 9 and 12 (by 61.8).
- emulsion step 12 tube_a (43.2) and step 13 balance (28.4).
- soap step 10 balance (28.4).
- settle_or_spin step 4 balance (23.5).
- isopycnic step 2 tube_b (17.9).
- ethanol_rises step 2 tube_b (16.6).

In emulsion, isopycnic and ethanol_rises the row is filed under the step after the load. This is because the balance,
or tube_b, was loaded at the end of the step before.

**What jumps.** As a tube is carried to a rotor's mouth and lowered into its bucket, or lifted back out, it moves
sideways by 1 to 3 screen pixels within a single 31.8 ns frame. The lab's clock stands still while this happens; the
screen's clock drives the hand. The jumps repeat for HAND_S, which shows as 18 frames alike at 120 Hz. In the pictures,
the tube's outline is moved bodily from one frame to the next. Nothing about it is redrawn.

**The code.**
- `native/game/src/optics_scene.cpp:1772` puts a glassware body's axis on a whole pixel of the layout, unless the body
  is `on_its_way` (Stage 547).
- Three tubes are never marked `on_its_way`, all in `native/game/src/ui_compose.cpp`:
  - a tube going to the rotor, at line 2369, `add(i, rotor_at, rotor_hand)`;
  - a tube rising out of a rotor, at line 2414, `add(i, at, false)`;
  - a tube in a holder going to the rotor, at line 2328. Here `as_holder` sets `on_its_way` only for `holder_hand ||
    apart`.
- Compare the ordinary landing at lines 2397-2402, which sets `on_its_way` and `axis_off`.
- At line 3936, `room.pixel = vw.scale * s`. With the larger view of Stage 679, one layout pixel is more than one
  screen pixel, and the walk's measure tolerates only one.

**Brought by.** Stage 644, the rotor's way (commits 79a35666d5 and 59753bdb2c). Stage 679's view is what showed it.
Before Stage 679, spin_law matched its record (a by 9.8, balance 40.8), and soap and isopycnic had no rows.

**Owner.** Sep. Stage 644 is a T-SEP stage.

**Proposed fix.** Give the rotor's way Stage 547's landing rule.
- Mark the body `on_its_way` throughout, both into the rotor and out of it.
- `axis_off(t) = (1 - e(t)) * d_from + e(t) * d_to`, where:
  - `d_from` and `d_to` are each end's whole-pixel offset, `round(mid) - mid`;
  - `e` is the smoothstep of the way's own clock: `t / HAND_S` to the mouth, then `(t - HAND_S) / INTO_S` into the
    bucket, and the reverse coming out.
- The axis is then where the hand puts it, and it lands on a whole pixel only at rest.

## Cause 2: the residue left in a beaker held over a funnel vanishes at once (separate, 1 row)

**Row (1):** separate step 7 mix (85.8, 6 tiles, 7 frames), at screen 39.95 s.

**What jumps.** A beaker is held over the funnel. A dark residue on its floor goes in one lab tick of 0.5 ns. The row is
the same jump as the recorded step-7 "funnel" row (95.7, 5 tiles), and only its name is new:
- before Stage 679, it was named "funnel" at (864, 384);
- at Stage 679, it was still "funnel" (90.1) at (1056, 448);
- on main, it is "mix" (85.8).

A later stage in the c699..bc1b window changed which body owns the tile, so the record no longer matches.

**The code.** `note_flows` in `native/game/src/ui_compose.cpp`, about lines 178-300. Stage 720's heaped tip is eased
only while `heap_seen` (`dt / clock_speed() < TIP_S`). Stage 764's solids leave by `seen_ml`. A giver's residue that
leaves in a single tick falls outside both.

**Brought by.** Stage 691's fix-forward (inbox question 178, `docs/TDD_691_THE_BUTTON_THE_CARD_NAMES.md`, lines
92-112), with Stage 720's tip easing.

**Owner.** Smooth, as the fix-forward of Stage 691. The record's own `owner` already names it.

**Proposed fix.** On the screen's clock, while the lab stands, ease what the giver loses:
`left(t) = 1 - smoothstep(t / TIP_S)` of the residue it had. Re-name the record's row once the fix lands, and don't
re-record it.

## Cause 3: the filtration's wall and bed change their look at once (Wall's 1049; 11 rows)

**Rows (11):**
- Beaker:
  - gravimetric step 9 (7.0), step 11 (6.5), step 13 (6.5) and step 15 (8.1);
  - sulfate step 9 (10.9), step 11 (7), step 13 (7) and step 15 (8.1).
- Crucible:
  - gravimetric step 15 (8.1);
  - sulfate step 15 (7.1);
  - ammine step 17 (20.8).

All are "Until it has run through" steps. Each crucible row is 1 to 2 frames and lab-tick resolved (2.0 ns).

**What jumps.**
- **The beaker.** This is the beaker just poured from, standing at about (576, 768).
  - Its whole glass changes look in one tick, the walls above the liquid as well. The refraction of the background's
    grid lines through the wall shifts by up to 2 px.
  - The beaker itself does not move: the best shift between before and after is 0.
  - What changes is what lies on the wet and dry wall. The wall's drainage moves its wet/dry split, and the knots
    change hands at once.
- **The crucible.** The crystal bed in the Gooch crucible goes from a textured band to a uniform light band in one
  tick, as the wash's free liquid drains through. This is the same scene as alum's step 16 row.

**The code.** `native/game/src/lab_vessels.cpp:389`. A knot belongs to the wet wall (ring 1) or the dry wall (ring 2)
by `0.5 * (knot_from(j) + knot_from(j + 1)) < split_cm`. That is a step for each knot: what lies at a knot jumps from
one wall cell's look to the other's as the split passes its middle. The same rule is at lines 531 and 569, and in WP2
(`lab_views.cpp:2205`). The crucible's bed changes in one tick as the free liquid runs out ("until it has run
through"), the same as alum's.

**Brought by.** Stage 591, the wall knots. The rows were under the measure's tolerance until Stage 679's view. The walk
at Stage 679 already has the beaker rows; the walk before it has none.

**Owner.** Wall, in Stage 1049. By the coordinator's rule, these rows share alum's cause, which is the filtration's
wall and the drained bed.

The beaker rows were matched to the knots from the pictures and the code. Only gravimetric's beaker was pictured.
Sulfate's rows, at the same steps and the same tile, are taken by analogy.

**Proposed fix.** Give each knot a share of the wet wall's look instead of the step:
`w_j(t) = smoothstep((split(t) - knot_from(j)) / (knot_from(j+1) - knot_from(j)))`. That is the wet share of the knot's
own height, so the look blends over the knot as the level passes it.
- For the bed, the free liquid's share leaves by `f(t) = exp(-t / tau)`, where `tau` is the bed's drain time (its
  flow, Darcy's law), so the bed does not flip when the liquid is gone.
- Ammine step 17 is the closest match to alum's row and goes with it.

## Cause 4: a coloured spot appears at once on the filtrate under the stem (yield, 1 row)

**Row (1):** yield step 12 flask (6.8, 1 tile, 4 frames), at screen 88.33 s and the lab's 82.736 s.

**What jumps.** Under the funnel's stem, where the stem's stream meets the filtrate in the receiving flask, a pale
patch on the surface turns into an iridescent ellipse (pink and yellow) in one lab tick of 0.5 ns. Nothing else
changes; the best shift is 0.

**The code.** Not named. The spot is where the stem's stream ends on the surface, so the foot of a stream or drop is
the likeliest place:
- `lab/drops.hpp` and `drops.cpp`, Stage 174's drops: the stream turning into drops by Clanet and Lasheras's limit as
  the flow falls in "Until it has drained";
- or what is drawn where the stream enters the liquid.

**Brought by.** It shows from Stage 679's walk on: absent before it, present at it. Its own cause is older.

**Owner.** Unassigned. It is proposed to Wall, as the filtration's stem and its stream into the receiver, with Screen
if it proves to be the draw only. The next step is a walk of yield to step 12 with `--frames` and pictures around the
lab's 82.7 s, to see whether the stream breaks there.

**Proposed fix.** If the stream does break, make it break by a share rather than a switch:
`s(t) = smoothstep((Q(t) - Q_drip) / (0.2 * Q_drip))`, where `Q` is the stem's flow and `Q_drip` the flow at which
the stream turns into drops. Let the stream's foot and the drops' splash each be drawn by its share.

## Summary

| Cause | Rows | Brought by | Shown by | Owner |
|---|---|---|---|---|
| 1. Rotor's way: axis snapped to whole pixels | 12 | Stage 644 | Stage 679's view | Sep |
| 2. Residue held over a funnel leaves at once | 1 (separate 7) | Stage 691 fix-forward / 720 | rename after 679 | Smooth |
| 3. Filtration's wall knots, drained bed | 11 (gravimetric, sulfate, ammine 17) | Stage 591 | Stage 679's view | Wall (1049) |
| 4. Spot under the stem on the filtrate | 1 (yield 12) | not named | Stage 679's view | Wall (proposed) / Screen |

Stage 679 never made `bench/smooth` again. Once causes 1 to 4 are fixed, its rows should be walked again, and none of
them recorded.
