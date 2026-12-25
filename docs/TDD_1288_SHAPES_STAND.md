# TDD 1288: a layer's shapes stand through a move of its solids alone

The inbox, q1277 (2026-12-25): pay back first the three rotor experiments' pace debts that Stage 1041 left
(request 1227 accepted them as ceilings): spin_law 1.41x, sedimentation_velocity 1.39x, settle_or_spin 1.30x.
Speed's session. No behaviour of the lab changes; every record stays as it was, bit for bit.

## What 1041 added (spin_law, profiled whole, against its parent 261f891cd)

The run took 52 % longer. Nearly all of it is in two places:

| where | share of the old run |
|---|---|
| `Simulation::stratify` → `carry_profiles`: the Galerkin step, the exponents | +33 % |
| the lab's `floored_of` → `graded_of` → `Simulation::band` / `floor_density` → `density_at` → `profile` → `shapes_of` | +35 % |

`shapes_of` is a memo for each tick and each revision of the layer. A spin_law run makes the shapes 217,000 times:
- 114,000 for a new tick;
- 103,000 within one tick, because the layer's revision moved.

Every one of the 103,000 had moved its matter. The layer's liquid (no solid, gas or wall) was the same in all of them. In 97,500 its temperature, place and head were the same too: only its solids had moved, as the lab's settling moves a pile between ticks.

## The change

`Shapes` keeps what it was made of:
- the layer's liquid amounts;
- all it held (the sum the composition keys use for their part in 1e5);
- its temperature, its place (depth, top depth, top height, widening) and its head.

When the revision has moved but nothing else has, in the same tick, field and height, `shapes_stand` keeps the shapes. The condition: the liquid is the same and no species of it crosses the composition keys' part in 1e5 of all it holds. A one-cell column is its own top, so its top revision moves with it and is passed over the same way. A layer's `Densities` keeps the `made` of the shapes it was read from, and stands while they stand: what it reads is the liquid alone.

The part in 1e5 matters. The first trial, without it, made 5,125 of spin_law's 97,500 reused shapes differ from those made again, by up to 9e-6. The reason: a settled pile changes all the layer holds, which moves a trace across the keys' cut.

## How it was checked

A checking build made the shapes again at every reuse and compared them, bit for bit. It compared:
- each species' profile at 17 heights;
- the solvent's at every height read;
- `filled`, the solvent and the modes with their scales.

| experiment | reuses | the same | apart |
|---|---|---|---|
| spin_law | 92,327 | 92,327 | 0 |
| settle_or_spin | 5,226 | 5,226 | 0 |
| sedimentation_velocity | 0 | — | — |

`chem_tool verify ID --check bench/verify` passes for spin_law, settle_or_spin, sedimentation_velocity, sedimentation_equilibrium, spin_a_solution, isopycnic, ethanol_rises, emulsion and soap.

## The pace (worst sample, instructions; this Mac)

| experiment | before 1041 | main (1041) | 1288 |
|---|---|---|---|
| spin_law | 365 M | 516 M | 484 M |
| sedimentation_velocity | 164 M | 228 M | 228 M |
| settle_or_spin | 539 M | 701 M | 692 M |

A part paid back. The rest, as profiled:
- **spin_law:** a shapes build for each tick of each layer. The dilute series' age is the tick's, so a new tick needs new shapes.
- **sedimentation_velocity:** the Galerkin step each step, and the view's `fronts_into` at 96 heights, each with the solvent's `fill_room`. The shapes are new each tick, so its cache by height is read once.
- **settle_or_spin:** the same two.

Neither can be made cheaper bit for bit by a memo. Any further gain changes numbers, for example fewer heights for the view's fronts, or a series carried in time. Those go to the inbox as a question.
