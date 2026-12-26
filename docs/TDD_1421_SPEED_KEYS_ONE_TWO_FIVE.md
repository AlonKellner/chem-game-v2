# Stage 1421: the clock's keys step 1, 2, 5 a decade

GAME_SPEC §13.1 (the clock's speed), §13.22 (the lab's sound). The user's yes to q1415's third part (Stage 1359's
sign-off, 2026-12-25):
- The keys jumped 1x to 10x.
- At 10x the lab's own sound is already gone; only the cue is left.
- So the tape (its pitch the speed's, its loudness falling on a log scale) was heard only from the slider.
- Now the keys step through 2x and 5x as well: up 2x and 5x, down 1/2x and 1/5x.

## The change

`ui_impl.hpp`'s `speed_key_stop(speed, way)`: the next of 1, 2 and 5 times a power of ten above the speed (`way` 1) or
below it (-1), within the slider's ends (1e-6 to 1e6). `Ui::Impl::step_speed` takes it, held to the file's
`speed_most` as before (Stage 214).
- The slider's own stops (each power of ten, 60x and 600x) are unchanged: a click at 60x is 60x. From there the keys
  go to the 1-2-5 stop beside it, 100x up or 50x down.
- The keys stay `]`, `+`, `=` (up) and `[`, `-` (down), while nothing is typed.
- The speed slider's own arrow (`ui_a11y.cpp`: Tab to the clock, the right arrow) keeps the slider's stops. They are
  `speed_slider_stop`'s, Stage 174's as they were, and pressed as a pointer would press the track there, as every
  other slider's arrow is. Before, it typed `=` and took the keys' stops. The first gate (41d306506) found it:
  - `data/plays/keyboard.json` hurries the fizz "ten times as fast" by that arrow;
  - `verify_keys.ethanol_rises` plays its experiment by the keyboard.
  Each went 2x, not 10x. A slider's arrow steps the slider; the keys are the clock's own.

## Tests

- `test_ui.cpp`, "a person steps the clock by its keys at their own pace, 1, 2, 5 a decade" (Stage 1421):
  - A key every 1.2 s: 2x, 5x, 10x, 20x, 50x, 100x.
  - Then down to 1/20x; the label at each stop.
  - From the slider's 60x, the next key up is 100x and down 50x.
- `test_ui.cpp`, Stage 174's hand at 1x and 1/100x: its keys walk the new stops (six down, nine up).
- `test_sound.cpp`, Stage 1359's person-paced fizz:
  - A key a second, 1x → 2x → 5x → 10x. Each is heard and each is softer than the one before: 2x 3.3 dB under 1x,
    5x 10.3, 10x 13.6. 2x is still the lab's own sound (over a quarter of 1x's power).
  - Back to 1x and to 1/10x by three keys a sixth of a second apart.
- `test_a11y.cpp`'s keyboard play (Stage 262) and `verify ethanol_rises --modes keys`: as they were (10x by the arrow).
- `test_a11y_colour.cpp`'s Stage 273 (a focused reading said once it has held a second): its two `=` now settle on 5x,
  through 2x. It hears "5x" as a whole word, not the 5x of "0.5x" or "25x", and never the 2x it passed. The train
  f36ff34f7 found it (Watch, after the sign-off; 1421's own gate had left it out). The other tests that press the
  speed's keys either hold no stop (`test_threaded.cpp`, both sides pressing alike) or are named here.
- `test_limits.cpp`'s Stage 214 (speed_most 10: `]` holds at 10x, `[` goes under it) passes as it was.

## Records

None moves. No play in `data/plays` and no session in `data/sessions` presses the speed keys. `test_screen_replay.cpp`
presses `=` once, mid-pour: the run now goes 2x where it went 10x (a test, no record).
