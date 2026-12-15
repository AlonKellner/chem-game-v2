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
- **Roper's height is a luminous height.** Sunderland, Mendelson, Yuan and Urban (Combust. Flame 116, 376, 1999)
  measured where the stoichiometric sheet (its peak blue light) crosses the axis in buoyant, attached, unflickering
  jets: methane's L = 0.129 d Re (Table 2), where Roper's correlation, fitted to luminous heights, gives 0.178. A
  flame's stoichiometric height is some 0.73 of Roper's (luminous heights exceed stoichiometric ones by 10 to 60 %,
  their refs 15, 21), and the solver's heights are its stoichiometric one: the Bunsen's lazy rungs at 0.68 to 0.84 of
  Roper's are where a measured flame is. The gap was never the solver's; a cooler flame would move it away from the
  measurement. (Roper's model matches their buoyant lengths with a diffusion temperature of 2190 K: the adiabatic one,
  as the solver's.)
- Cost: base 6.3 CPU-min (its longest rung 1.4 min), 8 cells 15.6 (3.2), the longer average 33.2 (3.1).

Second run (run/stage-488/1c9a92d4c, 139 min; the combined variants):

| Rung | 6 cells, 0.8 + 1.0 s: short | held | 8 cells, 0.8 + 1.0 s: short | held | 10 cells, 0.8 + 1.0 s: short | held |
|---|---|---|---|---|---|---|
| Bunsen 0.05 | 23 % | 0.10 at 21 Hz | 23 % | steady | 21 % | 0.92 |
| Bunsen 0.15 | 31 % | 0.96 | 31 % | 0.92 | 31 % | 0.87 |
| Bunsen 0.30 | 27 % | 0.96 | 23 % | 0.73 | 20 % | 0.20 |
| Bunsen 0.45 | 20 % | 0.57 | 22 % | 0.30 | 11 % | 0.42 |
| Bunsen 0.60 | 13 % | 0.98 | 3 % | 0.57 | 4 % | 0.29 |
| spirit 0.30 to 1.35 | 0 to 39 % | steady or noise | -15 to 37 % | noise | -17 to 36 % | noise |
| CPU (longest rung) | 16.4 min (4.4) | | 39.8 (10.6) | | 73.9 (17.0) | |

- **A lazy flame's puffs are chaotic, not under-resolved.** A finer grid makes them no more regular (10 cells: 0.30
  open holds 0.20); a longer average makes the cycle's estimate steadier. Six cells, settled 0.8 s and averaged 1.0 s,
  hold 0.57 to 0.98 of four of the five lazy rungs' fluctuation.
- ~~The spirit burner's flame is steady.~~ Averaged 1.0 s it showed no cycle, but that was the unstable step below:
  stable, its tall flames do cycle.

