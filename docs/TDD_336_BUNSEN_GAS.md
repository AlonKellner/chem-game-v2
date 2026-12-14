# Stage 336: a Bunsen as strong as a real one

The user, 2026-12-08, at Stage 320's look: the flame does not reach a beaker's bottom on its gauze, so a flame under a
floor cannot be tried. "Add a stronger Bunsen stage." GAME_SPEC §12.5; the roadmap's T-LIQ-6, T-LIQ-11.

## 0. What was there

- The Bunsen's flame was solved at 600 mL/min of methane wide open (Stage 313's design; a classroom's estimate of
  10 mL/s, SERC's efficiency activity). Its burning sheet stood 50 mm high wide open; its inner cone some 15 mm. A
  tripod's gauze stands 55 mm over the burner's top, so the flame only just reached it.
- The gauze's height is a laboratory's: tripods are 150 to 220 mm tall (Rapid's 150 mm, Fisherbrand's 210 mm, Eisco's
  140 to 305 mm), a Bunsen 155 to 160 mm (Karl Hecht's, Marienfeld's). Laboratory manuals set the gauze at or near the
  inner cone's tip, its hottest zone (UW-Madison's general chemistry, LibreTexts). So a real Bunsen's flame reaches well
  past a gauze at that height; this one's did not.
- **The lab's heat is a real Bunsen's already.** The kernel's Bunsen is a reservoir at 1927 C through 0.25 W/K: about
  475 W into a cold vessel wide open. A burner's datasheet gives 95 to 110 L/h of natural gas, 1.2 to 1.5 kW; old
  workshop tests put a Bunsen's heat into water through a gauze at some 25 to 40 % (indicative: the scan is garbled).
  475 W is about 0.4 of a real Bunsen's 1.1 to 1.2 kW. So only the flame drawn is too small; the heat stays.

## 1. The design

- `data/flame.json` `field/bunsen/gas_ml_min`: 600 -> 1750 mL/min (105 L/h, the datasheets' middle: Karl Hecht's 110
  L/h at 1.20 to 1.25 kW, Fisher's 107.5 L/h, Marienfeld's 95 L/h); `bore_mm`: 10 -> 13 (Fisher's opening). The
  stream's primary air and its least (a fifth) as they were. Methane stands in for natural gas (some nine tenths
  methane).
- **What puffs** (the user's choice, 2026-12-08): a rung is drawn puffing where its solved fluctuation's frequency is
  within `cycle_near` (0.3) of its bore's, Cetegen and Ahmed's; its harmonics are what of it repeats, however much of
  it that is. Stage 314's rule (its first three harmonics holding `cycle_least`, 0.8, of the fluctuation) is gone.
- Every Bunsen rung, free and under each floor, solved again by `chem_flamegen`. The light stays calibrated to Stage
  82's cone (its 95th percentile), so the flame is as bright as before and larger.
- The kernel, its heat, every digest, record and session: as they were.

## 2. Tests

- `measured: a Bunsen wide open burns a laboratory burner's gas: some 105 L/h of methane, within the datasheets' 95 to
  110 L/h, its heat a datasheet's 1.2 kW within 15 %` (the stream at its source's conditions: 105 L/h, 1.06 kW).
- Stage 313's: Roper's height and the puffing frequency at the new rungs; the sweeps; Stage 320's floor tests.
- The pictures: `data/plays/floor.json` on the GPU, the flame against the gauze.

## 3. Findings

- **The bore.** At 105 L/h through 10 mm (the first try) the stream leaves at 3.4 m/s: the inner cone stood some 6.5
  cm, the flame 15 to 19 cm to its sheet, and the generator took 9.7 minutes (the open rungs 27,646 steps). Through
  13 mm it leaves at 2.0 m/s: the inner cone some 5 cm, its tip at the gauze; 12,586 steps; the generator 294 s.
- **The flame** (wide open): its sheet 145 mm high, its box 220 mm; a lazy flame's (5 % open) sheet 74 mm. On the screen,
  free, 195 px high at 1x (67.5 before); under a beaker on its gauze 50 px, out to 19 px from its axis (5 free).
- **Its puffs are less regular.** At 600 mL/min every lazy Bunsen rung's first three harmonics held 0.95 to 0.98 of its
  fluctuation. Now: 0.05 open 0.48, 0.15 open 0.85, 0.30 open 0.44, 0.45 open 0.14, 0.60 open 0.43. Stage 314's rule
  would have stilled four of the five. Settled 0.8 s and averaged 1.0 s (2.5 times the solve), 0.30 open held 0.83 and
  0.60 open 0.97, but 0.05 open still 0.25 and 0.45 open 0.57. The user chose the repeating part drawn: every lazy
  rung's frequency is within a quarter of its bore's (9.9 to 13.9 Hz against 13.16), so each puffs, more gently than
  its whole fluctuation would.
- **Roper's height.** The lazy flame's sheet is 31 to 32 % short of Roper's at 0.15 and 0.30 open (Stage 313's
  flames: under a quarter). Settled 0.8 s, 0.30 open is 27 % short: part of it is a taller flame not yet settled in
  0.3 s. The gate is a third (35 %) now.
- **The quench layer is below the solver's cell.** A cell is a sixth of the bore's radius, 1.08 mm now, the layer 0.95
  mm: only the wall's cell is faded (to some 0.6), and the mantle, spread along the floor, is brightest just under it.
  Stage 320's test of the grid's top row held where boxes were 2 to 6 cm high; at 5 to 19 cm a row is deeper than the
  layer. The test holds the fade itself (`quench_share`) now. On the screen the layer is 0.6 px at 1x.
- **On the GPU** (`data/plays/floor.json`, `make pass-cost`). Wide open, the blue cone's tip meets the gauze and the
  mantle fans out under it; at 0.3 open the yellow flame spreads in a band along the gauze. Free, the flame runs past
  the top of the view fitted to the burner. Settled, a frame is as before (7 to 10 ms). After the beaker is set over
  the flame and the view fitted again, the pass takes longer to settle: its first 2 s at 23 ms a frame (19.7 at the
  mean; Stage 320's 10.2), the next 4 s at 9.6 ms, the same twice over. Every history started again costs 26 to 33 ms
  a frame (Stage 320's 19): the larger flame is more pixels to trace before they settle.
- **The free flames' sweeps** stay within 1.4 % a step of the valve and the gap (R-LIQ-8).

## Open

- **A taller flame settles longer.** The solver settles 0.3 s and averages 0.4 s; a 20 cm flame's gas takes some 0.2 s
  to rise through it. Longer (0.8 and 1.0 s) holds the puffs more regular and the heights nearer Roper's, at 2.5 times
  the generator's time (some 12 minutes here). With a cache of the generator's output (T-BURN-0, Stage 480's renumbering), it could.
- **The generator's time**, some 5 minutes, re-solves every flame whenever `flame_field.cpp` changes. A cache keyed by
  the generator and its data, shared by every worktree, is T-BURN-0's.

## What was done

| Phase | What | State |
|---|---|---|
| 1 | The gas and the bore, the ladders solved again, the generator's time (294 s); what puffs | done |
| 2 | Tests; docs (GAME_SPEC §12.5, §20, DATA_SOURCES, sources.json, CHANGELOG; the burners' ideas, `docs/roadmap/BURNERS.md`) | done |
| 3 | The commit gate (passed); the GPU's pictures; the user's look (with Stage 320's) | done: signed off 2026-12-08 |
