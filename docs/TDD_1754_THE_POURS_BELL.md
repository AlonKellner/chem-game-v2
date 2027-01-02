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

## The lab's law, the clock, and what is known worse (added at the gate)

- **The plan's end lets the owed drop go** (lab_pouring.cpp): once the plan is over (`flow 0` or its end told), a drop still owed at the lip leaves in one piece (the lip film, 0.0145 mL, is under a drop, 0.0713 mL), so the last liquid is out at the plan's end and not a second later (`LIP_HOLDS_S`). It leaves no more than the room over the line.
- **A bed stops at the line**: `by_hand`'s solids are capped at what of the bed stands over the line once the liquid is at it (puzzle 4: the chalk of cup A no longer follows the water; rests 0 to 30 frames at the bar's foot bring under 0.02 g, ledger Fl-4).
- **Evaporation**: a beaker's liquid drifts down some 1e-5 mL/s after the flow is 0; the plan test counts what leaves the flask's side for 0.4 s past the plan.
- **ui.23's clock**: the test's `lab_s` starts at the end of the aim, 4 to 6 frames before the lip's first drop (0.067 s a beaker, 0.1 s a crucible), so the last drop is read from the first liquid out (1.4987 s, 1.4812 s: 1.5 s and a frame at most), and the second bound from the press is 0.5 + 0.1 + 1.5 + a frame; the top of the bell is read 1.10 s from the first liquid out (0.375 to 1.125 s).
- **A vessel with any undissolved solid pours the way main does it, whole** (`Impl::legacy_pour`, gone in Stage 1912; decided at the press and kept to the let-go; Judge 2026-12-31 on the user's rule of 2026-12-30T09:03:48Z; until the solids stage, 2027-01-03 or after the slow-computer stage): main's bell of 8 lab-s, two rounds a frame, the clock 2x, main's line and bed handling; the 1.5 s plan is for liquids alone, so powders and decanting off a bed still pour the old way. A vessel whose last grain goes mid-pour keeps main's course (`ui: a powder's pour keeps main's course to its last grain`: half out 1.75 s after the first, 98 % 3.3 s). The earlier `dry_pace` exception and `test_dry_pace_1754.cpp` are removed.
- The bed rows (a line inside a wet bed, a slush) are not in this stage: a wet bed does not leave a 250 mL beaker held over a flask at the full tilt, which is the user's complaint of 2026-12-31T11:24:44Z (the first row of the solids stage, "lastbits").

## Not done in this stage
- Fl-3 (a press 30 to 50 frames after a let-go does nothing at a height): ledger row stays, 2027-01-08.
- Stills of a full cylinder at the bell's peak beside a full beaker's: for the ask.

## Passes on base (Stage 1754, `make fail-first`, run 53053908781 on main 49142f6a5)

passes on base: play: the play a host times sets the bench up, carries the bottle, pours it by hand and stirs, then runs at 600x (Stage 33, 36): a changed existing case: its changed line is the limit of the pour's peak flow (was < 105 mL/s on main's flow, now 1.095 x the bell's top of 1/(0.75 x 1.5 s) of what the bottle held, the user's 9.1 % of 2026-12-31T20:55:00Z and 2026-12-31T23:20:26Z); a limit on main's flow that main's flow also keeps (its peak is lower there); it keeps the rule it kept

passes on base: bar target by side: at a person's pace, a second pour of the same vessel reads the layers it then has, not those of the first (Stage 1678): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: bar target by side: at a person's pace, a second pour of the same vessel, the pointer parked 0.7 s under the bar's foot, has the target at empty: once the aim moves above what is still in, nothing leaves from the next frame on (Stage 1754): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: puddles: a beaker standing a square over the floor and filled past its brim by hand: what runs down its outside falls from its foot to the plate, and lies there in a pancake as thick all along as its puddle (Stage 265): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: ui: a hand's pour re-aimed, the mark moved mid-pour, runs no frame above what the plan before it ran, the new plan's flow told from the first frame (Stage 1754; Judge, 2026-12-31): a new case for the plan's own rule (no frame above what the plan before it ran); main's flow keeps it too, as it has no plan to run above: the case stands as the plan's guard against a later change

