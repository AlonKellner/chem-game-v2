# Stage 1692: the flames record, made again for the dip's longer clock

A fix-forward of Stage 1575 (main's full gate, `verify_golden.flames`, run 52223469122, red twice). No code changes.

## What moved

`bench/verify/flames` (the flames lesson, 32 steps) was last made at Stage 890, before the loop dried and fed the flame
(Stage 1575). The record's walk waits at each "The flame clears" step until the flame holds under 2e-5 umol (`flame_umol`);
since Stage 1575 a dip first dries on the loop (the light rises from nought, its most about 3 to 4.5 s after the click) and
only then fades, so every clearing takes longer, and the cups stand in the air that much longer and take up more carbon
dioxide, their pH falling toward the air's.

Counted on the runners' new record against the old (`make verify-record ID=flames`, the run on `5ab77bf248`):

- 3651 readings moved beyond their resolution, the most by 1.225 of one (the pH of the potassium, sodium, unknown_y and
  calcium cups at step 31, 5.4973 to 5.4850: 0.012); the strontium cup at step 29, 1.199 of one (5.5135 to 5.5015). Every
  one is a cup's pH or a species of its carbonate equilibrium (carbon dioxide, bicarbonate, carbonate, hydrogen and
  hydroxide ions) or a cup's temperature (the air's 20 C, within 0.004 of a degree).
- The clock the record walks: each clearing is longer; the elapsed lab time at the "flame clears" steps is, old to new,
  32.5 s to 35.4 s (step 6), 64.9 to 70.7 s (9), 129.9 to 142.2 s (17), and 294.3 to 323.4 s at the end (step 31): 29.1 s
  more in nine clearings (3.2 s each, the loop's drying and feeding before the fade).

## The proof it is the air's carbon dioxide and nothing else

Watch's suspicion, taken as a hypothesis and tested: if the longer clock is all that changed, each cup's new pH at a new
step is the old record's pH of the same cup at the same elapsed time. Read on the 300 pH readings of the records that fall
inside the old walk's time (old steps interpolated between the record's steps), the worst difference is 0.0003 (barium, step
9, 70.7 s: 5.63491 against 5.63522), a thirtieth of the pH's resolution (0.01), and it is the interpolation's (the records
are 2 to 30 s apart). At the end, past the old walk, the old trend (-4.5e-4 pH per second) carried 29.1 s further gives
5.4857 against the new 5.4865: the uptake saturates, as the law has it. No salt or water entered a cup: the ions (barium
0.41199, chloride 0.2127, sodium 0.06897 mol/L) are the same to every figure, and the pressure is the same.

So the 3651 moved readings are the same physics at a longer time: the carbon dioxide's uptake (Henry's law and the
carbonate equilibrium) over the extra 3 s a clearing, nothing in the cups changed by the loop. The
record is made again; the change is in behaviour beyond the resolution, so it is listed for the user (`make approvals`:
land first, approve after).

## The fix and its tests

`bench/verify/flames.jsonl` and `flames.readings.jsonl` made again. No test changes: `verify_golden.flames` holds the new
record. Stage 1575's gate left the long tier's `verify_golden.flames` out ("left out is not passed"); it ran on main.
