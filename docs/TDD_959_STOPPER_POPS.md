# Stage 959: a stopper pops

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. The inbox, q627: "a solid's fall landing in a vessel first, then the stopper's
pop from a pressurised flask, then gas escaping a tube. Each from the lab's own events"; q634 (the pop's level, B,
provisional): "physical through a peak limiter, the ring kept ... The 1.5 cm grip is fine, declared as a design number
in the TDD."

## What it does

The lab already lets a stopper go (`relieve_pressure`, its event "the <stopper> popped"). The sound hears it from that
event, on the frame the vessel it sealed is no longer sealed:

- **The gas let out**: the vessel's gas (its view's `gas_ml`, at its `pressure_kpa` the frame before) expanded
  adiabatically to the room's pressure, less what stays: V ((p/p0)^(1/gamma) - 1), gamma 1.4 (`released_m3`). The
  room's pressure is an open vessel's own (101.325 kPa where none stands).
- **How fast**: the time the stopper takes to clear its grip under the excess on its mouth, from rest,
  tau = sqrt(2 grip m / (dP pi r^2)) (`stopper_out_s`); m the stopper's own mass (its view's `wall_g`, now given: it was
  nought for a stopper, and the pop with it).
- **Heard**: a monopole, p = rho0 V'' / (4 pi r); the volume let out over tau with one sine cycle of V'', its peak
  rho0 m3 / (2 r tau^2) at the listener (`release_pa`), put as a pulse into the vessel's sum, so its column rings after.
- **The limiter** (q634 B): every sound stays physical; before the soft clip a peak limiter brings any sample that would
  pass -1 dBFS down to it at once, its gain back up over 80 ms. Its release comes before its ceiling each sample, so no
  sample passes (the first build let one 0.1 dB past). Under the ceiling it does nothing: every other sound test is
  unchanged.

## Design numbers

| Number | Value | Why |
| --- | --- | --- |
| `strike.stopper.grip_m` | 0.015 m | a rubber stopper's seated length in its neck (the palette's): how far it slides before its gas is free |
| `strike.stopper.share` | 1 | all the gas's expansion heard as one pulse: no loss to friction or the neck |
| `limit.dbfs` | -1 | a mastering limiter's usual ceiling |
| `limit.release_s` | 0.08 | a limiter's usual release: no pumping heard after a pop |

## Heard

Through the Ui (`test_sound.cpp`, person-paced: a 250 mL conical flask, 100 g of water, a latex stopper of 8 g held at
30 N, heated by a Bunsen till the stopper gives way): popped at 138.2 kPa with 249.7 mL of gas, 61.9 mL let out over
2.83 ms, 9.31 Pa at 0.5 m (113 dB SPL: a cork's pop is some 100-120 dB close by). The frame's peak 0.8913 (the ceiling),
the roar's before it 0.170: five times. AU1 holds.

Samples (q634's): `~/Library/Caches/chem-game-v2/evidence/sound/pop959/B_physical_limited.wav` (this stage's law),
beside `A_physical_softclip.wav` (no limiter) and `C_glass_family_-47dB.wav` (the glass strikes' by-ear scale).

## Left over

- The glass strikes are still on their by-ear scale (-47 dB): the next stage puts them on the same physical scale (q634).
- The stopper's flight (where it lands, its own clatter) is not heard; the neck's own Helmholtz ring after the pop is
  the column's.

## Phases

| Phase | State |
| --- | --- |
| The pop from the lab's event: gas let out, time to clear, monopole | done |
| A stopper's mass in its view | done |
| The limiter (release before ceiling) | done |
| Test through the Ui, person-paced; samples | done |
| Sign-off | open |
