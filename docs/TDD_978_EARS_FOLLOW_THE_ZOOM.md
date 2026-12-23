# Stage 978: the ears follow the zoom

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22, after Stage 948. The user, on 948 (relayed by the inbox): "I like 2m as an
assumed default, it sounds good ... perhaps zooming should close some distance? I am uncertain if it's a good idea."
The inbox's q670, provisional A: "the ears follow the zoom like a fixed-angle camera (2 m at the whole view, 1 m at 2x,
never nearer than 0.5 m), gliding over 100 ms so no step is heard, with the limiter at -1 dBFS ... the user listens and
can choose B or C instead."

## What it does

The view is flat: a zoom scales it, with no camera distance behind it. The ears take the distance a camera of a fixed
angle would stand at: `ears_m` (2 m, the user's) at the experiment's opening view (Stage 290: what is placed, fitted
up to 4x), and from it as the zoom moves, 2 m times the opening zoom over the zoom, never nearer than `near_m` (0.5 m,
a face over the bench) nor farther than `far_m` (4 m). The mixer glides the ears' gains, delays and shadows over 100 ms
(Stage 948), so a notch of the wheel is heard as a short swell, not a step; the limiter (Stage 959) holds any peak at
-1 dBFS.

The inbox rejected the first build (request 672): it anchored 2 m to the whole room's view, so an experiment's
opening view (up to 4x) put the ears at 0.5 to 1 m, 6 to 12 dB louder than what the user approved. Anchored to the
opening view, every experiment starts at the user's 2 m.

## Heard

Through the Ui (`test_sound.cpp`, person-paced: a beaker of water over a roaring Bunsen, the pointer on it, three
notches of the wheel a second apart from the experiment's opening view, each doubling the zoom, then the whole view):
the roar at the opening view, 2x, 4x and 8x from it, and the whole view (no farther than 4 m). A roar flickers a
few dB a frame, so its steps are judged by 100 ms windows (a notch at a window's start): an ear moved at once would put
the notch's whole 6 dB between two windows, the glide spreads it over three; the limit, 4.5 dB, between the two.

Samples (948's, the same pour and sweep at the two distances): the whole view `pour948/pour_2m.wav`,
`listen948/sweep/sweep_2m.wav`; zoomed 2x `pour948/pour_1m.wav`, `listen948/sweep/sweep_1m.wav`.

## Phases

| Phase | State |
| --- | --- |
| The ears at 2 m over the zoom, no nearer than 0.5 m | done |
| Person-paced test (zoom while a burner roars) | done |
| Sign-off | open |
