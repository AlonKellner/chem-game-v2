# TDD 998: the air beside a boil held by the gas's measure (Stage 998)

The cost stage the user set at inbox requests 653 and 675 (the step guide chasing a swept-out gas), built as Stage 983 on
Stage 946 and moved onto main as this stage (Watch, 2026-12-23: vapour's worst minute at 100x, 88.1 M instructions
against its allowance of 89.8 M, held Stage 827's train). Inbox request 678: A, the general fix.

| Phase | What | Status |
|---|---|---|
| 998.1 | Where the steps go: mountain's and vapour's worst minutes at 100x held by "beaker nitrogen" and "flask nitrogen" | Done |
| 998.2 | The exact washout tried, and dropped (below) | Done |
| 998.3 | Beside a vapour over its own liquid that is most of its cell's gas, another gas is held by the gas's measure, not its own | Done |
| 998.4 | Its paces and records on main | Done |

## The cause

A boil sweeps a vessel's air out by its mouth. The guide (Stage 195) held each gas's fraction to `GUIDE_GAS` (6 %) of
itself a step until it fell under a trace (Stage 342, 1e-4 of the gas): some 150 steps from 78 % to the trace, however
fast the boil, so a harder boil (Stages 924, 946) packed them into fewer frames.

## The washout, tried and dropped

The settling expels a share s of a vessel's mixed gas (`Simulation::fill`, `equalize`): of a gas the step did not make, n s
leaves, a backward step (1 / (1 + f) of it stays, f = s / (1 - s), where e^-f does). Built exactly (the gas the step grew
the most giving back what the others' n (1 - e^-f) took past the share) it broke P1 and V1: the headspace holds its liquid
water, its steam at its saturation set again by its equilibria every step, so what the sweep left past saturation
condensed and drew the air back. The air's fraction is not integrated at all: it is one less the vapour's saturation share
at the cell's temperature. Integrating it exactly adds nothing (the inbox, 2026-12-23): do not try it again.

## The change

`Simulation::guide_after`: in a vessel open to its parent whose gas is most a vapour of a liquid in the cell itself (a
boil), another gas's fraction is held to `gas` of the whole gas a step, not of itself: the vapour's equilibria set it each
step, and the guide's kelvin holds the temperature that sets it. A vapour that is less than half the gas (a dish's
dehydration's steam: hydrate) leaves the air held of itself, as before.

## What it does now

On main, at 100x: mountain all_steps 74, most 14 (its record 83, 19); vapour most 22, work_most 48.3 M instructions (its
allowance 89.8 M); boiling_point 166 / 15, as before.

## Records

(Corrected by Stage 946, 2026-12-23: run 51388274936 stopped in its build and compared no golden record.) Watch's run
51393235466 found three moved, made again on the runners and listed for the user (inbox request 705, A): quota (451
readings, at most 2.58 of their resolution: step 7 "Boil it down", a warning at step 8 at 663.9 s where it was 666.5 s),
vacuum (169, 6.34: step 4 "Boil the air out", its water 63 mg lighter) and vapour (78, 6.34: its flask's water 53 mg
lighter): the air beside a boil held to the whole gas's measure lets the boil sweep it out a little faster. The rest the
same; the sessions move. Made again here (`make sessions`): pressure (23 lines beyond their resolution, listed for the user:
1340 steps for 1472, its bottle bursting at 1289.4 s and 405 kPa where it did at 1288.7 s and 403 kPa) and demo (7107
steps for 7182; its strain warning at 1793.5 s, 51 %).
