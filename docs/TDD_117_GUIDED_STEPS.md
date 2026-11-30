# TDD 117: The step's length chosen by what is happening (Stage 117)

## The request

The last of three stages toward the user's speeds (2026-11-29: 600x truly, a ceiling of 1,000,000x or more, slowed to
a millionth; the contract "converged": what an instrument reads at long steps is what it reads at short ones, within
its resolution, conserved quantities exact). Stage 115 gave the lab a clock in ticks and steps of any length; Stage
116 made every process consistent at any length; this stage chooses the length, so that a fast clock is bound by what
happens, not by its speed, and the goldens are re-recorded once (with the user's approval).

## The design (GAME_SPEC §3, The step's length)

- **The guide** (`Simulation::set_guiding`, `changed`): each step measures what it changed against what a step may:
  each cell's temperature (0.5 K), each species' amount (2 % of the larger of it before and after; an amount under a
  millionth of the cell's matter, or under 1000 quanta, held to that instead), and the heat a phase change or a
  reaction hid (what the heat conducted in and the work done would have made of the cell's temperature, against what
  it became: 0.03 K). Every process acts through `transfer` and `transform`, so what a cell became is every process's
  doing: no process has a limit of its own to keep.
- **The next step** (the lab's `guide`): the last's, scaled to bring the largest share to 0.8 of its limit: twice at
  most, a quarter at least; a step cut short (by an event, a span's end) grows it no more; 1/240 s the least (the
  contract's short steps), a day the most. State: a save holds it, the digest takes it (both as before at 1/60 s). A
  command that changes the lab (its digest) takes it back to 1/60 s.
- **Each step** (`Lab::run`): the shortest of the guide's, the next event's (a timer's zero, a notice part's hold's
  end, a controller's PWM edge, a logger's moment), a hand's (1/60 s while one pours) and the span's (a frame's span
  at its speed, what is left of a wait). A wait, a `wait_until`, the screen's frame: in guided steps. `Lab::advance`
  keeps whole steps of a set length (the tests', `chem_tool converge`'s fixed lengths).
- **The screen** (`ui.cpp`): the frame's span at its speed, in guided steps no longer than a frame's span (1/60 s at
  1x; slowed, the speed's share); under the host's budget, pieces of as many of the guide's steps as the time left
  holds; what is left owed, a frame's worth at most.

## What was found

- **The heat a phase change hides.** A first guide (temperatures and amounts alone) took the freezing bath (salt on
  ice) in steps of 20 to 40 s at the end, each within its limits, and left 1.2 g more ice than at 1/120 s (123
  resolutions): over a long step the heat solve, blind to the melting, warms the bath and so lets less heat in; the
  melting takes the bath back to its freezing point, so its temperature shows nothing. The heat conducted in over the
  cell's capacity, against its temperature's change, is what the phase change hid; held to 0.03 K, 0.8 resolutions
  in 2,120 steps (151,201 at 1/120 s). A limit on the conducted heat alone did as well, but held a flask warming over
  a burner to steps of hundredths of a second.

- **A wall's temperature needs no limit.** A flask over the burner a minute took 1,798 steps: its glass floor, a thin
  cell over the flame, warms tens of kelvin a second. A cell whose matter did not change holds only heat, the
  network's, solved over the step (§5, Stage 116): its temperature is limited only where its matter changed too (310
  steps, 0.33 resolutions).
- **The hidden heat against what drives it.** The heat a phase change hides misjudges what flows over the step by
  about what was hidden over twice the difference driving the flow: a fixed 0.03 K held a condenser and a boiling
  flask to steps of 1/240 s (the demo: 109,159 steps, two thirds of them there). The limit is the larger of 0.03 K
  and a share of that difference (the heat conducted in over the step and the cell's conductances).
- **A drain's every-step liquid.** A condenser's outlet takes all its liquid each step: what it holds as a step ends
  is that step's condensate, a share of the step's length, so each lengthening of the step changed it in proportion
  and the guide took the step back (48,542 of the demo's steps). Its liquid is no change of its state: not counted.
- **A precipitate nucleating from a solute the equilibria refill.** The copper cycle's copper oxide grows from
  Cu(OH)4 2-, which the fast equilibria refill from the solid hydroxide at each step's end; its nucleation asks a
  quantum of the solid for each nucleus (10^9 a step), far more than the cell holds, so each step takes all there is.
  Its conversion went as the inverse of the step (40 s into the heating: 6.3, 3.2 and 1.7 mg of oxide at 1/120, 1/60
  and 1/30 s): no limit as the step shortens, and Stage 92 calibrated its pace at 1/60 s. A rated reaction that
  asked more than twice what its cell held keeps the next step to 1/60 s (Open). Running it again after the cell's
  equilibria within the step (in rounds) was tried: it only converges to an instant conversion.
- **Signals a step later.** A signal reads its inputs as the step before left them, so after a timer's zero an alarm
  rang a whole guided step late: a change of any signal part's output takes the guide to 1/60 s.
- **A column's layers are one.** A split vessel's thin layers swap a trace solute among themselves a large share a
  step at any length (282,835 steps, slower than at 1/120 s). Their amounts are summed for the guide, each column's
  (each side's) apart and its top apart: what moves among them is the column's own solve, which Stage 116 showed
  converged at long steps (420 steps, within a resolution). Summed across both sides it hid the sides' joining (8.5
  resolutions).
- **Slivers.** A step cut to a span's end or an event left a few ticks over; a step that short moved no quantum of
  water from a boiling flask, and the flask read as not boiling. A step stretches to its limit when less than 1/240 s
  would be left, and a threshold's cut is no shorter.
- **A tubing taken off with gas in a span** (Stage 97's, found by guided steps that left a trace of steam in the
  siphon): the liquid went with its enthalpy and left the gas what remained, but a sealed span's energy holds the
  room's pressure over its void, which grew by the liquid's volume: the gas held no energy a gas can (T3). It is
  given the room's work on its grown void from the mains.
- **Times by the clock.** `chem_tool run` printed a notice's and a command's moment as its step over 60, and the
  readout a control's: by the clock now (`cg_lab_ticks`, `ControlSetting::ticks`).
- **A hand's pours drawn again.** A pour "about" an amount misses by up to a tenth, drawn by the step it is made at;
  the steps are others, so the draws are: the activity series' tubes, held to above 4.5 mL of 5, got 4.54 and fell
  short by evaporation. Their checks: above 4 mL.
- **D1 and the frames.** A frame's span cutting its last step made the steps depend on where the frames fell: the
  frames take whole guided steps (`RunOptions::whole`), what one overran owed back at its speed, so a run in frames
  is the run straight through, digest for digest.
- **The tests' waits by steps.** The pupil's waits were limited by steps (seconds x 60): with guided steps a wait that
  never completes ran for hours (21 minutes a test). They are limited by the clock; its free runs' frames a third of
  a second (twenty seconds at 60x, as a frame's 1,200 steps were). The copper cycle's acid check (above 50 mL after
  10 mL on about 40) had a millilitre's margin at 1/60 s: 45.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 117.1 | The guide in the core; `Lab::run`, events, the hand; waits guided; the guide saved and digested | done |
| 117.2 | The screen's frame in guided runs | done |
| 117.3 | The limits calibrated on every converge scenario (`chem_tool converge SESSION 1/120 0`) | done |
| 117.4 | Tests: guided runs, events, a command, D2; the gate's guided `converge` cases; M4 and its self-test | done |
| 117.5 | The lab tests and sessions under guided waits; the goldens re-recorded with the user's approval (2026-11-30) | done |
| 117.6 | Spec, CHANGELOG, ARCHITECTURE; the commit gate and `make pre-land` | done |

## The map at the close

Each converge scenario in guided steps against its run at 1/120 s: the largest difference after any command, in
instruments' resolutions (the heating curve's own spread between neighbouring short steps is 20), and the steps.

| Scenario | guided | steps | at 1/120 s |
|---|---|---|---|
| demo | 0.61 | 53,538 | 432,201 |
| heating_curve | 7.9 | 1,793 | 302,400 |
| solution_heat | 0.04 | 930 | 90,001 |
| rate | 0.05 | 429 | 151,200 |
| seed | 0.30 | 328 | 302,401 |
| freezing_point | 0.38 | 1,413 | 151,201 |
| lechatelier | 0.37 | 217 | 39,630 |
| iodine_clock | 0.05 | 613 | 44,416 |
| sides | 0.75 | 420 | 295,200 |
| hydrogen_volume | 0.12 | 2,459 | 147,601 |
| syringes | 0.04 | 133 | 19,200 |

The sessions: the demo in 28,425 steps (820,772 at 1/60 s), the pressure session in 1,893 (115,426); an hour of a
bench at rest in 88 (216,000).

## Open

- **Nucleation a quantum a nucleus** (Stage 92's copper oxide from base; the demo's crystallisations hold the guide
  the same way): a nucleus of 1e-12 mol is far larger than a real one, so a burst of nuclei asks more than the cell
  holds and the rate is a step's. Held to steps of 1/60 s, at which it was calibrated; its fix (a nucleus's own size)
  changes the model and its calibration: the user's decision.
