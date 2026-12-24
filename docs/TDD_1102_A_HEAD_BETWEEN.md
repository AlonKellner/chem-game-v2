# TDD 1102: a head between the ears

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22. The user's (through the Inbox, approved): "a head between the ears": Brown and
Duda's spherical head, about 8.75 cm, giving a head-shadow filter and the delay between the ears. The user signs it off
by listening.

## What Stage 948 had, and what this adds

Stage 948 put two ears 0.15 m apart at the cursor and shadowed the far one by Brown and Duda's shelf (alpha_min 0.1 at
150 degrees). The ears were two points: the sound reached the far ear straight through where the head is, and the
shadow's angle was taken at the ear itself.

- **The head**: a sphere whose middle is the ears' and whose radius is half the span between them; `head_m` 0.175 m,
  Brown and Duda's diameter (radius 8.75 cm).
- **The path round it**: to an ear that sees the source, straight; to one the head hides it from, along the tangent from
  the source and round the arc beyond it, `sqrt(D^2 - a^2) + a (phi - arccos(a / D))` (Woodworth's, for a source at
  any distance D from the head's middle, phi its angle from the ear's axis). The level falls and the delay grows with
  that path.
- **The shadow's angle** at the head's middle (Brown and Duda's theta), not at the ear.

## Tests

| What | Where | Result |
|---|---|---|
| A roar 2 m to the left: the right ear's lag behind the left (the two ears' cross-correlation's peak) between Woodworth's far-off 31.5 samples (a / c (theta + sin theta)) and Kuhn's low-frequency limit for a sphere, 36.7 (3 a / c sin theta); to the right, the same the other way; ahead, none | `test_sound.cpp`, "a head between the ears" | 37, -37, 0 |
| Stage 948's: a source to the left louder in the left ear; 1 / r; the room dies to exact silence | `test_sound.cpp` | pass |
| Stage 948's person-paced sweep, every other sound test | `test_sound.cpp` (GitHub's runners) | 33 of 33 pass |

The lag of 37 samples is the path's 31.8 and the two shelves' own delays at the roar's low pitches (tau (1 - alpha) each
ear: tau = a / 2c, 6 samples): with them a low sound's lag comes near Kuhn's measured low-frequency limit, as Brown and
Duda note of their shelf. Stage 948's straight ears gave 24.5 for the path alone.

## Heard

`~/Library/Caches/chem-game-v2/evidence/sound/head1102/` (`chem_tool sound`, a Bunsen wide open at the bench, the cursor
swept across it in 10 s; each before, Stage 948's ears, and after, this stage's head):

| Sample | The listener | What to hear |
| --- | --- | --- |
| `near_0.5m_{before_948,after_1102}.wav` | 0.5 m in front of the bench, the roar passing from far right to far left | the head: the far ear darker and later as the roar is to one side |
| `bench_2m_{before_948,after_1102}.wav` | 2 m in front (the game's), the cursor past both ends of the bench | the game as it is: little changes, the bench spanning some 25 degrees from there |

## Left over

- The pinna (Brown and Duda's echoes) and the shoulder: not modelled; the user asked for the head.
