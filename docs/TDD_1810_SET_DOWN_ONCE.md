# Stage 1810: glass is set down as a hand sets it down

The user, 2026-12-31: "Placing sounds are too extreme. [...] for example placing a small beaker in a larger one is a very jarring
sound." And on the samples, 2027-01-01: "placing sounds: take the new ones." GAME_SPEC §13.22; the inbox, request 2185.

## What was wrong

1. **The glass weighed twice.** A blow is the momentum of what is set down (Stage 812): its wall and its contents. A vessel's contents list
   its glass too (`SubstanceView::wall`), so an empty vessel's blow was doubled.
2. **The one standing still knocked.** A vessel set down is heard by its own stop (Stage 980). Set into another, the other was given such a
   stop too, though it never moved. It is struck, so it still rings.
3. **The hand dropped it.** A set-down was a fall of 1 cm: 0.44 m/s. It is 0.10 m/s now (`hand_m_s`). The fall stays as the scale a grain's
   landing is measured by.
4. **Glass touched glass too briefly.** 0.05 ms, by ear (steel 0.2 ms): the shorter, the brighter. Hertz's impact gives it now (`touch_s`; He and
   Wettlaufer 2014, eq. 1a): 0.24 ms for a 30 g beaker on glass, 0.33 ms for a 100 g one on steel. How much the
   bench's wood gives is not known: it keeps the 0.5 ms heard for the 100 g beaker, and the same law from there (a heavier vessel longer, as its
   mass to the 0.4).

0.10 m/s and the foot's rounding of 2 mm are choices: no measured figure was found.

## The calibration stands

Stage 980 set `set_down_pa_s` (1.45 Pa s) "where the beaker's first swing is the knock's peak". Through the mixer alone, an empty 250 mL
beaker: the knock 0.746 Pa, the ring's first swing 0.732 Pa at 1.45, 1.465 at the doubled blow. So 1.45 was right with the glass weighed once.

## Measured

By the screen, at the ears, with no volume or limiter; loudness by ISO 532-1, sharpness by DIN 45692 (MoSQITo 1.2.1):

| | before | now |
|---|---|---|
| 50 mL beaker into a 1000 mL one | 37.0 sone, 6.7 acum | 5.5 sone, 4.1 acum |
| 250 mL beaker on the bench | 9.9 sone, 4.3 acum | 3.3 sone, 4.5 acum |
| 250 mL beaker on a burner's stand | 24.1 sone, 6.6 acum | 5.0 sone, 4.8 acum |

The first, each fault mended alone: the still one's knock gone 33.8 sone; the glass weighed once 27.7; both 23.5. The rest is the hand and the touch.

**Sharpness is a reading, not a limit.** Before any number was seen a ceiling of 2.5 acum was set beside that of 16 sone. It is not met, and not
moved. The sound stands because the user heard it and took it.

**Every placing** (`test_sound.cpp`): each vessel of the palette, empty and four fifths full of water, carried by hand to the bench, into a
2 L beaker and onto a burner's stand, wherever it goes: 

| | placed | the loudest |
|---|---|---|
| on the bench | 64 of 64 | 8.2 sone, the 2 L beaker, empty |
| in the beaker | 42 of 64 | 12.1 sone, the 1 L beaker, empty |
| on the stand | 64 of 64 | 11.6 sone, the 3 L bell jar, empty |

None reaches the limiter at the volume the game starts with (0.5). The sweep found what the three samples could not: with 0.5 ms on wood whatever the
mass, five heavy placings on the bench broke the ceiling (the bell jar full of water, 3.3 kg, 25 sone). Hence the law on wood too.

The tests' loudness (`loudness_iso532.hpp`) is held to the standard's sone (1 kHz at 40, 60 and 80 dB) and to MoSQITo on a ring and a click, within 1 %.
On nine sounds, three of them placings, the two differed by 0.3 % at most.

**Everything else is as on main, sample for sample**: a pour from a lip, a burette's stream and its drips, grains on dry glass, a fizz, a burner under a
boil, glass cracked by cold water, 15 s of each by the screen, hashed on both builds. All seven are the same.

## Shown on main

The sweep fails there. Three cases do not compile there: they test functions this stage adds (`set_down_g`, `touch_s`). The still vessel's knock and the
glass weighed twice were each shown failing on main by sound, at this stage's first commit (run 53119711725).

passes on base: loudness: 1 kHz at 40 dB is 1 sone, 60 dB 4 and 80 dB 16; a ring and a click are as the published method has them (Stage 1810): it tests the tests' own measure, not the game

## Left over

- An empty 250 mL beaker's ring, 10 to 40 ms after the onset, is 22.9 dB under the onset's peak: inside the recordings' -7 to -23 dB (Stage 980), at
  their quiet end.
- How much a hand that still holds the glass damps its ring: no source found, left out.
- What is set on is taken as not moving; a light beaker under a heavy one would touch it a little shorter.

| Phase | |
|---|---|
| The two faults, a test for each | done |
| The hand's speed, Hertz's touch, taken by the user's ear | done |
| The ceiling of 16 sone over every placing | done |
