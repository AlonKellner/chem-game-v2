# Stage 812: a set-down's blow as its momentum

T-SOUND-2, R-SOUND-1; GAME_SPEC §13.22. The inbox, request 393 (2026-12-22): "a set-down blow scales with the vessel mass
and its fall (momentum), so a light test tube sets down softer than a beaker, as physics says (simulationist); today it
is 13 dB louder, which is backwards"; and the glass-rod tap held to a recording.

## Design

- `ItemView::wall_g`: a vessel's wall's glass, what its rings hold (the kernel's, from the bench's `wall_g`).
- A set-down's blow (`ui_sound.cpp`): `strike_pa_s` times its mass (its wall and its contents' grams) over `set_down_g`,
  100 g, the palette's empty 250 mL beaker, whose blow Stage 745 was heard by; set down as fast whatever it is. Set
  into another, both ring by the blow of the one set in. A stopper's push and a burst are as before.

## What it found

| Set down on the bench (the palette's) | Its mass | Before | Now |
| --- | --- | --- | --- |
| test tube 18 mL | 25 g | about 13 dB over the beaker | -55.8 dBFS |
| beaker 250 mL, empty | 100 g | -55.9 | -55.9 |
| beaker 250 mL, 200 g of water | 300 g | | -51.5 |

The test tube's blow is now a quarter of the beaker's (12 dB less), and yet it sounds as loud: the strike rings each
mode by its swing where it is struck, and a test tube's beam swings fully at its foot (1.0) while a beaker's wall
modes (n 2 to 5) hardly move there (0.07). Physics says more: a vessel stopped short by the bench excites each of its
modes by how much of its mass moves with that stop (the mode's participation in the vessel's straight fall). A level
set-down's blow is along the axis, so it excites the axisymmetric modes (n 0: a flat floor's own drum mode, a beaker's
near 3 kHz, not solved yet) and not the wall's n 2 to 5 or the beam's n 1, which only a tilted landing reaches. That is
asked of the inbox as the next stage.

## The glass-rod tap

No recording of a test tube tapped by a rod, beside a set-down at a known gain, was found on Freesound (searched
2026-12-22: only drinking glasses' and bottles' clinks). The game has no rod tap; its glass-on-glass blow is a vessel
set into another, now by that one's momentum.

## Checks

- `test_sound.cpp`: a test tube's (25 g), an empty beaker's (100 g) and a full beaker's set-down each heard, the wall's
  mass read from the lab. No record moves.

## Phases

| Phase | State |
| --- | --- |
| The blow as momentum; the wall's mass in the view | done |
| The rod tap's recording | none found |
| Sign-off | open |
