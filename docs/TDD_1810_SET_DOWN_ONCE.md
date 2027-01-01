# Stage 1810: a set-down weighs its glass once, and only what is set down knocks

The user, 2026-12-31: "Placing sounds are too extreme. [...] for example placing a small beaker in a larger one is a very jarring
sound." GAME_SPEC §13.22. This stage mends the two plain faults found on the way (the inbox, request 2185); the cure waits for the user's ear.

## The faults

1. **The glass weighed twice.** A blow is the momentum of what is set down (Stage 812): its wall and its contents. A vessel's contents list
   its glass too (`SubstanceView::wall`), so an empty vessel's blow was doubled, and a loaded one's too great by its glass.
2. **The one standing still knocked.** A vessel set down is heard by its own stop (Stage 980). Set into another, the other was given such a
   stop too, by its own size, though it never moved. It is struck, so it still rings.

## The calibration stands

Stage 980 set `set_down_pa_s` (1.45 Pa s) "where the beaker's first swing is the knock's peak". Measured through the mixer alone, an empty 250 mL
beaker: the knock 0.746 Pa, the ring's first swing 0.732 Pa at 1.45, 1.465 at the doubled blow. So 1.45 was right with the glass
weighed once, and no number moves. Grains, bursts and cracks are driven by it and are as they were.

## Measured

The small beaker (50 mL) set into the large one (1000 mL), by the screen; loudness by ISO 532-1 (time varying), at the ears, no volume or limiter:

| | peak, Pa | loudest, sone |
|---|---|---|
| as it was | 4.53 | 37.0 |
| the still one's knock gone | 4.60 | 33.8 |
| the glass weighed once | 2.24 | 27.7 |
| both (this stage) | 2.31 | 23.5 |

| test (`test_sound.cpp`) | before | after |
|---|---|---|
| a 100 g beaker's ring with 100 g of sand in it over its ring empty (by momentum 2) | 1.40 | 1.86 |
| a light 50 mL beaker's peak set into a 1000 mL one over its peak on the bench (its own knocks' ratio 14.1) | 43.8 | 12.4 |
| an empty 250 mL beaker on the bench: its ring 10 to 40 ms after the onset under the onset's peak (recordings -7 to -23 dB) | -18.9 dB | -22.3 dB |

The last is near the recordings' quiet end.

## Left over

- 23.5 sone is over the ceiling of 16 set for placing sounds before any number was seen. What is left is the hand's speed (a drop of 1 cm, 0.44 m/s)
  and the contact's time (0.05 ms by ear; Hertz's law gives about 0.2 ms for this glass): the next stage's, with the ceiling's test,
  once the user has heard the samples (`inbox/sounds/softclink`).

| Phase | |
|---|---|
| The two faults, a test for each that fails on main | done |
| The ceiling for every placing sound | the next stage |
