# Stage 733: the boil heard, held to recordings

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. Stage 715 kept the boil silent after the user's ear (inbox request 227, 2026-12-22):
"Boil is still a problem, the initial white noise is too violent ... it sounds too much like a noise and not like
boiling." The inbox set the stage: hold the model's spectrum and event rate over time against a few reference
recordings, analysed only and never shipped, still made at runtime from the lab's state, and keep the vessel's modes
(Aljishi and Tatarkiewicz 1991, Am. J. Phys. 59, 628: a kettle's sound is its vessel's modes, rung by the bubbles).

## The references (inbox question 244: Freesound's public previews, 128 kbps)

| Recording | Author, licence | What it is |
| --- | --- | --- |
| "Electric Kettle Boil Full Sequence" (699580) | Rudmer_Rotteveel, CC0 | an electric kettle, cold to the boil, 3:50 |
| "kettle D, semi-anechoic" (535341) | acs272 (University of Salford), CC BY 4.0 | a kettle in a semi-anechoic room, switch-on to the boil |
| "Eau-bouillante2" (197797) | rombart, CC0 | a saucepan at the boil |

They are kept under `~/Library/Caches/chem-game-v2/evidence/sound/refs/` for the analysis alone. Measured with
ffmpeg's filters (`evidence/sound/analysis/profile.py`): level, octave bands, 5 ms events a second, crest:

- **The kettles start quiet and rise** 11 to 14 dB over a minute or two to their song, its octaves at 1–2 kHz on top.
- **At the boil they fall** 5 to 8 dB, and their energy moves down: the 125–500 Hz octaves come to the top, 2 kHz
  falls 6 to 15 dB under them. The saucepan's boil, flat over 125 Hz–1 kHz, the highs 10 dB under.
- **No ticks**: a crest of 11–13 dB throughout and almost no events over the second's median; a hiss, then a rumble.
- **The vessel's modes**: fixed lines across the whole heating in the spectrogram.

Stage 715's boil (its sample `v2/boil.wav`) was loudest at its start and stayed bright (2–4 kHz on top, 125–500 Hz
18 to 30 dB under) at its rolling boil: the "too violent" start and "too much like a noise".

## Design

| What | How | Kind |
| --- | --- | --- |
| A crushed bubble's size | its departure radius times 40 K over the bulk's subcooling (none larger): small and quiet when cold | (a) runtime |
| The burble | the steam's buoyant power as it rises (ρ g V̇ h), 2.5e-5 of it heard, noise under 800 Hz | (a) |
| The bubbly liquid's ring | its quarter wave over its depth at Wood's speed for the steam's share (`ItemView::steam_void`): ~3 kHz with 0.03 % steam, ~400 Hz with 2 %, ~150 Hz at the rolling boil's 15 % | (a) |
| The wall's modes | a glass vessel's (n, 0) modes, n 2 to 5, French's thin shell lowered by its liquid; Q 30 | (a) |
| The levels | a steam bubble's swing 0.08 of a gas bubble's, a collapse 0.0004 of an empty cavity's pulse | calibrated to the references |

## The sample

`~/Library/Caches/chem-game-v2/evidence/sound/v3/boil.wav`: the lab's heated beaker (150 g of water, a 1927 °C
burner), its 176 s heard four times faster, then 10 s of the rolling boil (`make_boil.py` from test_sound's trace).
Its profile: −36 dBFS at first, −18 at its song (bulk about 60 to 65 °C), −25 at the rolling boil with 125–250 Hz on top;
crest 12–14 dB. Its spectrogram `boil_spectrum.png` beside the references' (`ref_*_spectrum.png`).

## Checks

- `test_sound.cpp`: Wood's equation at its limits; the wall's modes and a crushed bubble's size; a heated beaker
  quiet when cold, louder singing, quieter at its rolling boil, and heard from the bench's view (Stage 733).
- No record moves.

## Open

- The song's peak at −18 dBFS at the default volume is louder than a fizz's −35: a kettle's song is loud, but the
  user's ear decides.
- The wall's modes take French's wine-glass shell for every vessel; the glass stage's build-time modal solve replaces
  them.

## Phases

| Phase | State |
| --- | --- |
| The references analysed | done |
| The boil's model (size, burble, cloud, wall) | done |
| The sample | done |
| Sign-off | open |
