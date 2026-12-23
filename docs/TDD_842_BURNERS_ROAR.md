# Stage 842: every gas burner roars by its jet

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. The inbox, question 448 B (2026-12-22): "The Meker burner (Stage 595) and the
safety flame (608) are already on main: their turbulent roar, from their heat release and jet, held to a published
flame-noise source as 769 was, with a before/after sample."

## The law

Smith and Kilham, "Noise generation by open turbulent flames" (J. Acoust. Soc. Am. 35 (5), May 1963), measured a premixed
flame's sound power as rho U^4 D^2 / c (S_L / U)^2, a monopole's: rho U^2 D^2 S_L^2 / c, U its mixture's speed out of
its port, D its port, S_L its burning speed; its peak at a constant Strouhal number on its port and its burning speed
(f D / S_L). Stage 769's roar, heard against a recording, stays the Bunsen's wide open (now `roar.at_w` 950.6 W, the
lab's own Bunsen wide open, held to it by the test); any gas burner on its mouth roars as a Bunsen wide open would at
`at_w` times its law's power over that Bunsen's (`sound::jet_power`):

- its mixture its gas and the primary air its make draws (`primary_air` of the stoichiometric), through its bore or
  each hole of its grid, the holes heard apart (their powers summed);
- its burning speed its fuel's fastest laminar one (`Bunsen::burning_m_s`, field "fuels" "flame_speed");
- a grid's flamelets, a few mm tall, peak not by their height (Stage 769's law, made for one mouth's flame, would put a
  Meker's at 5.6 kHz) but by the Strouhal number: a Bunsen's peak at the same setting times its bore over its hole.

A safety burner is a Bunsen with its thermocouple: it roars as one, its gas hissing while its button holds it unlit.

## What it gives (through the Ui, `test_sound.cpp`)

| Burner | Heat | Before (769: as its heat) | After |
| --- | --- | --- | --- |
| Bunsen wide open | 950.6 W | -35.3 dBFS | -35.3 dBFS (unchanged) |
| Bunsen, valve at half (its gas 0.6) | 570.3 W | 2.2 dB down | 6.5 dB down (its flow's square) |
| Meker wide open, 97 holes 2 mm | 1086 W | 1 dB over the Bunsen, at 5.6 kHz | 4.7 dB under, at 531 Hz |

The Meker's holes are laminar (Re about 110 a hole, the Bunsen's about 1600): the turbulent roar the question named is
not the law's; its flamelets, slow in small holes, are quieter than one Bunsen's faster cone, for more heat. Smith and
Kilham measured turbulent flames, larger and faster than a lab's: their law is used here only as a ratio from the
Bunsen heard.

## Before and after

`~/Library/Caches/chem-game-v2/evidence/sound/flame/burners_before.wav` and `burners_after.wav` (with spectra): 0.5 s a
Bunsen wide open, 4 s the Bunsen at half, 7.5 s a Meker wide open (mean levels before / after: -34.8 / -34.8,
-37.5 / -39.7, -36.2 / -38.4 dBFS).

## Left over

- The safety valve's click as its magnet lets go (a metallic tick, no thump).
- A torch's turbulent jet, once Torch adds one: the same law at its speed, then truly turbulent.

## Phases

| Phase | State |
| --- | --- |
| The law, its ports and its fuel | done |
| A grid's peak by Strouhal | done |
| Before/after sample | done |
| Sign-off | open |
