# TDD 115: The clock (Stage 115)

## The request

The user, 2026-11-29, after Stage 113: "I want to be able to run experiments at the x600 speed and they should actually
match it ... Can we somehow change the design or assumptions in a way which allows us to significantly increase the
speedup ceiling by orders of magnitude? I want it to fail with x1,000,000 or more, not x600." Their choices: speeds
"Up to 1,000,000x, and also slowdown up to 1,000,000x. Slowdown or speed up as an exponential slider"; the accuracy
contract "converged" (halving every step changes each measured result by less than its instrument's resolution,
conserved quantities exact; the goldens re-recorded once, with the evidence, for approval); and (2026-11-29, my
recommendation) **a hand at work keeps the clock at 1x at most**.

Fixed steps of 1/60 s make a speed compute-bound: 1,000,000x asks a million steps a frame. The design, in three stages:

- **115, the clock** (this stage): the lab counts time in ticks, not steps; everything timed reads the clock, every
  process its step's own length; the slider; a slowed clock's steps the speed's share of 1/60 s. At 1x and faster
  nothing changes: the goldens are unchanged.
- **116, every process at any step length**: each integrated exactly over a long step, what is under a quantum
  carried, a per-step amount made a rate (the tubing session's notes: the closure's floor an eighth of the step, a
  tube's liquid evaporating one bore a step); a test at long steps against each closed form; the convergence check.
- **117, a step chosen by what is happening**: the shortest each changing process allows; cut at events (a timer's
  end, a monitor's threshold, a PWM edge, a scheduled command); a bench at rest to its next event at once; the
  convergence check over every experiment; the goldens re-recorded once.

## The design (GAME_SPEC §3, §13.1)

- **Ticks**: 1/60 µs (`chem::TICKS_PER_SECOND` 6e7). A step of 1/60 s is `STEP_TICKS`, a million; one at a millionth
  of the speed is one tick; an `int64` holds about 4,900 years (42 hours of real time at 1,000,000x).
- **The world's clock**: `World::ticks()`, each step adding `Simulation::step_ticks()` (set by `set_step_ticks`, or by
  `set_step_seconds` rounded); a builder's `set_ticks`, unset the step's whole sixtieths.
- **The lab**: `Lab::set_step_ticks` (not state: no save, digest or copy holds it), `Lab::ticks`; a view's `ticks`.
  Timed by the clock: a timer's preset and what is left, a notice part's hold, a controller's PWM period, phase and on
  time (a step on while its middle is within it: at 1/60 s exactly as before but for a share within 5e-7 of a step's
  half) and how long it is held at a limit, its integral by the step's seconds, a logger's next moment, the detectors'
  quarter-second, every moment written (a notice, a notebook entry, an event: their `ticks` beside their `step`).
  A `wait` is its seconds' nearest whole number of steps, its timeout likewise. Read over the step's own length: a
  turning's decay, what it holds up, a pour's rates, a flame's fade, a thermometer's lag, the flows by process.
- **Saves and digests as before** where the clock is the steps': a time saved as whole sixtieths where it is one,
  else `{"ticks": n}`; a moment's or the world's `ticks` saved only where it is not its step's; the digest takes the
  clock only then.
- **The screen**: the four speed buttons a slider over the same span of the top bar (`speed:<n>` its place of a
  speed), a mark at each power of ten; the frame's step 1/60 s at 1x and faster, else the speed's share of it, the
  owed steps of its length; the top bar's time by the clock (a digit more for each tenfold slowing past a tenth; hours,
  days and years past the first hour); "keeping Nx" in the slider's words.
- **A hand at work** (`Ui::hand_working`: a pour by hand, a plunger's handle held): the clock's speed `min(speed, 1)`,
  "(hand: 1x)" beside the slider; the speed chosen stays chosen.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 115.1 | Spec (§3, §13.1), this TDD | done |
| 115.2 | The core's clock: `World::ticks`, `Simulation::step_ticks` | done |
| 115.3 | The lab by the clock: signals, loggers, detectors, moments, waits, the per-step processes; saves and digests as before | done |
| 115.4 | The screen: the slider, a slowed step, the time shown, a hand at work | done |
| 115.5 | Tests (`test_clock.cpp`, `test_thermal.cpp`'s clock), the goldens unchanged, `make gates` (passed, 2026-11-29: 1,179 entries, ASan+UBSan, the Godot suite, goldens unchanged, the step +0.1 % against main's), the user's sign-off ("LGTM, approved, merge and proceed") | done |

## What was found on the way

- **A conduction's factor was kept for any step's length**: `1 - exp(-G h / C)` cached by its conductance and capacity
  alone, so a lab whose step changed went on with the old step's factor, and one loaded computed the new: their digests
  parted (`clock.1`). Kept now for the length it was for (`test_thermal.cpp`).

## Open

- A control's setting is shown at its step's sixtieths (the debug panel's G1 rows), not by the clock.
- A controller's tuning trial runs two of its copies' seconds a step at any speed (Stage 39): slowed, a trial takes
  more of the lab's time; faster than 1x the lab outruns it as before. Stage 117 will time it by the clock.
- Below what the model resolves, slowed time shows the model as it is: boiling, a vessel's pressures and the fast
  equilibria are instant by design.