passes on base: ui: a hand's pour pressed anew after it was let go, in mid-pour and near its end, after the same lab time: the turn's and the move's speed from the let-go to the press are held to the way back's limits (Stage 1673): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: ui: the target bar stands beside what is poured into, its top at its top, on its side away from the bottle; the pour bar on the bottle's far side, its foot at the pivot; their heights apart, from either side, the room seen closer or not; both still as it pours (Stage 381): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: ui: a pour that would overflow what it pours into says so: the target bar's line at its brim in red, its outline red, a warning over it, "N mL over the brim"; driven under its brim, none; the pour is not refused (Stage 381): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: ui: a person pours to the flask's 100 mark by the target bar, brought there in half a second and shaking, then corrected mid-pour to its 150 mark: the flask ends at 150 by its marks; every invariant held (Stage 381): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: ui: a layered vessel poured by hand: its stream is the layer at its lip, the top one's colour first, then the one under it, the change running down the stream from the lip; its last drops the last layer's (Stage 208): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

passes on base: ui: a bed of oxide under water, poured by hand to its mark and held ten seconds after the stop: nothing more leaves it, liquid or solid (Stage 1754): a new case; what it says is true on main too (nothing leaves after the stop there), and it does not feel the hold rule (the same figures without it): it stands as a plain check, and the hold rule is held by puzzle 4's rests case (Stage 1754, ledger Fl-4), which fails on main for rests of 10 to 14 frames (0.0207 to 0.0273 g)

passes on base: ui: a let-go at the end of a pour to a mark, and one as the bar's wait dies away, keep the let-go's limits (Stage 1739): a changed existing case: its changed lines (limits of the user's figures of 2026-12-31, rows run for the plan too, or a comment) hold on main's flow as well; it keeps the rule it kept, for both flows

## The train's first failure (2027-01-01), mended forward on the branch

Run 53063444415 failed two cases the gate's time limit had left out: `screen replay: a lab loaded from a save mid-play steps as a copy of it does (D2)` (a loaded lab lost the plan's flow, line and end, which a pour keeps until the hand's next command, so its next step ran the lip's law where its copy ran the plan) and `play: the play a host times ... (Stage 33, 36)` (a frame of 296 mL/s at 120 frames a second: the plan's debt, what the lab had not yet taken out when the plan had told all it meant, 4.8 of 240.9 mL, was told in the last two steps). The plan's flow, line and end are now saved (an optional `plan` block of an item, written only while a plan is on: a lab that never had one saves as before; `data/schema/chem-save-2.json` made again), and the debt is paid over the plan's second half, each step (`plan_flow`, its share rising smoothly to the whole at the end). The plan's flow was told of the mixture; the bar reads the liquid itself: the lab now takes the flow as the liquid's (`Lab::pour_tilt(..., of_liquid)`, `by_hand`) and the view tells the plan's flow as it is while liquid stands over the lip and what left as a stream in the last step after (before, it told what the next step could at most, the liquid left over the lip, so the last steps were under-told), so what the view tells over a pour is what left the bottle, at every frame within 0.012 mL (the drop that leaves when the plan ends, 0.008 mL, counted by its own record) (240.93 mL at 120 Hz: told 240.83 by the lab's clock; it was 248.8, 3.3 % more). The play's limit is the judge's: `most_pour <= 1.095 x 0.889 x what the bottle holds` (a single frame, no averaging), and a new case plays the bottle at 30, 60, 120 and 144 frames a second: the most within 1.095 x the bell's top, the change over a lab step within ui.23's 0.08 of the top, the told volume and the drops within 0.1 mL of what left, and at every frame of the pour within 0.1 mL, the pour 1.44 to 1.47 s from its first stream to its last.
