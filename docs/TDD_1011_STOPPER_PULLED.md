# Stage 1011: a stopper pulled out is heard

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. The inbox, q720: "B(i) next: the stopper pushed in and pulled out heard, from
the lab's own events (smallest, lands soonest)." Pushed in was heard already (Stage 745: a soft strike at the brim as a
vessel is shut, on the physical scale since Stage 980); this stage adds the pull.

## What it does

A vessel shut by a stopper the frame before (not by a cap: `sound_screwed`), open now, and not popped (Stage 959's
event): the stopper was pulled. As it slid its grip (1.5 cm, Stage 959) out of the neck still sealed, the gas under it
grew by the neck's share, pi r^2 grip, adiabatically: p' = p (V / (V + dV))^gamma. As it clears, that gas returns to the
room's pressure: what passes the mouth is the change in its volume, |V' ((p'/p0)^(1/gamma) - 1)| (in, where it was
under the room's). It passes through the gap the hand opens round the rim at `pull_m_s` (0.2 m/s, a design number):
dV = pi r v sqrt(2 dP / rho0) t^2 gives the time (`sound::pulled_s`); heard as Stage 959's monopole, one sine cycle
of V'' (rho0 dV / (2 r tau^2) at the listener), into the vessel's column, which rings after.

## Heard

Through the Ui (`test_sound.cpp`, person-paced: a stoppered 250 mL conical flask with 100 g of water; the stopper taken
up by a click, carried over a third of a second, set down on a free square by a click): 3.05 mL let in over 2.97 ms
(2.8 kPa under), 0.42 Pa at 0.5 m (86 dB SPL), the peak sample 0.239 (-12.4 dBFS) at the opening view, out of silence;
no sample past full scale.

## Left over

- A stopper's squeak against the glass as it slides (friction) is not heard.
- A hand pulls at one speed.

## Phases

| Phase | State |
| --- | --- |
| The pull from the lab's own state (shut, then open, not popped, not capped) | done |
| Person-paced test | done |
| Sign-off | open |
