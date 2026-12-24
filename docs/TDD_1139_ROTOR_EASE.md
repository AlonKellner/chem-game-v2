# TDD 1139: a tube on a rotor's way eases onto the whole pixel

T-SEP (Stage 644's fix forward); GAME_SPEC §12.3 (a glass vessel's axis on a whole pixel), §12.8 and §18 SM1. The
cause is cause 1 of `docs/SM1_SEP_CAUSES.md` (branch `stage-sm1-sep`, the diagnosis of 2026-12-24).

## The cause

A glass vessel standing still is drawn with its axis on the layout's nearest whole pixel (Stage 24); one on its way
(in a hand, or let go and coming down, Stage 547) is drawn where it is, `on_its_way`, its axis off by `axis_off`: from
its place's whole pixel to none as it is taken up, from none to its place's as it lands, by the smoothstep of HAND_S.

Stage 644 gave a tube its way into a centrifuge's rotor (over HAND_S to the mouth, then INTO_S down into its bucket) and
out of it (the other way), but marked none of those three moves `on_its_way` (`ui_compose.cpp`: the tube going to the
mouth in hand, the one going down or coming up in its centrifuge's turn, the one rising to the bench). So
`optics_scene.cpp` put its axis on the layout's whole pixel at every frame of the way across: it stepped sideways by a
whole pixel of the layout at once. Stage 679's first view made one layout pixel 1 to 3 of the screen's, past SM1's
reach of a pixel: 12 rows on main (spin_law x6, emulsion x2, soap, settle_or_spin, isopycnic, ethanol_rises).

## The rule

One rule for whatever goes from one place to another: its axis off the whole pixel at each end (`whole_off`, `round(mid)
- mid`), and between them `axis_between(from, to, e)` = `(1 - e) from + e to`, `e` the smoothstep of the way's own
clock. Stage 547's `axis_off` is that rule (taken up: from its place's to none; let go: from none to its place's), and
the rotor's way is too:

- in: from where it went (`Rotoring::from_off`: none from a hand, its place's from where it stood) to its bucket's, by
  `t / HAND_S` (across only to the mouth; down into the bucket it stays);
- out: from its bucket's to its place's on the bench, by `(t - INTO_S) / HAND_S` (up out of the bucket it stays).

All three moves are now `on_its_way` with that offset (`rotored`'s `off`); a centrifuge carried with tubes on their way
still gives them its own, as before. At each end the axis is where the standing rule puts it, so nothing steps as the
way begins or ends.

## Tests

| What | Where | Result |
|---|---|---|
| spin_law's bench at its first view (scale > 1): tube A and the balance carried into the centrifuge at a person's pace, spun until it stops, opened and unloaded; each 1/60 s frame of the ways played in 32 parts, and from one part to the next a tube's drawn axis moves by less than a pixel of the screen (SM1's reach) | `test_rotor_ease.cpp`, "rotor ease" | RESULT_TEST |
| Stage 644's: a tube into a rotor and out of it, never cut off or shown at once | `test_smooth_screen.cpp` | RESULT_644 |

## Walks

RESULT_WALKS

## Records

The screen alone changed: no digest moves (the lab is not touched). No smooth row is recorded.
