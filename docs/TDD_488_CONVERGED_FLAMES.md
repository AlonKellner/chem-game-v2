# TDD 488: converged flames (Stage 488)

T-BURN-1 (`docs/roadmap/BURNERS.md` §6.2; R-BURN-1, R-LIQ-6; the user, 2026-12-14: "land it and start T-BURN-1").
A change of the picture: no reading of an instrument moves (the flame's fields are the picture's alone; the lab's heat
is the kernel's).

## 0. What was there

- The flame's solver (`flame_solve.cpp`, Stage 481) runs at six cells a bore's radius, settles 0.3 s and averages
  0.4 s (`data/flame.json` "field": `cells`, `settle_s`, `average_s`).
- Its Open items (TDD 313, 314, 336):
  - the Bunsen's lazy flames are 12 to 32 % short of Roper's height, the spirit burner's up to 38 % (the gate
    allows a third and two fifths: `test_flame_field.cpp`);
  - a lazy Bunsen's puffs are irregular: its first three harmonics hold 0.14 to 0.85 of its fluctuation (0.95 at 600
    mL/min, before Stage 336's larger flame); settled 0.8 s and averaged 1.0 s, 0.30 open held 0.83, 0.60 open 0.97;
  - the spirit burner's flame stands still: its fluctuation is the solver's noise at six cells, not a cycle at its
    bore's frequency.
- The drawn grid is 16 across by 48 up for every flame: a Bunsen's free flame at 1x is 195 px high, some 4 px a row.
  The size is a constant of the shader (`FIELD_X`, `FIELD_Z`), the steam cloud's fields (`cloud.cpp`), the flat tier
  and the reference.

## 1. Phase 0: the study

`tools/flame_study.py` solves every free rung for each variant of the solver's settings on the runners (a rung a
shard; `chem_flamegen` now says each solved rung's time and Roper's height for its stream) and tabulates each rung's
height on its axis against Roper's, its puffing frequency and what its first harmonics hold, its steps and seconds.

Variants: base (6 cells, 0.3 + 0.4 s); 8 cells; 0.8 + 1.0 s; 8 cells and 0.8 + 1.0 s; 10 cells and 0.8 + 1.0 s.

## 2. Findings

First run (run/stage-488/d8fa4b453, 82 min on 20 runners; its combined variants lost: `remote.py` splits items on
commas, so a variant's keys are now joined by `+`). Each rung's stoichiometric height on its axis (the time average's)
against Roper's, and what the first eight harmonics of its light hold of its fluctuation:

| Rung | base: short | base: held | 8 cells: short | 8 cells: held | 0.3 + 1.0 s: short | 0.3 + 1.0 s: held |
|---|---|---|---|---|---|---|
| Bunsen 0.05 | 19 % | 0.10 | 20 % | 0.85 | 22 % | 0.16 |
| Bunsen 0.15 | 31 % | 0.96 | 31 % | 0.93 | 30 % | 0.96 |
| Bunsen 0.30 | 32 % | 0.47 | 32 % | 0.73 | 29 % | 0.56 |
| Bunsen 0.45 | 25 % | 0.18 | 24 % | 0.29 | 22 % | 0.23 |
| Bunsen 0.60 | 16 % | 0.44 | 12 % | 0.18 | 15 % | 0.70 |
| spirit 0.30 | 0 % | (noise) | -15 % | (noise) | 0 % | (noise) |
| spirit 0.65 | 34 % | (noise) | 27 % | (noise) | 34 % | (noise) |
| spirit 1.00 | 38 % | 0.10 | 35 % | (noise) | 38 % | 0.01 |
| spirit 1.35 | 39 % | 0.61 at 15.5 Hz | 37 % | 0.69 at 10.6 Hz | 39 % | 0.61 at 12.9 Hz |

- **The height is not the grid's.** A finer grid moves the shortfall by a few per cent at most: the solver is
  converged in height at six cells, and its flames are short of Roper's for a reason of its model.
- **The puffs are the grid's and the average's.** Eight cells make three of five lazy rungs more regular (0.05: 0.10
  to 0.85), a longer average two; neither alone makes every rung regular.
- **The spirit burner's tall flame does cycle**, at 11 to 16 Hz, not Cetegen and Ahmed's 19 Hz for its 6 mm wick:
  outside `cycle_near` (0.3) of it, so it is drawn still. Its smaller flames are steady, as a real small wick flame
  in still air is.
- **A cooler flame is a taller one.** With the stream's peak temperature lowered by a tenth (methane 2226 to 2000 K,
  ethanol 2196 to 1970 K, as a flame's radiation would; run/stage-488/b466a190b) the Bunsen's lazy rungs are 11 to
  27 % short (were 16 to 32), the spirit burner's -5 to 35 % (were 0 to 39): the diffusivity grows as T^1.7, so the
  Burke and Schumann adiabatic temperature over-diffuses the flame. It is part of the gap, not all of it. Bunsen 0.05
  held 0.97 there: the lazy flames' regularity is chaotic in every setting.
- Cost: base 6.3 CPU-min (its longest rung 1.4 min), 8 cells 15.6 (3.2), the longer average 33.2 (3.1).

## 3. The design

## 4. Phases

| Phase | What | State |
|---|---|---|
| 0 | The study: the solver's settings against Roper's height, the puffs' regularity, the spirit's flicker, the cost | running |
| 1 | The settings chosen; the ladders solved on the runners (`make flame-fields`); the tests' bounds tightened | |
| 2 | The drawn grid, if the pictures want it | |
| 3 | The GPU's pictures, O4 and the pass's cost; docs; the commit gate; the user's look | |

## Open
