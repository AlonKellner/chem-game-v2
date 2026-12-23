# Stage 832: a set-down drums the floor

T-SOUND-2, R-SOUND-1; GAME_SPEC §13.22. The inbox, request 431 A (2026-12-22): "n 0 modes in the solver (the floor
drum mode, rigid motions shifted out), set-downs exciting modes by their participation in a straight stop, a small tilt
for n 1 and 2+, re-heard against 745 approved sample; give the user a before/after sample at its ask."

## What physics said, built

- **n 0 in the shell solver** (`shell::modes`): a free vessel's axisymmetric modes, its node on the axis moving along it
  alone; its two whole motions (along its axis, about it) of no stiffness, so its K is factored shifted by its mass at
  (2 pi 1 kHz)^2 (a smaller shift let those two swamp the subspace: none was found), the Ritz problem on K itself, the
  two passed over. A twist about its axis (its turn over three times its swing) is passed over too: no blow along it
  rings it, and it moves no air. Under a liquid the floor carries Lamb's clamped disc's added mass, 0.6689 rho a, no
  more than the depth.
- **Participation was the wrong word.** A free body's modes are mass-orthogonal to its whole motions, so each mode's
  share in a straight stop is zero (the first table said so: every share 0). What rings a mode is the blow where it
  swings over its modal mass: a blow J where a mode swings phi (its greatest swing 1) sets it going at J phi / m, m its
  modal mass. The table now holds each mode's modal mass over its glass's (`mass`, `chem-glass-modes/3`, with n 0's
  two lowest), and a blow rings each mode by its swing over its modal mass, as the reference's (a 250 mL beaker's n 2,
  whose ring Stage 745 was heard by).
- **A set-down**: level, its foot's whole ring lands at once, which (cos n theta round it summing to nothing) rings only
  its axisymmetric modes; it leans by `tilt_rad` 0.1, one point of its foot first, which rings the rest by sin 0.1.
  Its blow is still its momentum (Stage 812), and `set_down_pa_s` 2.05e-3 is made so an empty 250 mL beaker set down
  is as loud as Stage 745 heard it. A stopper's push and a burst at the brim ring every mode by its swing there over
  its modal mass.
- The mixer rings six modes, not four: its two n 0 beside the lowest of the rest.

| Vessel (glass, the palette's) | Its floor's or its axial ring (n 0) | What a set-down rings most |
| --- | --- | --- |
| beaker 250 mL | 5549 Hz (between a supported and a clamped disc of its floor: 5832 to 11971) | its floor's drum |
| beaker 1000 mL | 3232 Hz | its floor's drum |
| conical flask 250 mL | 3651 Hz | its floor's drum |
| measuring cylinder 100 mL | 6134 Hz | its foot's ring |
| test tube 18 mL | 17721 Hz | its beam, leaning (4011 Hz): 19 dB under a beaker (-75.0 against -55.9 dBFS through the Ui) |
| burette 50 mL | 3806 Hz (along it) | its beam's 403 Hz, leaning, and its ring along it |

## Before and after

`~/Library/Caches/chem-game-v2/evidence/sound/glass/setdown_before.wav` and `setdown_after.wav` (`make_setdown.py`,
through `chem_tool sound`): the same eight set-downs struck as Stage 812 did and as now (0.5 s a 250 mL beaker empty,
2.5 half full, 4.5 a 1000 mL beaker, 6.5 a conical flask, 8.5 a measuring cylinder, 10.5 a test tube, 12.5 a burette,
14.5 the conical flask on a tripod). Their mean levels (dBFS over half a second), before / after: -71 / -76, -67 / -83,
-61 / -61, -73 / -69, -65 / -76, -76 / -91, -53 / -56, -67 / -50. The wood's 0.5 ms contact takes the floor's 5.5 kHz
down; on a tripod's metal (0.2 ms) the drum comes through.

## Checks

- `test_shell.cpp`: a 250 mL beaker's floor drums between a supported and a clamped disc of its floor, converged in
  its elements, its modal mass under its glass's, lower half full; its wall's sound holds it.
- `test_sound.cpp`: a test tube set down softer than a beaker (Stage 812's case, now asserted).
- No record moves.

## Left over

- A round flask stands on a cork ring, a funnel in a stand: their own supports' contacts (all are on wood or metal).
- The contact's direction at a tilt (its blow kept along the axis, its share across by sin of the tilt).

## Phases

| Phase | State |
| --- | --- |
| n 0 in the solver, twists passed over | done |
| The blow by swing over modal mass; level and leaning | done |
| Before/after sample | done |
| Sign-off | open |
