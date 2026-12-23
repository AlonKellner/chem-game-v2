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
| "boiling water" (211491) | abrez, CC BY 3.0 | a pot on a coil stove (a drop "gets out of the pot": open); its band under 80 Hz is the element's cycling |
| a pan of boiling water (181614) | ancorapazzo, CC BY 4.0 | a pan, close mic |
| 1 litre in a pan (237362) | klankbeeld, CC BY 4.0 | a pan on a gas stove, 15 cm |

(The last three for the rework after request 263, the user: "it sounds a bit closed, I think it's the sound of a
closed kettle boiling, but the sound of an open beaker or pan boiling might be different".)

They are kept under `~/Library/Caches/chem-game-v2/evidence/sound/refs/` for the analysis alone. Measured with
ffmpeg's filters (`evidence/sound/analysis/profile.py`): level, octave bands, 5 ms events a second, crest:

- **The kettles start quiet and rise** 11 to 14 dB over a minute or two to their song, its octaves at 1–2 kHz on top.
- **At the boil they fall** 5 to 8 dB, and their energy moves down: the 125–500 Hz octaves come to the top, 2 kHz
  falls 6 to 15 dB under them. The saucepan's boil, flat over 125 Hz–1 kHz, the highs 10 dB under.
- **No ticks**: a crest of 11–13 dB throughout and almost no events over the second's median; a hiss, then a rumble.
- **The vessel's modes**: fixed lines across the whole heating in the spectrogram.

Stage 715's boil (its sample `v2/boil.wav`) was loudest at its start and stayed bright (2–4 kHz on top, 125–500 Hz
18 to 30 dB under) at its rolling boil: the "too violent" start and "too much like a noise".

- **The open pans** (the rework): at the boil 125–250 Hz on top, 500 Hz–1 kHz 8 to 16 dB under, 4 kHz 12 to 18 dB
  under; a crest of 14 to 16 dB and some 0.1 to 1 events a second over the median: single bursts heard on a dense bed,
  no fixed line louder than the bed.

## Design

| What | How | Kind |
| --- | --- | --- |
| A crushed bubble's size | its departure radius times 40 K over the bulk's subcooling (none larger): small and quiet when cold | (a) runtime |
| The burble | the steam's buoyant power as it rises (ρ g V̇ h), 2.5e-5 of it heard, noise under 800 Hz | (a) |
| The bubbly liquid's ring | its quarter wave over its depth at Wood's speed for the steam's share (`ItemView::steam_void`): ~3 kHz with 0.03 % steam, ~400 Hz with 2 %, ~150 Hz at the rolling boil's 15 % | (a) |
| The wall's modes | a glass vessel's (n, 0) modes, n 2 to 5, French's thin shell lowered by its liquid; Q 30, at the vessel's sum (the rework: four times it was a fixed line at 3.3 kHz, a closed vessel's colour) | (a) |
| Scattered sizes (the rework) | each steam bubble's radius drawn evenly in its logarithm within 1.6 times its departure radius either way (one size rang as one line) | (a) |
| The open surface (the rework) | one steam bubble in 1000 reaches it grown 3 to 15 times its radius (a power law, exponent 2; no wider than a quarter of the depth) and bursts: its open cavity rings at 0.25 of a gas bubble's swing and dies within 3 of its periods, its film clicks (1 ms of noise, 2e-4 Pa at 1 mm, growing as its area); a steam bubble rising whole swings 0.012 of a gas bubble's | (a) |
| The levels | a steam bubble's swing 0.08 of a gas bubble's, a collapse 0.0004 of an empty cavity's pulse | calibrated to the references |

## The sample

`~/Library/Caches/chem-game-v2/evidence/sound/v3/boil.wav`: the lab's heated beaker (150 g of water, a 1927 °C
burner), its 176 s heard four times faster, then 10 s of the rolling boil (`make_boil.py` from test_sound's trace).
Its profile: −36 dBFS at first, −18 at its song (bulk about 60 to 65 °C), −25 at the rolling boil with 125–250 Hz on top;
crest 12–14 dB. Its spectrogram `boil_spectrum.png` beside the references' (`ref_*_spectrum.png`).

The rework's (`v3/open/`): `boil.wav` the same heating, `rolling.wav` 10 s of the rolling boil; their spectrograms beside
the four open references' (`ref_*_spectrum.png`). Its profile: −44 dBFS at first, −19 at its song, −18 to −19 at the
rolling boil with 125–250 Hz on top, 4 kHz 13 dB and 8 kHz 16 dB under, a crest of 14 dB and bursts heard one by one.

### Request 279 (the user: "both sound much better! However the balance of the rolling bubble sounds is a bit too
high ... some of the bubbles make sounds which are wayyy too long for any real bubble in such a small vessel")

- **The long tones** were the surface bursts' rings: a 1 cm bubble's own damping (δ ≈ kR, some 0.015) rang it for 0.1
  to 0.3 s at 200–300 Hz. A burst's cavity is open to the air: it now dies within three of its periods, its width at
  most a quarter of the liquid's depth. The open pans' low events last 20 to 50 ms in their spectrograms (2 s zooms,
  `ref_197797_zoom.png`, `ref_181614_zoom.png`); the boil's now the same (`rolling_zoom.png`).
- **The balance**: the bubbles rising whole now swing 0.012 of a gas bubble's (their 1–2 kHz hiss had come up once the
  long rings went), the wall's modes at 0.4 of the sum. The rolling boil −28 dBFS, 8 dB under the song (the kettles' 5
  to 8), 125 Hz–1 kHz within 4 dB of each other, 4 kHz 13 dB and 8 kHz 15 dB under, a crest of 18 dB and about one
  burst a second over the bed (the pans: 14 to 18 dB, 0.1 to 1 a second). Left: a band near 1.1 kHz, the beaker's
  open column over the liquid rung by the bubbles near its pitch, 4 dB over the low octaves.

## Checks

- `test_sound.cpp`: Wood's equation at its limits; the wall's modes and a crushed bubble's size; a heated beaker
  quiet when cold, louder singing, its rolling boil low (over half its energy under 500 Hz, the song's under a tenth)
  and impulsive (a crest over 12 dB), quieter than its song by more than 3 dB, and heard from the bench's view (Stage 733).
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
| Rejected (request 263: closed, a kettle's); reworked against open pans | done |
| Rejected (request 279: rolling too loud, rings too long); bursts damped as open cavities, rising bubbles quieter | done |
| Sign-off | open |
