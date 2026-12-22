# Stage 715: the lab's sound path and fizzing

**Stage:** 715 (2026-12-22; T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22, §18 AU1). Session Sound. The design asked of the
inbox as question 203 with six sketched samples; the inbox answered its four decisions on the user's behalf, and the
user heard the samples.

## 1. Why

The user (2026-12-21, through the inbox): "let's start with ... sound": fizzing, boiling, pouring, a flame's roar and
pop, glass on the bench, computed from the lab's state, a volume setting and mute, nothing said by sound alone. On
2026-12-22: "Sound should take off the shelf sounds when it's necessary, but simulated or procedural sounds are
preferred, to match the simulationist approach taken so far on everything", and "Some sound may be like the bubbles
texture, completely runtime procedural, and some sounds will be like the flames, completely precalculated. Both are
fine for different use cases."

## 2. The design (inbox question 203)

Each sound's kind: (a) made at runtime from the state, (b) computed at build time and played by the state, (c)
recorded only where neither sounds right, its source and licence asked first.

| Sound | Kind | From |
|---|---|---|
| Fizzing | (a) | a reaction's gas's bubbles a second and their size (§11) |
| Boiling | (a) | the steam bubbles leaving the floor a second, their size, the bulk's subcooling |
| Pouring, drips | (a), a later stage | the pour's flow; the receiver's air column (its height less its level), each frame |
| Glass on the bench | (b), a later stage | each vessel's modes by a build-time modal solve of its shape |
| A flame's roar and pops | (b), a later stage | the combustion noise's spectrum and the pops' pulses tabulated from the flame model; Torch asked first |
| Recorded | none | |

