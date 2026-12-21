# Stage 635: a flame's rungs solved faster, to the same bits, and keyed by the solver's revision

T-BURN; GAME_SPEC §12.5 "A flame's fields". Asked by the user with question 53 (2026-12-20: "Perhaps we can try to
optimize the flame rendering pipeline while we're at it, it will be worth the effort to save that time"). The inbox
asked for the measurement first: every rung kept within its accuracy against today's solution, measured on a sample.
It took the plan with question 79 (2026-12-20). The plan: no rung changes here, so no rung is solved again; Stage 616b
solves every rung again anyway, so the levers that change a rung wait for it.

| Phase | What | State |
|---|---|---|
| 635.1 | Where a rung's time goes; what each lever does to a rung | done |
| 635.2 | The bit-identical speed-ups and a rung's rows over threads | done |
| 635.3 | The solver's revision in the key; its check (`flame_revision`) and its self-test | done |
| 635.4 | Runners: the same bits and the time saved, on columns of every kind | done |
| 635.5 | Docs, the gate, the sign-off | in progress |

## 1. Where a rung's time goes

A rung is a transient solve of an axisymmetric buoyant jet: it settles for 0.8 s of simulated time, then averages
1.0 s. Its step is the least of the Courant step, 0.2 ms and the explicit diffusion's (Stage 488). The inventory has
83 columns (a burner's parameter: its free rung, then its floors, which need the free rung's height) and 395 rungs.

Profiled by section on a copy of the solver (timers in each phase of a step), single-threaded:

| Rung | Cells | Steps | Step's time | Carries (Z, soot; speeds) | Cosine transform | Viscous | Emission |
|---|---|---|---|---|---|---|---|
| Bunsen 1.0, free | 30 x 288 | 32,355 | 256 s + 26 s | 50 + 49 s | 97 s (34 %) | 35 s | 26 s |
| Spirit 1.0, floor 0.85 | 96 x 65 | 15,099 | 50.5 s + 4.9 s | 12.7 + 12.2 s | 6.6 s | 9.1 s | 4.9 s |

The pressure's Poisson equation is solved directly: a dense cosine transform up the domain (Nr Nz^2 each way), then a
tridiagonal solve across. A portable `pow` is 19 ns (7 % of the Bunsen rung, 15 % of the spirit's). A runner's shard
costs some 20 s besides its work, so packing columns into fewer shards saves under half an hour of the 23 hours a
re-key takes.

**Where the steps are:** 269 of the 395 rungs are steady (no flicker). They hold 23.9 M of the 25.3 M steps (94 %). A
Meker's rungs take 191,270 steps each: their holes' cells are so small that the explicit diffusion's step, 9.4 us,
governs.

## 2. What each lever does to a rung

On the runners (run 50663355669): five heavy columns, each solved four ways:
- base: as today;
- noise: settle 0.81 s, the noise floor, a rung's own variation with when its average starts;
- settle04: settle 0.4 s;
- avg06: average 0.6 s.

Each was compared rung for rung against base, by the relative difference of the box, the flicker, the stoichiometric
height and the soot, and the L1 relative difference of each channel's mean grid and of the waves:

| Column | noise (most) | settle 0.4 (most) | average 0.6 (most) |
|---|---|---|---|
| Bunsen 1.0 (steady) | 0.1 % (hot gas) | hot gas under floors 3.9-6.2 %; else < 0.1 % | hot gas under floors 0.7-2.2 % |
| Meker 1.0 (steady) | 0 | 0 | 0 |
| cartridge 0.75 (steady free; one floor puffs) | waves 20 % (that floor) | waves 42 %; hot gas 1.9 % | waves 14 %; hot gas 1 % |
| Bunsen 0.3 (puffs) | 1.2 % (soot), waves 4.9 % | half width 9 %; mantle 16 %; waves 62 % | mantle 5.8 %; half width 3.4 %; waves 12 % |
| Bunsen more 0.05 (puffs) | soot 36 %, waves 45 % | mantle 83 %, waves 147 % | mantle 97 %, waves 114 % |

So no blanket cut is safe:
- A puffing flame's mean is uncertain by its own noise floor, and a shorter time moves it past that floor.
- A steady flame's hot gas under a floor still drifts: about 2 % between an average ending at 1.4 s and at 1.8 s.

The free Meker rung's fields change by ~1e-5 every 10 ms from 0.35 s on (its jitter), so a steady rung could stop
well before 1.8 s. That lever, a convergence test, is Stage 616b's (§6).

## 3. The speed-ups (the same bits)

`flame_solve.cpp`:
- **The departure points once a step** (`departures`): where each cell's centre came from and goes to, used by the
  carry of the mixture fraction and of the soot alike (each computed them again).
- **The temperatures once a step** (`kelvins`): the viscous terms read each cell's temperature at two faces.
- **The cosine transform** (`forward`, the inverse in `poisson`): two rows and four modes at a time, each mode's sum
  still in j's order, so each cosine row is read once for both rows; the inverse adds four modes to each point in one
  expression, left to right, in k's order as before. Each is 20 % faster alone.
- **A rung's rows over threads** (`Pool`, `Solver::rows`): each row's cells computed by one thread, in the same
  order, so the bits do not depend on the count. Every loop over the rows of a step is split: the carries, the
  diffusion, the soot, the expansion's sponge, the speeds' carries, the viscous terms, the projection's right side and
  its corrections, the transform's rows, its tridiagonal solves (each mode its own), the emission. The pool's threads
  spin a little, then sleep on an atomic wait: a column's floors, solved side by side, do not fight over cores.
  `chem_flamegen` gives each rung its share of the machine (`hardware_concurrency / rungs at once`, 1 to 8): a free
  rung, solved alone before its floors, all of a runner's 4 cores, where it took one and left three idle.

Proven byte for byte on copies of the solver before the change was made: the spirit column (5 rungs) and the free
Bunsen rung, single-threaded and with four threads (`cmp` of the kept rungs).

## 4. The solver's revision in the key

A rung's key was the solver's source text (Stage 481): any edit to `flame_solve.cpp`, even one that kept every bit,
solved all 395 rungs again (23 hours of runners). It is now `flame_field::SOLVER_REVISION`. Revision 1 is the source
digest the rungs were keyed by before, so every key is the same: `chem_flamegen --held` lists the same 395 rungs and
`--missing` none. This change solves no rung again.

What holds the revision to the truth: `test_flame_revision.cpp` (lab_tests, an entry a case, keyed by what it reaches,
so run again wherever the solver's sources change). It solves a sample of every kind of rung again, as
`chem_flamegen` solves it (`flame_sides.hpp` `rung_data`, `rung_stream`, the generator's own), and compares it to the
last bit with the rung the build took (`flame_field::built()`, before `table()` settles its waves):
- a Bunsen's free rung that puffs;
- a Bunsen's rung under its lowest floor, steady;
- a side's rung (its gas apart from its air), under a floor, puffing;
- another make's gas burner (the cartridge's propane), free;
- a Meker's rung under a floor;
- a spirit burner's free rung;
- a spirit burner of another fuel (methanol) under a floor.

A change that moves a rung's bits with the revision unchanged builds from the kept rungs, and these fail. With the
revision changed, every rung is solved again and these pass. Its self-test: a solver changed by a part in a million
million (its gravity) makes a rung that differs, and one bit of one cell moved differs. The weekly uncached run solves
every rung again and holds the kept ones to them, as before.

## 5. Tested and measured

- `test_flame_revision.cpp`: the seven samples hold to the bit; the self-test fires. On this Mac at two threads each:
  18.1, 4.3, 19.7, 4.9, 11.1, 7.8, 0.9 s and the self-test 4.4 s (71 s in all). Keyed by what they reach, they run
  only where the solver changed; the three over 10 s in the land's full gate, the rest in the commit gate too.
- `flamegen_self_test`: another revision solves every rung again, and once kept, none (in place of another source text).
- `flame_fields_self_test`: its store keyed by the solver's sources as before (`SOLVER_SOURCES`).
- On the runners (run 50692663978): 13 columns of every kind (Bunsen, its more and less, Meker, its more, cartridge,
  its less, three spirits, the jet and soot sweeps) solved by the changed generator into an empty cache: all 57 rungs
  they made are byte for byte this Mac's kept ones of the same keys. The five columns of Stage 635.1's base, wall time
  on a 4-core runner:

| Column | base (run 50663355669) | Stage 635 | faster |
|---|---|---|---|
| Bunsen 1.0 | 624 s | 393 s | 1.6x |
| Bunsen 0.3 | 180 s | 95 s | 1.9x |
| Meker 1.0 | 651 s | 309 s | 2.1x |
| cartridge 0.75 | 781 s | 361 s | 2.2x |
| Bunsen more 0.05 | 593 s | 352 s | 1.7x |
| the five | 2829 s | 1510 s | 1.9x |

  The slowest column is now Meker more 0.6 (36 min, five rungs of the Meker's 9.4 us step): 616b's convergence test is
  where it shortens.

## 6. For Stage 616b (asked with question 79; answered)

616b solves every rung again (the narrow floor, the warm floor, the gauze), and adds a convergence test there:
- A steady rung stops settling once every channel changes less than 1e-4 per 10 ms, and averages at least 0.2 s.
- A puffing rung never passes it and keeps today's 1.8 s.
- Floors keep today's times: no drift of the hot gas is accepted.
- Every sampled rung is measured against today's, and the table goes in 616b's TDD.

Expected: the steady free rungs' steps to about a third. Not taken: a fast (FFT) cosine transform: the grids' sizes
(65, 51, 92, ...) are not smooth numbers, and it changes the bits.

## 7. Records

No rung changes, so the flame table the build embeds is the same bytes: no digest, record or session moves.
