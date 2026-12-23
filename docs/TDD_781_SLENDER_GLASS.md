# Stage 781: slender glass's clink

T-SOUND-2, R-SOUND-1; GAME_SPEC §13.22. Stage 745 rang a vessel's wall in its own shell modes (n 2 to 5 waves round
it). A slender vessel's wall is stiff round it and those modes lie over 18 kHz: a test tube, a burette, a pipette
set down were barely heard. What rings them is the vessel bent whole, a beam free at both ends.

## Design

- `lab::shell::beam_modes`: Euler and Bernoulli's beam along the vessel's axis, 40 Hermite elements over its height,
  each slice's stiffness E pi (r^4 - r_in^4) / 4 from `glass::Vessel::radius_outside` and `radius_inside`, its mass its
  glass's (the outline's rings, shared by the slices they span: its floor's too) and a liquid's to its level (moving
  with it whole); M's Cholesky, L^-1 K L^-T by Jacobi's rotations, the two rigid motions passed over. Each mode's swing
  at its foot and its brim, as the shell's.
- `data/glass_modes.json` (format `chem-glass-modes/2`): each vessel's two lowest beam modes (`n` 1, `k` 1 and 2) before
  its wall's, at the five fills. `shell::wall` now gives the lowest four of all of them by their frequency dry: a squat
  vessel's beam lies far over its wall's four (a 250 mL beaker's at 40 kHz), so its sound is as before; a slender one's
  beam comes first.
- No mixer change: the strikes of Stage 745 ring these modes as they did the wall's.

| Vessel | Its lowest (Hz, dry) | Before |
| --- | --- | --- |
| test tube 18 mL | 4011, 11055 (beam), 18720 | 18720, 52832 |
| measuring cylinder 100 mL | 1890, 5900 (beam), 7229 | 7229, 20406 |
| burette 50 mL | 153, 403 (beam), 17683 | 17683 |
| pipette 25 mL | 163, 390 (beam), 8810 | 8810 |
| centrifuge tube 15 mL | 6297 (beam), 11104 | 11104 |
| beaker 250 mL | 842 (its wall's, unchanged) | 842 |

## Checks

- `test_shell.cpp`: an 18 mL test tube's beam modes converged in their elements (40 against 80 within 0.5 %), within
  20 % of a uniform free-free tube's (4011 Hz against 4257: its round foot's mass at one end), its overtone at the
  uniform's ratio 2.76 within 15 %, lower filled; the table's test tube heard (its lowest under 8 kHz), a beaker's
  unchanged; the table made again (`glass_modes_drift`).
- No record moves: the sound is no record's reading.

## The sample

`~/Library/Caches/chem-game-v2/evidence/sound/glass/slender.wav` (`make_slender.py`, through `chem_tool sound`): a test
tube set down empty and half full, tapped by a glass rod, a measuring cylinder, a burette knocked on its clamp, a
pipette laid down, a centrifuge tube, and a 250 mL beaker as Stage 745 rang it.

## Left over

- A thermometer's outline is its bulb alone (its stem is drawn apart): its beam is the bulb's, ultrasonic, unheard.
- A round flask's base (n 0 and 1 of its wall) and a strike's direction (a set-down's blow is along the axis, a
  beam's mode bends across it: its swing at the foot stands for both).

## Phases

| Phase | State |
| --- | --- |
| The beam solver, the table with n 1 | done |
| Tests, the sample | done |
| Sign-off | open |