Decisions (the inbox, on the user's behalf): one master volume and M to mute; at a sped-up clock, what a person
standing there would hear at that moment, a pause fading out; stereo by the vessel's place on the bench; this stage
the sound path with fizzing and boiling.

The user on the sketched samples (2026-12-22): "1. Fizz is a bit too clicky. 2. Boil's crackles sound very non
realistic, the rolling boil is better but sounds a bit cartoonish somehow, which might be fine. 3. Pouring sounds
pretty good, will it be procedural for the target vessel and the current volume in it as it changes? 4. Burner is
really nice, love it. 5. What is flashback really? When does it happen? 6. Glass sounds really good, love it."

## 3. What changes

- `lab/sound.hpp`, `src/sound.cpp`: a bubble's ring by Minnaert, Devin, radiation and viscosity; a steam bubble's
  collapse by Rayleigh, slowed by its condensing; `Mixer` (rates gliding per vessel, rings as rotating phasors, a
  Poisson process at each rate on the mixer's own sample count, exact zeros where nothing sounds); `check_AU1`.
  `data/sound.json` embedded; docs/DATA_SOURCES.md "The lab's sounds (Stage 715)".
- `ItemView`: the steam bubbles a second, the gas's and the plume's a second, the plume's size, the liquid's density,
  viscosity and pressure, its subcooling (`Lab::Impl::bubbles_into`). Only the sound reads them: no record moves.
- `Ui::sound`, `volume`, `muted` (`src/ui_sound.cpp`): the scene from the last frame's view, none paused. The settings:
  chem-settings/1 `volume` and `mute` (written only where not their defaults), the panel's −, + and mute, M on the
  keyboard. `data/schema/chem-settings-1.json` made again (`make schema`): the two keys.
- `cg_ui_sound` (C API). The Godot host: an `AudioStreamGenerator` at the mix rate, 60 ms of buffer, given each frame
  what it will take (`LAB_SOUND=0`: none). No GDScript.
- `chem_tool sound SCENES.json OUT.wav`: the mixer's sound of key-framed scenes, for the samples.

## 4. What the samples taught (the user's ear, then the spectrograms)

- **The fizz's clicks**: a ring started at its full swing. It now swells over its first period (the neck's pinching
  takes about one), `attack_cycles`.
- **The crackle's unreality**: the sketch's collapses were bursts of noise; in the mixer every collapse at one
  subcooling had the same length rounded to whole samples, and their spectra stacked into a comb of tones (seen in
  the first native render). Now each collapse takes its own bubble's size (a quarter about the departure size), its
  length fractional, its shape one cycle of a sine with no mean, three times slower than an empty cavity's
  (condensing holds it back).
- **The rolling boil's cartoon**: the sketch's rise of pitch was three times van den Doel's; the mixer keeps his 0.1.
- **The boil's loudness**: the lab's own heated beaker (a 1927 °C burner, 150 g of water) has steam bubbles leaving its
  floor from 27 °C, 5,000 a second, rising to 31,000 a second of 1.17 mm at the boil, its subcooling falling from
  98 kPa to 1.4 kPa. With a gas's swing every steam bubble rang the boil to −10 dBFS at half volume (the fizz −35).
  A steam bubble grows by evaporating, not by being pinched off: its swing an eighth (`steam_excitation`), and the
  collapse's pulse 0.005 of an empty cavity's at its slowed time (`cushion`). Now the kettle sings at −17 dBFS, its
  song falling 13 dB to the rolling boil's −30 as the subcooling goes, over a moderate fizz's −35.
- **The level**: the room's own level (1 Pa, 94 dB SPL, full scale) put a fizz under −50 dBFS at the default
  volume; 0.1 Pa (74 dB SPL) is written as full scale, a microphone near the bench.

The new samples, rendered by the game's mixer (`chem_tool sound`), the boil along the lab's own heated beaker (its
176 s heard as 11 s, each moment's rates as they are, then 5 s of the rolling boil):
`~/Library/Caches/chem-game-v2/evidence/sound/v2/fizz.wav`, `boil.wav` (their scenes `fizz.json`, `boil.json`).

## 5. Open

- The rolling boil's bubbles are all near the floor's departure size; at the surface they have grown. A wider spread
  where the bulk is at its boiling point, if the user finds it still cartoonish.
- The gas's γ is air's (1.4) for every gas: carbon dioxide's 1.29 would lower its pitch 4 %.
- **The mixer's cost**: the lab's boil (up to 31,000 steam bubbles a second, some 900 rings sounding) took 1.8 s of
  this machine's time for 16 s of sound; each ring's rising pitch is now a fixed turn of its turn every 32 samples and
  each collapse a turning phasor (no sine or exponential a sample), the faint rings let go every 32 samples: 0.73 s,
  under 5 % of a core, some 0.4 to 0.5 ms of a 120 Hz frame at the heaviest boil, on Godot's main thread. To take it
  off the frame: the mix on Godot's audio thread (an `AudioStreamPlaybackExtension`'s `_mix`, the scene handed over
  each frame), a later stage's if the frame's time asks.
- Flashback (the user's question): a premixed flame burning back down the burner's tube to its jet, when the gas's
  speed out of the tube falls below the flame's burning speed (gas turned low with the air hole open); the lab models
  it (`struck_back`, Torch's T-BURN). Its pop is the flame stage's.

## Checks

- `lab_tests` `test_sound.cpp`: Minnaert's pitch and the damping near van den Doel's fit (0.3 to 3 mm); Rayleigh's
  time; AU1 and its self-test; a fizz louder at a faster rate and as many bubbles as its rate, gliding to exact
  silence when gone; the same samples however the host asks; mute to exact zeros, the gain the volume's square; the
  subcooled boil's collapses and the rolling boil's rings; a bench of acid on malachite sounds from its view, still
  water and a paused bench are silent; the settings kept and M mutes; a heated beaker's view from subcooled collapse
  to the rolling boil (its trace the boil sample's).
- `data_sources` (the new entries), `lab_no_libm`, `text_of_doubles`, `godot_adapter_includes`, `capi_c_smoke`, the
  settings', schema's and a11y's entries.

## Phases

| Phase | Status |
|---|---|
| Design asked with sketched samples (q203) | done |
| The mixer, its data and tests | done |
| The view's fields, the screen's volume and mute, the C API, the Godot host | done |
| The fizz and boil reworked by the user's ear; new samples from the mixer | done |
| The user's ear on the second samples (inbox request 227): the fizz 'pretty good'; the boil 'too much like a noise and not like boiling'. The boil is not heard (`ui_sound.cpp` `BOIL_HEARD`), its model kept in the mixer for its own stage | done |
| Sign-off (with the new samples for the user's ear) | open |

## The boil held back (inbox request 227)

The user, 2026-12-22, on the second samples: "Fizz sounds pretty good. Boil is still a problem, the initial white noise
is too violent, then it becomes slightly better, but in any case - it doesn't sound very realistic ... it sounds too
much like a noise and not like boiling." The inbox: land the path and the fizz; the boil silent until a stage of its
own, its spectrum and event rate over time held against a few reference recordings of a heated beaker or kettle
(analysis only, never shipped, their sources named), still made at runtime from the lab's state. Its hints: a real
kettle is first sparse distinct ticks, then a rising hiss with a low rumble from the vessel and the liquid column's
resonance, then quieter gurgling bloops at the full boil. The scene gives the mixer no steam (`BOIL_HEARD`); the
mixer's steam path and its tests stay, and a test holds a heated beaker silent while its steam leaves the floor.
