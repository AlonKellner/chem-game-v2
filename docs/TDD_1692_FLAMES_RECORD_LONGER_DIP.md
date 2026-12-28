# Stage 1692: the flames record, made again for the dip's longer clock

A fix-forward of Stage 1575 (main's full gate, `verify_golden.flames`, run 52223469122, red twice). No code changes.

## What moved

`bench/verify/flames` (the flames lesson, 32 steps) was last made at Stage 890, before the loop dried and fed the flame
(Stage 1575). The record's walk waits at each "The flame clears" step until the flame holds under 2e-5 umol (`flame_umol`);
since Stage 1575 a dip first dries on the loop (the light rises from nought, its most about 3 to 4.5 s after the click) and
only then fades, so every clearing takes longer, and the cups stand in the air that much longer and take up more carbon
dioxide, their pH falling toward the air's.

Counted on the runners' new record against the old (`make verify-record ID=flames`, the run on `5ab77bf248`):

- 3651 readings moved (the comparison's count: every reading that differs at all, `record_compare`), of which **90 moved
  beyond their resolution**, all pH, the most by 1.232 of one (the strontium cup at step 31, 5.4988 to 5.4865: 0.01232;
  the potassium, sodium, unknown_y and calcium cups at step 31 by 1.225; the strontium cup at step 29 by 1.199). Read from
  the record's diff itself (old: `5ab77bf248`), by quantity, with the count that moved, the count beyond and the most in
  resolutions (a relative resolution, the conductivity's 0.5 %, a share of the larger value):

  | quantity | moved | beyond | most (resolutions) | where |
  |---|---|---|---|---|
  | pH of a cup | 270 | 90 | 1.232 | strontium, step 31 |
  | mass of a species in a phase (carbon dioxide, bicarbonate and carbonate, hydrogen and hydroxide ions, oxygen and nitrogen in gas and in water, steam, the water itself) | 2841 | 0 | 0.024 | copper's water, step 31 |
  | temperature of a cup (the air's 20 C, within 0.004 of a degree) | 270 | 0 | 0.039 | lithium, step 31 |
  | conductivity of a cup | 270 | 0 | 0.015 | the mixture, step 31 |
  | pressure of a cup | 0 | 0 | 0 | |

  So the user is asked to approve 90 pH readings, 0.0005 to 0.0123 of pH, and 3561 moves within their resolution.
- The clock the record walks: each clearing is longer; the elapsed lab time at the "flame clears" steps is, old to new,
  32.5 s to 35.4 s (step 6), 64.9 to 70.7 s (9), 129.9 to 142.2 s (17), and 294.3 to 323.4 s at the end (step 31): 29.1 s
  more in nine clearings (3.2 s each, the loop's drying and feeding before the fade).

## The proof it is the air's carbon dioxide and nothing else

Watch's suspicion, tested point by point on the record's own readings (old: `HEAD~1`, new: this stage's).

**(a) The reading.** The 31st reading, 5.49881 to 5.48649, is the `strontium` cup (the vessel the tutorial's strontium step
opens) at record index 30, "step 31: The flame clears" (the lesson's last clearing before Unknown Y). The same shift, 1.2
of the pH's resolution (0.01), is in every cup but the copper's, because they stand in the same air; the copper cup's pH is set
by the copper salt's own acidity and falls only from 4.8762 to 4.8759.

**(b) The extra air time.** The record's clock is 60 lab steps a second. A clearing waits until the flame holds under 2e-5
umol. Before Stage 1575 the drop's salt was in the flame at once and faded from the click; now it dries on the loop first
and its light comes about 3 to 4.5 s later, then fades. The elapsed lab time at the clearings, old to new: 32.5 to 35.4 s
(step 6, +2.9 s), 64.9 to 70.7 s (step 9), 129.9 to 142.2 s (step 17), 294.3 to 323.4 s (step 31, +29.1 s): nine clearings,
3.2 s more each, and the strontium cup is the last: 29.1 s longer in the air.

**(c) The expected change.** The cup's carbon dioxide in solution (the species the air feeds) went from 3.1328e-5 to
3.3159e-5 g in the cup (the record's unit; the hydrogen ion and bicarbonate below are grams too), a ratio of 1.0584. The cup's acid is that carbon dioxide's first dissociation, so its hydrogen ion goes
as the square root of it: pH falls by 0.5 log10(1.0584) = 0.01232. Read: 5.49881 to 5.48649, a fall of 0.01232 (1.232 of a resolution, the largest of the record's moves). The
hydrogen ion is 1.4216e-7 to 1.4625e-7 (the ratio 1.0288, whose square is 1.0584), and the bicarbonate rises by the same
1.0288 (8.598e-6 to 8.846e-6): the equilibrium holds at the two times. What the uptake law itself gives for 29.1 s more is
not computed by hand here: it is the kernel's, and the check on it is that the new record is the old one's at the same
elapsed time. Read on the 300 pH readings of the records inside the old walk's time (the old steps interpolated between
the record's), the worst difference is 0.0003 (barium, step 9: 5.63491 against 5.63522), a thirtieth of the resolution
and the interpolation's own; at the end, past the old walk, the old trend carried 29.1 s further gives 5.4857 against the
new 5.4865 (the uptake saturates). This is the kernel against itself, not an independent measurement of the uptake rate;
that rate is Stage 830's and earlier stages' and is not changed here.

**(d) Nothing from the loop enters the cup.** At the strontium cup, step 31, the strontium, chloride and carbonate ions are
identical to every figure, the pressure is the same, and the water is 29.99705 g against
29.99680 g (0.00024 g less, the evaporation of the longer wait). Only the strontium cup's carbon-dioxide species, its oxygen and nitrogen, its steam and its temperature (19.9576
to 19.9537 C, the air's) move, each within its resolution, and its conductivity (15368.79 to 15367.66 uS/cm, 0.0073 %). The code agrees: the dip puts the drop on the loop (`flame_bead`), not in the
cup: "the drop is not taken from the vessel" (GAME_SPEC §13, the flame test).

What is not shown: the uptake law's rate from first principles for 29.1 s, and that no other part of the lesson changed (the
digest differs because the readings do; the readings' moves are the table's above: the pH beyond, all else within its resolution).

The record is made again. The change in behaviour is beyond the resolution, so it is listed for the user (`make approvals`:
land first, approve after).

## The fix and its tests

`bench/verify/flames.jsonl` and `flames.readings.jsonl` made again. No test changes: `verify_golden.flames` holds the new
record. Stage 1575's gate left the long tier's `verify_golden.flames` out ("left out is not passed"); it ran on main.
