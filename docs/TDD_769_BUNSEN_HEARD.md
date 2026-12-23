# Stage 769: a Bunsen heard

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. A burner's flame is heard: its roar, its gas's hiss, a yellow flame's flicker,
and its pops. The inbox's question 312 (2026-12-22), the user: "The new sounds are good! I hear the thumping of the
flame flicker frequency. I like it. Recommendation approved": option A, the roar and the gas's hiss.

## What the flame is (Torch, 2026-12-22)

The lab's Bunsen is laminar (about 0.5 m/s through a 13 mm bore, Re of order 400): its sound is not turbulent combustion
roar (a Meker's and a torch's, later) but its flame's own, the hiss of its gas and its flicker. Torch's flame field is
solved at build time (`flame_field`): the sound reads its box's height at the burner's gas and air, and its kind's
`flicker_hz`. Its pops are flag edges, not events: `flame_shows()` rising (lit), `struck_back`, `blown_out` rising; a
spirit burner's `striking` (its match).

## The reference

No CC0 or CC BY recording of a Bunsen exists on Freesound; the one found, "Bunsen burner" (766176, eduardvlog, CC BY-NC
4.0, a low and a high flame) is analysed only, never shipped (`~/Library/Caches/chem-game-v2/evidence/sound/refs/flame/`):
a steady low roar, 250 Hz on top, 500 Hz 5 dB, 1 kHz 11 dB and 2–8 kHz 13 to 15 dB under, its higher flame adding 1–2
kHz; its lighting a click.

## Design

| What | How | Kind |
| --- | --- | --- |
| The roar | a share 5e-10 of the flame's heat release (`ItemView::released_w`) radiated, the more as it premixes (0.4 of it with the air shut, all of it open, as the opening's 1.5th power): a 1 kW blue flame 52 dB SPL at 0.5 m; band noise at Q 0.8 peaked at 18 m/s over its flame's height (6 cm: 300 Hz; 12 cm: 150 Hz) and an octave under at half | (b) its flame's height from the build-time field, (a) its level |
| The flicker | a yellow flame's roar swung 45 % at its kind's `flicker_hz`, none with its air open | (b) |
| The gas's hiss | 0.8 mPa at 1.2 mmol/s (a Bunsen's 1750 mL/min), as the flow's square, band noise at 3 kHz (Q 0.5): 20 dB under the roar; heard blown out too, its gas going unburnt | (a) `ItemView::gas_mol_s` |
| Struck back | its roar rung in its barrel's quarter wave (Q 3) at its gas's temperature half way to its flame's: 1.77 kHz in a 10 cm barrel | (a) |
| The pops | lit: a 70 Hz thump dying in 12 ms with a 2 ms crack of noise, 0.15 Pa; struck back 0.7 of it; blown out 0.3; a wick's lighting 0.2; a match's strike 4 mPa of noise over 0.25 s | (a) |

## The sample

`~/Library/Caches/chem-game-v2/evidence/sound/flame/bunsen.wav` (`make_scene.py`, through `chem_tool sound`): the
approved sketch's sequence by the game's own mixer: lit at 1 s (a pop), a yellow flame flickering, its collar opening
from 6 to 9 s into the roaring blue flame, its valve full at 13.5 s, struck back at 16 s (a pop, the barrel's tone),
its gas off at 19 s.

## Checks

- `test_sound.cpp`: the roar's level with its heat and its air, its pitch with its flame's height, the barrel's quarter
  wave; a blue Bunsen louder than a yellow one, the yellow's level swinging more; its gas shut, exact silence; a pop over
  its roar; a Bunsen on the bench heard from its view, its lighting's pop over its roar, silent again with its valve shut.
- No record moves.

## Open

- A Meker's and a torch's turbulent roar, with those burners (Torch).
- The roar's level and peak are held to one CC BY-NC recording by its spectrum's shape, not its level: the user's ear.

## Phases

| Phase | State |
| --- | --- |
| Torch asked; the reference analysed; the design asked (q312: A) | done |
| The roar, the flicker, the hiss, the barrel, the pops | done |
| The sample | done |
| Sign-off | open |
