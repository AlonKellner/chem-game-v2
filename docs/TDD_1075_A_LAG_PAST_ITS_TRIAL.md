# TDD 1075: a lag longer than its trial is tuned as the integrating process it tends to

A controller's tuning (GAME_SPEC §13.3, Stage 26). The inbox's order (2026-12-23, after inbox question 898): Stage 924's
`controller.4` (a flask held at 60 °C) sat on a knife-edge in the tuning, owed to a stage of its own.

## Why

On Stage 924 alone the flask's trial was fitted as a first-order process (tau 580 s, gain 0.0062), where main's was
fitted as an integrator (its ramp). The fit is right either way: the trial saw a lag far longer than itself, which a
ramp and a long first-order process match nearly alike. But the closed loop's time was taken from a span that jumped
with the fit: the trial's length for an integrator, the process's tau for a first-order one. A normal speed's tau_c went
from a quarter of the trial to a quarter of 580 s, the controller some eight times weaker, and the flask, over its
target after a 64 °C overshoot, came back by 61.06 °C at 900 s, not within the degree (the ring losses measured the
same as main's within 15 %: no loss fault).

SIMC's integrating process is its first-order process with tau -> infinity (Skogestad 2003, J. Process Control 13,
291-309, Table 1 note 2, p. 9 of the preprint of 25 June 2002, read): Kc = (1/k) tau / (tau_c + theta) is
1 / (k' (tau_c + theta)) with k' = k / tau. The tuning is continuous between them only if tau_c is.

## The change

- `lab::tuning_span(m, trial_s)` (`control.hpp`): an integrator's span the trial's length; a first-order process's its
  tau, no longer than the trial. `trial_ended` (`lab_controls.cpp`) takes it for the closed loop's time and the
  controller's period.
- A lag within its trial keeps its own span: only a fit whose tau is past its trial is tuned differently.

## Its test (the limit written before its run)

`control: a lag longer than its trial is tuned as the integrating process it tends to, the same gains whichever it is
fitted as (Stage 1075)` (`test_control.cpp`): delays 0.5, 2 and 10 s, lags 150, 580 and 5000 s against a 120 s trial,
each speed: the first-order fit's Kc equal to the integrator's of slope k / tau to 1e-9, its Ti the integrator's or its
tau, the lesser; a 40 s lag keeps 40 s.

## What it does now

`lab_tests.control` and `lab_tests.controller` pass on main (run 51448162425) and on Stage 924 with it merged
(run 51448172132), `controller.4` among them.

## Records

No experiment holds a controller (none in `data/` or `bench/`), so no record moves; its gate's golden check says so.
