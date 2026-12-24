# TDD 1182: sound at the lab's rate

The user, 2026-12-24 (through the inbox): "Slowdown or speedup don't affect sound, but they should." The inbox asked
for the sound to follow the clock's speed, physically where it can, with samples of what a person should hear at 60x and
beyond (q1104: A summed, B held at 60x, C a recording played fast, D fading past 60x; slow motion rarer or deep;
`~/Library/Caches/chem-game-v2/evidence/sound/speed/`). While the user listens, the inbox asked for the part A, B and
D share: this stage.

## What was wrong

A vessel's view gives its rates a lab second (`steam_per_s`, `gas_per_s`, drops a second, grains a second), and the
mixer played them a second heard: at 10x a boil made ten times its steam a second of the screen's and sounded as at 1x.

## The law (GAME_SPEC §13.22, "At the clock's speed")

- A vessel's events (steam and gas bubbles, a stream's air, drops, grains on glass) come `events_x` times as often:
  lab seconds a second heard, the clock's speed (`Ui::Impl::clock_speed`: a hand at work holds it to 1x as the clock),
  at most `events_speed_most` (60x, `data/sound.json`). Each event sounds as it does at 1x.
- Its steady sounds (a stream's splash, a boil's burble, a flame's roar, a gas's hiss) are as they are: a steady process
  sounds the same at any rate. Pops, cracks and set-downs come when the lab makes them, as before.
- `events_x` glides with the rates (0.1 s): a new speed is never a step (SM1).
- Past 60x: as at 60x (B's) until the user's answer to q1104; slow motion: rarer, each event as it is (A's, B's and
  D's; C's deep slow motion waits for the answer).

The clock's speed asked, not the speed kept (`achieved`): it is a smoothed reading that starts from nought, so a bench
just opened would fade in; a lab that cannot keep its speed (the top bar's "keeping") is heard at the speed asked.

## Tests (`test_sound.cpp`)

- The mixer: a fizz of 200 bubbles a lab second rings 400, 4000 and 40 times in 2 s at 1x, 10x and 0.1x (within five
  deviations); drops at 10x ten times as many; a stream too slow to take air down sounds sample for sample the same at
  1x and 10x (steady sounds unchanged).
- The screen at a person's pace: a fizzing beaker's power over its gas's rate, heard a frame at a time for 2 s, is ten
  times 1x's at 10x (`]`) and a tenth at 1/10x (`[`), within 35 %.
- All 36 sound tests pass.

## Left

Past 60x and the slow motion's pitch: the user's choice (q1104).