- **The solver's step was past its diffusion's stable limit on a small bore.** Its first jets (3.3 mm, six cells a
  radius: 0.28 mm cells) filled their domain, 79 mm, with 66 to 72 Hz noise. Z, u and w are diffused explicitly, and
  the step was the flow's alone (1.5 cells of its fastest, at most 0.2 ms): at the flame's sheet methane's
  diffusivity grows as T^1.7 to 6.6e-4 m^2/s, stable to h^2/4D = 29 us, and the step was 64 us. The Bunsen's 1.1 mm
  cells are stable to 0.44 ms, past the 0.2 ms cap: its rungs are as they were. The spirit burner's 0.5 mm cells were
  stable to 0.13 ms (air's viscosity at 2196 K) and stepped 0.16 ms: its "noise" was this. The step is now held to
  0.9 h^2 / 4 of the greater of the two at the stream's adiabatic temperature.

Third run (run/stage-488/5ee2dd55c, the step held stable; 14.8 min on 14 runners):

- **The jets agree with the measurement:** 13.2 mm at 1 mg/s (Sunderland's 14.8: 11 % short), 48.4 mm at 3 mg/s
  (44.5: 9 % long), both steady, as theirs. The solver's slope over the threefold flow is 1.18; theirs 1.09.
- **The spirit burner's tall flames cycle:** 0.65, 1.00, 1.35 at 12.4, 12.8, 10.9 Hz, their first three harmonics
  holding 0.88, 0.99, 0.92. Below Cetegen and Ahmed's 19 Hz for its 6 mm wick (the correlation's diameters are larger),
  so the old rule (within 0.3 of it) would draw them still. Its smallest (0.30) is steady.
- **The Bunsen** is as the study's 6-cell run, bit for bit where its rungs were stable: its 1.1 mm cells were never
  past the limit.
- **The nearly closed Bunsen read 21 Hz** with 0.25 held, while its own floors puffed at 12 Hz holding 0.95: its
  light's mean crossings counted a strong second harmonic's. A rise is now counted only after the light has dipped
  half its deviation under its mean: 10.9 Hz, holding 0.84 (0.45 open: 11.0 Hz, 0.47, was 12.0 and 0.57).

Fourth run (run/stage-488/bbe331bfb, the cycle counted after a dip; 65 min on 14 runners, the ladders and jets kept):

- **The Bunsen puffs at 10.3 to 14.5 Hz** wherever its valve is under 0.75 (its free rungs' mean, 11.5 Hz: Cetegen and Ahmed's
  13.2 for its 13 mm bore, within 30 %), its first three harmonics holding 0.47 to 0.98; one floor rung (0.15 over
  the floor at 0.45: 23.1 Hz, 0.24 held) is drawn still. From 0.75 open it is steady: the stiff inner cone.
- **The spirit burner** as the third run: 0.30 steady, its taller flames at 10.9 to 12.8 Hz (drawn at their mean).
- **The jets** as the third run: 13.2 and 48.4 mm, steady.

On the GPU (phase 3):

- **O4** (`make screenshots`): 15 shots, 18 pixels visibly off against the truth (bench/o4 records 38): within the
  record.
- **The pass's cost** (`make pass-times PLAY=data/plays/spirit.json BASE=main TURNS=2`, each pass ended and waited
  for): settled 4.25 -> 3.67 ms (overlap), the flame 5.03 -> 4.92 (its turns 4.97..5.03 against 4.09..4.92), the
  restart 13.31 -> 13.34 (overlap). The spirit burner's flame now moves and costs nothing measurable: its few pixels
  read three harmonics as the Bunsen's do.
- **The drawn grid** is kept (phase 2): the solve's heights moved by a few per cent, the 16 x 48 grid draws them.

## 3. The design

- `data/flame.json` "field": settled 0.8 s, averaged 1.0 s; six cells a bore's radius kept. The ladders solved on
  the runners (`make flame-fields`, Stage 481).
- `"checks"`: two jets of methane at Sunderland et al.'s conditions (3.3 mm, 1 and 3 mg/s; Re 35 and 105), solved by
  `chem_flamegen` with the ladders and kept in the same cache (`flame_solve::jet`), read by `flame_field::checks()`:
  `measured: a jet of methane's flame is as high as Sunderland et al. measured its stoichiometric height` holds each
  within 15 % (their coefficient's 95 % interval, 4.7 %, their lengths' 5 %, and the unity slope fitted where their
  own was 1.09: 5 % either side over the threefold flow).
- **A cycle is what repeats, wherever it is.** The solver keeps a cycle wherever it finds one (a rise counted after a
  dip); the reader (`flame_field::puffs`) draws a rung puffing where its first three harmonics hold `cycle_held`
  (0.4) of its fluctuation, and each burner at the mean of its puffing free rungs' frequencies to a 64th of a hertz
  (`flicker_hz`; its bore's, Cetegen and Ahmed's, where none puffs). `cycle_near` is gone. The Bunsen's rate is
  held within 30 % of the correlation; the spirit burner's is the solver's alone (Open).
- The solver's step: also at most 0.9 h^2 / 4 of the greater of its diffusivity and viscosity at its adiabatic
  temperature.
- The Roper test's bounds: the Bunsen's lazy rungs against 0.73 of Roper's (the stoichiometric share) within a
  quarter; the spirit burner's wick is not a round jet, its bound kept.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 0 | The study: the solver's settings against Roper's height, the puffs' regularity, the spirit's flicker, the cost | done |
| 1 | The settings chosen; Sunderland's jets; the ladders solved on the runners (`make flame-fields`); the tests' bounds tightened | done |
| 2 | The drawn grid, if the pictures want it | kept: not wanted |
| 3 | The GPU's pictures, O4 and the pass's cost; docs; the commit gate; the user's look | done (signed off 2026-12-15) |

## Open
