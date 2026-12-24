# Stage 980: the glass strikes on the physical scale

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. The inbox, q634 (B, provisional): "a follow-up stage puts the glass strikes on
the same physical scale (drop the 47 dB by-ear tune), so every sound shares one SPL scale under one master gain and the
limiter." Stage 745 heard a vessel set down only through its glass's modes, at a level tuned by ear (a 250 mL beaker
set down -56 dBFS, 18 dB SPL at 0.5 m, where a real one is some 65 to 80).

## What it does

- **The knock**: a vessel set down is heard by its own stop, its acceleration noise. A rigid sphere of its nominal
  volume (Koss and Alfredson 1973; Akay 1978), set down from 1 cm (0.443 m/s), stopped by a half sine of force over its
  contact (0.5 ms on wood, Stage 745): the dipole's far field p = rho0 a^3 cos(theta) U''(t) / (2 r c), U'' half a
  cosine's cycle (no mean), its peak pi^2 v / (2 tau^2); cos(theta) every direction's rms, 1/sqrt 3 (`knock_cos`, a
  design number: a set-down is vertical, the listener anywhere); the contact no shorter than the sphere's own 2a/c,
  past which (ka over 1) its radiation no longer grows as the law's. Straight to the ears (`sound::knock_pa`,
  `Strike::knock_pa`, the mixer's `Knock`s). An empty 250 mL beaker (a 3.9 cm sphere): 1.06 Pa at 0.5 m.
- **The ring on the knock's scale**: four CC0 recordings of glass set down on a table (Freesound 218333, 71236,
  133893, 382647; analysis only, never shipped), their clean events measured as the test measures: the ring 10 to
  40 ms after the onset -7 to -23 dB under the onset's peak, -13 the median. That measure has a floor: once the ring's
  first swing passes the knock, the onset's peak is the ring's own, and the measure tends to the ring's own first swing
  over its later rms (-13 dB here too). So the recordings fix a ring at least as large as the knock, not its drive:
  the drive is set where the beaker's first swing is the knock's peak, 1.45 Pa s (`set_down_pa_s`; it was 2.05e-3 by
  ear, 57 dB under). The burst keeps Stage 745's ratio to it (5.66); the grains' rings (Stage 956) and a crack's ticks
  (Stage 894) are driven by it, so they move with it.

Measured on the way: a drive 81x the old (+38 dB) moved the ring 19 dB, not 38: the first measure (-51 dB) was another
sound's floor in that window, the ring itself near -70. The drive then went 8.7x further.

## Heard

Through the Ui (`test_sound.cpp`, a beaker carried and set down at a person's pace; the whole view):

| | before | after |
| --- | --- | --- |
| An empty 250 mL beaker's knock (left ear, peak) | none | -4.2 dBFS (with its ring's first swing) |
| Its ring 10-40 ms re the onset's peak | | -18.9 dB (recordings -7 to -23) |
| Set down, the loudest frame: a test tube / 250 mL beaker / with 200 mL water | -88.3 / -68.9 / -74.3 dBFS | -37.7 / -19.2 / -21.4 |
| 2 g of salt-sized grains tipped into a dry beaker (Stage 965) | -67.4 dBFS | -52.5 (their ring rises with the drive) |
| A crack (Stage 894), its loudest frame | -48.6 dBFS | -7.2 |

Every other sound (pours, boiling, flames, the stopper's pop) is unchanged. A set-down is now some 25 dB over a roaring
Bunsen (-44.6 dBFS) and 17 over a pour (-36.5), as a beaker set down is heard over them; the limiter (Stage 959) holds
the loudest at -1 dBFS. Stage 965's check (the salt's tip as loud as a set-down) held only while the set-down was 47
dB low: on one scale the tip is quieter, by the two laws some 40 dB (a set-down's ring some 76 dB SPL at 0.5 m, the
ticks 36); the check is now "quieter, by less than 45 dB".

## Left over

- The knock's sphere is the vessel's nominal volume, its shape aside (a test tube is long, a flask round).
- A burst, a stopper pushed in and a crack keep their by-ear ratios to a set-down: only the set-down's own knock is
  computed.

## Phases

| Phase | State |
| --- | --- |
| The knock (Koss and Alfredson), straight to the ears | done |
| The ring's drive on the knock's scale, held to four CC0 recordings | done |
| Tests (the set-down's knock and ring; 965's tip check by the two laws) | done |
| Sign-off | open |
