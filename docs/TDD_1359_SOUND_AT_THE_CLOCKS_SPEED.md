# Stage 1359: the lab's sound at the clock's speed

GAME_SPEC §13.22 ("At the clock's speed"). The user's own design, relayed by the inbox on 2026-12-25:

> Overall good, but sometimes maddening because it can create these annoying high pitch frequency artifacts. Try to have
> some guard which makes sure noises speed up in a audibly pleasing manner and annoying noises are filtered or muted.
> Perhaps just fading audio as we get farther from real time is the right solution. Actually play sounds at 1x, then make
> it higher pitch and faster as we increase the play speed, but also lower the volume, until it's fully muted at 10x, and
> the same thing for slower speeds just with lower pitch and slower speeds.

> Actually I prefer the pitch to rise with the speed exactly, not square root. [...] perhaps when the sounds mute at 10x,
> we want to replace that with some audible cue which indicates the current playing speed without any event tied to it,
> perhaps some soft pink noise which gets more extremely soft and high as we go up the scale, and a deep brown noise
> which gets more extremely deep and low as we go down the scale.

## What it does

- **A tape** (`Mixer::render`). The lab's sound is made as before (`render_lab`, Stages 715 to 1189) on a clock of its
  own and read at the speed `r`. A sample is taken between two by Catmull and Rom's cubic. Read faster, whatever the tape
  holds above `0.45 rate / r` would fold back once read; a fourth-order Butterworth low-pass holds it under that first.
  So the pitch and pace are the speed's exactly, and nothing new comes in above the ear's ceiling.
- **Its gain**: `1 - |ln r| / ln silent_x` (`sound.json` `speed.silent_x` 10), clamped to [0, 1]. At 10x and 0.1x, and
  beyond them, the tape is not made at all: the lab's sound waits. (A rounding: 0.1x's logarithm falls short of 10x's by
  one in 1e16, so the gain is held to 0 below 1e-9.)
- **The speed's glide**: by its logarithm, through two one-pole glides of `glide_s / 2` each (`speed.glide_s` 0.4 s). It
  leaves where it was as gently as it comes to where it goes. With one glide the first tenth of a second after 0.1x to
  1x raised the level by 20 dB.
- **Events on the tape**: the scene's `events_x` is the clock's (Stage 1182), set at once by a key. On tape the events
  are made at `events_x / speed`, a lab second's worth a second of tape, without the old glide. The tape's own glide
  carries their density.
  - With `1 / r` instead, a step 1x to 10x made the fizz three times louder for a moment (the clock's rate at once, the
    tape's still near 1).
  - With the scene's gliding `events_x` and a speed set at once, 1x to 0.1x made it 2.2 times louder.
- **At 1x**: no tape. `render_lab` writes the frames itself, sample for sample as before (a test holds it). Going back to
  1x, what the tape holds is played out before `render_lab` takes over.
- **The cue**, tied to no event, at `cue.pa` (3 mPa) times `1 - g`. It comes in as the lab's sound fades, so a far speed
  is never silent, and is none at 1x. It falls `cue.fall_db` (3 dB) a decade past 10x and 0.1x.
  - Above 1x: pink noise (Kellet's three poles) through a band-pass of Q 0.7, centred at `cue.pink_hz` (600 Hz) times
    the speed to `cue.power` (0.5).
  - Below 1x: brown noise (white summed, leaking) under a one-pole corner at `cue.brown_hz` (400 Hz) times the speed
    to 0.5. Lower and deeper the slower.
  - Its level times the player's volume, so it is muted with the rest. Automated runs are silent, as every sound is
    (`--audio-driver Dummy`).

## Tests (`native/tests/game/test_sound.cpp`, failing first)

1. **The tape's law**:
   - 1x as before, sample for sample.
   - 3 mm bubbles (1.1 kHz) ring an octave up at 2x and an octave down at 0.5x.
   - Their power at their pitch is `(1 - |log10 s|)^2` of 1x's at 2x, 5x, 0.5x and 0.2x (to 40 %).
   - No bubble rings at 10x, 0.1x, 60x or 0.01x.
2. **The cue**:
   - None at 1x.
   - Louder from 2x to 10x, then softer at 60x, 600x and 6000x. Louder from 0.5x to 0.1x, none louder at 0.001x.
   - Higher (zero crossings a second) the faster, lower the slower. The slow cue is under the fast one.
   - Under -30 dBFS.
   - Muted with the rest.
3. **SM1** (a dense fizz, 1x to 10x to 1x to 0.1x to 1x, a second each):
   - No tenth of a second moves the rms by a third of the fizz's at 1x. Silence to full takes at least 0.3 s.
   - Never silent.
   - At 10x and 0.1x, the cue alone at least 20 dB under the fizz.
4. **At a person's pace** (`Ui`, the keys `]`, `[`, a second apart):
   - Each frame sounds (AU1 held).
   - 10x and 0.1x each under a quarter of 1x's power.
   - 1x as loud again after each.

Stage 1182's three tests (ten times the bubbles at 10x, held at 60x, rarer in slow motion) and their helper are
replaced. Their law is not the user's any more.

First runs, read and mended:
- The frame-to-frame test failed on the fizz's own spread (sparse bubbles swing 6 dB a 16 ms frame at 1x).
- The 10x silence failed on the glide's tail (now "there" within 0.1 % of the speed).
- 5x's band power was past Nyquist (1 mm bubbles at 27 kHz: their power is cut, rightly).
- The two event jumps above.
- A 0.25 s glide moved 0.37 of full in a tenth of a second (0.4 s now).

## The keys

The clock's keys step 1x to 10x (silent) and 1x to 0.1x: in-between speeds, where the tape is heard higher or lower,
come from the speed's slider. Said in the ask.

## Listening

`chem_tool sound` takes `"speeds"` (`[{"t", "x"}]`, the clock's speed from each `t` as a key sets it; events as the
screen gives them, to 60x). The WAVs, a fizzing beaker and a boiling flask (in `evidence/sound-1359/`):
- `walk.wav`: 1, 2, 5, 10, 60, 1, 0.5, 0.2, 0.1, 0.05, 1x, 3 s each.
- `at_Nx.wav`: 4 s at each.

## Records

None moved: no experiment's verify reads sound. The sound tests are `lab_tests`.
