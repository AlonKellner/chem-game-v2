# Stage 1754: a hand's pour is one smooth bell of 1.5 s, never beyond the line (the user, 2026-12-30T10:48:26Z: "Yes to way 2 for pouring, at 1.5 seconds")

The pour takes 1.5 s of the lab's clock after the 0.5 s aim, with the clock at 1x or lower. Where the lip's law allows less, the plan wins by a factor k.

## The plan (`lab/pour_plan.hpp`)
- `pour_bell(u)`: smoothstep up over the first quarter, flat, smoothstep down over the last quarter; area 0.75 of the plan. A step's flow is `left x bell_now / bell_area_ahead`
  (a pour behind catches up smoothly), 0 after the plan's time; the last step takes what is left (less a millionth) and no more.
- The steepest step of the flow is 6.7 % of its top a frame at 60 (0.059 of what was asked); the old `min(top, law_max)` was a cliff on a tilt threshold: gone.
- The command `{"do":"pour","from":id,"rate":tilt,"flow":ml_s,"keep":line_ml}` (schema `keep`): the lab's pour step (`by_hand`, `carries`) moves no more than
  `liquid - keep - owed` a step, in the integers. **What a drop in the making is owed (`x.owed_m3`) is still in the vessel**: counted as gone, else the lip's drop
  (whole, or the film's last) took a second amount past the line (the cause of +0.011 to +0.045 mL at a tenth).

## Evidence (plan test, remote, run c80f5ea62: every shard passed)
- 24 rows (8 vessels x share 0.95 / 0.5 / 0.1): poured at most the line (0 over in the integers) and at least the line less 0.3 mL or 0.2 %; ended 1.3 to 1.55 s; short by 0.008 to 0.072 mL.
- Greatest k, a full pour, held in the test: beaker 2.27 (0.38 s), conical flask 3.45 (0.65 s), round flask 2.31 (0.5 s), bottle 2.18 (0.68 s), foam cup 2.71 (0.58 s), crucible 1.15,
  measuring cylinder 14.18 (1.15 s, 52.6 % of the volume past the law), test tube 10.8 (0.98 s, 42.9 %). Half and tenth: at most 1.05 (held at 1.06).
- The flow's step limit: the larger of 0.065 of the asked and one drop, 0.35 mL (the user, 2026-12-31T09:20:55Z: "Yes, very small pours may come in single drops."): the
  two rows it was for are crucible at a tenth (0.268 mL) and tube at a tenth (0.343 mL).
- The natural time by the law alone, full tilt, 95 % over the lip: beaker 1.08 s, conical flask 1.95, round flask 1.43, bottle 1.60, foam cup 1.18, crucible 0.50,
  **measuring cylinder 6.33 s, test tube 4.70 s** (the 1.5 s forces them 4.2 and 3.1 times).

## Tests changed (main's)
- ui.23 (a hand's pour takes two seconds ...): rewritten to the bell at hand values (peak `V / (0.75 x 1.5)` within 0.9 to 1.1, steepest under 0.08 of it, 0.2 to 0.4 of it left
  at 1 s, last out 1.3 to 2.2 s: 1.63 s the full bottle, 2.09 s the 30 mL hand-over, whose last drop the lip's film holds, `LIP_HOLDS_S`).
- `HAND_POUR_PACE` out of test_ui.cpp (four places), test_clock.cpp, test_over_brim.cpp (a factor of 1).
- New: `plan pour: ...` and `plan pour: the natural time ...` (test_plan_pour.cpp); the rests case in test_puzzle_no_room_layer_1724.cpp (Fl-4: rests 0 to 30 frames by 2, under 0.02 g of chalk in B).

## Not done in this stage
- Fl-3 (a press 30 to 50 frames after a let-go does nothing at a height): ledger row stays, 2027-01-08.
- Stills of a full cylinder at the bell's peak beside a full beaker's: for the ask.
