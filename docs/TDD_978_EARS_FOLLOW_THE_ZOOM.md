# Stage 978: the ears follow the zoom

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22, after Stage 948. The user, on 948 (relayed by the inbox): "I like 2m as an
assumed default, it sounds good ... perhaps zooming should close some distance? I am uncertain if it's a good idea."
The inbox's q670, provisional A: "the ears follow the zoom like a fixed-angle camera (2 m at the whole view, 1 m at 2x,
never nearer than 0.5 m), gliding over 100 ms so no step is heard, with the limiter at -1 dBFS ... the user listens and
can choose B or C instead."

## What it does

The view is flat: a zoom scales it, with no camera distance behind it. The ears take the distance a camera of a fixed
angle would stand at to show what is shown: `ears_m` (2 m) over the view's scale, never nearer than `near_m` (0.5 m, a
face over the bench). The mixer already glides the ears' gains, delays and shadows over 100 ms (Stage 948), so a notch
of the wheel is heard as a short swell, not a step; the limiter (Stage 959) holds any peak at -1 dBFS.

An experiment's first view fits what is placed, up to 4x (Stage 290): there the ears start at 0.5 to 2 m, not the
whole view's 2 m the user listened to.

## Heard

Through the Ui (`test_sound.cpp`, person-paced: a beaker of water over a roaring Bunsen, the pointer on it, three
notches of the wheel a second apart, each doubling the zoom): the roar at the whole view, 2x, 4x, 8x. A roar flickers a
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
