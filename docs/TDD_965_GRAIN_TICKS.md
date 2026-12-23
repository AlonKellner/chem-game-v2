# Stage 965: a grain landing on glass ticks

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22, after Stage 956. The inbox, request 633 (956 signed B): "a dry tip near silent
(-95 to -115 dBFS) is not physical: salt poured into a dry glass is plainly heard, because its clicks live in the high
modes the Hertz contact excites, which this model leaves out ... make the grain's own tick the next stage, before the
stopper's pop."

## What it does

Stage 956 heard a grain on glass only through the wall's six lowest modes (its momentum). A grain's contact is a few
microseconds, so its blow rings the glass's modes far above those. Their sum, a point force on a thin plate under the
plate's coincidence frequency, radiates as the force itself: Heckl's infinite plate (Cremer, Heckl and Petersson,
*Structure-Borne Sound*), power rho0 F^2 / (2 pi c m''^2) whatever the frequency, so p = rho0 F / (2 pi r m''). In the
hearing's band a contact shorter than a sample is an impulse of area rho0 J / (2 pi r m''): `sound::tick_pa_s`, J the
grain's momentum, m'' the glass's density times its floor's thickness (`floor_mm`).

The contact's time drops out while it is under a sample (21 µs at 48 kHz). By Hertz, tau = 2.87 (m*^2 / (R* E*^2
v))^(1/5): a salt grain (0.3 mg, E 40 GPa) on glass at 1.4 m/s 2 µs; a 3 mm grain of a solid as soft as 10 GPa 16 µs. So
no species' elastic constants are needed: the inbox's "Hertz contact per species" is answered by its not mattering
in the hearing's band for any grain the lab makes.

Each sample's ticks are the count landing less their mean (a steady push on the glass is not heard), straight to the
ears (not through the vessel's column), beside the modes' ring as before.

## Heard

Through the Ui (`test_sound.cpp`, 956's test with its checks): 2 g of malachite tipped into a dry 250 mL beaker, its
loudest frame:

| Grains | 956 | 965 |
| --- | --- | --- |
| 6,600 (0.3 mg, a salt's size) | -94.6 dBFS | -54.2 dBFS |
| 1,000,000 (98 µm) | -114.5 dBFS | -76.4 dBFS |
| into 100 mL of water | -34.2 dBFS | -34.2 dBFS |

22.3 dB between the two sizes (21.8 by the law: their power as each grain's mass). By the plate at 0.5 m the salt's
tip is some 36 dB SPL, as a pour of salt into a glass is heard. A beaker set down is -55.9 dBFS by ear (Stages 745,
832): the tip as loud as it, where it should be quieter; the glass strikes' own scale is the next stage's (the inbox's
q634: every sound on one physical scale).

Sample: `~/Library/Caches/chem-game-v2/evidence/sound/tick965/ticks_salt_salt_powder.wav` (the same law in a sketch:
two salt tips, then a fine powder's, at the default volume).

The test holds the salt's tip at least as loud as an empty 250 mL beaker set down in the same build, within 3 dB (not
at a fixed level: with Stage 948's ears, 2 m off, every level here is some 13 dB lower, the set-down -68.9 dBFS and the
tip -67.4).

## Left over

- Above the glass's coincidence (some 5.8 kHz for 2 mm) a plate radiates more than its near field: left out, the tick a
  little quiet in its top octaves.
- Grains on a heap already in the vessel tick as on glass.

## Phases

| Phase | State |
| --- | --- |
| The plate's tick, its contact's time shown not to matter | done |
| The ticks less their mean, straight to the ears | done |
| Test (956's, with the tick's checks); sample | done |
| Sign-off | open |
