# Stage 948: the lab heard by two ears at the cursor

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. The user's feedback (through the inbox, 2026-12-23): a beaker poured at half
open "feels too big"; "I don't need less noise overall, I just need it to be less loud, simulated correctly to the
distance of the ears", "one ear on the left of the cursor and one ear on the right of the cursor". The inbox's answer to
q616 (provisional): a head's shadow (15 cm, Brown and Duda), a 0.6 s reverberation, and the ears in the room in front of
the bench, not at its middle depth: built at 2 m, samples at 1, 2 and 3 m for the user to pick by ear.

## What it does

- **Two ears at the cursor**: `head_m` 0.15 m apart about the cursor's place across the bench and its height (the
  bench's middle while the cursor is off it), `ears_m` 2 m in front of the bench's placed layer. Each source sounds
  where it stands: a vessel at its footprint's middle, a burner under a vessel at that vessel's (it was placed by its
  own squares, off the bench's left end in a test's bench: found by the person-paced test).
- **Each ear its own**: its level as `listener_m` (0.5 m, where every level was made) over its distance; its delay its
  distance over the speed of sound (read between samples from a 4096-sample line); the far ear shadowed by Brown and
  Duda's sphere (a shelf, its least 0.1 at 150 degrees from the ear's axis). All three glide over `glide_s` as the
  cursor moves (SM1).
- **The room**: Schroeder's reverberation (four combs, two all-passes, a channel each), 60 dB down in 0.6 s, 0.12 of
  the ears' sound sent into it; died away (its loudest under 1e-9 Pa with nothing coming in), its buffers set to exact
  zero, so a silent bench writes exact zeros again (AU1).
- `chem_tool sound` takes `"ears": {"from": [x, y], "to": [x, y], "ears_m": d}` (the cursor's sweep) and each
  source's `"at"`: the samples below.

## The pour (the user's "too big")

The lab's own pour first (`test_sound.cpp`, the diagnosis kept in this stage's history): a 250 mL beaker of 200 mL
poured into another begins at tilt 0.55 (4.5 mL/s) and runs at 9.5 to 14 mL/s through the middle tilts, as the 10
mL/s sample before assumed. Held to two recordings of water poured into a glass (Freesound 235555 by simosco and 257957
by FillSoko, both CC0, analysis only, never shipped or committed):

- octave bands relative to the loudest: ours 63 Hz -29, 125 -27, 250 -22, 500 -12, 1k 0, 2k 0, 4k -6, 8k -11 dB;
  theirs -30/-25, -24/-22.5, -16/-15, 0/-8, -7/0, -8/0, -6/-4, -2/-4: the low end alike (q616's guess that the splash
  filled it was wrong);
- pulses (5 ms frames 6 dB over the median, 350 Hz to 3 kHz): ours 18.5 a second, theirs 18.4;
- the column's resonance over its third of an octave: ours 10 to 17.5 dB (834 Hz, 10 cm of air), theirs 13 to 21 dB
  (560 to 760 Hz, taller glasses).

So the pour was not wrong in kind: it was loud for where the listener stood. It is left as it was; the ears' distance
makes it quieter (at 2 m, ahead of it, 10 dB down), as the user's correction asked.

## Heard

`~/Library/Caches/chem-game-v2/evidence/sound/listen948/` (rendered through `chem_tool sound`, this stage's mixer):

| Sample | now (0.5 m, panned) | 1 m | 2 m | 3 m | 4.5 m |
| --- | --- | --- | --- | --- | --- |
| `sweep/`: a Bunsen wide open at the bench's middle, the cursor across the bench in 9 s | -35.3 dBFS | -39.6 | -45.1 | -48.5 | -52.0 |
| `../pour948/`: a 250 mL beaker poured at 10 mL/s, the cursor 25 cm left of it | -25.3 | -30.0 | -35.7 | -39.1 | -42.6 |

4.5 m is a teaching laboratory's middle were it square (Building Bulletin 80's 83 to 91 m2; docs/DATA_SOURCES.md, "The
listener's two ears"); no room depth was found sourced.

Through the Ui (`test_sound.cpp`, at a person's pace): the cursor across a 28 x 15 bench in 4 s while a Bunsen roars
under a beaker at its middle, the right ear's lag behind the left -4 samples at the left end, 0 over the burner, +3 at
the right end (two metres out the bench spans some 25 degrees: heard by when it reaches each ear; the ears' levels only
0.3 dB apart at the roar's pitch), no step of more than a sample; a beaker poured at tilt 0.6 right of the cursor:
-36.5 and -34.9 dBFS, the right ear 3 samples first.

## Left over

- `ears_m`: the user's to pick by ear (1, 2, 3 or 4.5 m); 2 m until then.
- A sourced teaching laboratory's depth and reverberation time (ANSI S12.60's classroom limit stands for both).

## Phases

| Phase | State |
| --- | --- |
| The pour's diagnosis, held to two recordings | done |
| Two ears, delay, head shadow; the room's reverberation | done |
| The cursor's ears on the screen; a burner under a vessel placed | done |
| Person-paced test; samples at 1, 2, 3 and 4.5 m | done |
| Sign-off | open |
