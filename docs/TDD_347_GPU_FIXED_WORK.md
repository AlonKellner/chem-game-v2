# TDD 347: the GPU's fixed work, split by pass

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps); the roadmap's T-GPU-5. Stage 311's census (TDD 311 §4 (b),
§5 (2)) found a second cause of frames over 8.33 ms: GPU work the governor's rays do not reach. Stage 312 took the
CPU's part out (TDD 312 §3: no frame of the eight experiments over by the CPU alone); what is left over the budget is
the GPU's. Over the census's 74 experiments (311's, the eight of 312 replaced), 32 % of frames are over and 1 % by
the CPU alone; 16 experiments have most of their frames over, every one of them by the GPU.

This stage times those experiments' census plays pass by pass (`make pass-times`, Stage 272) at the host's rays'
budget and at a quarter, so the work a pass does whatever the rays is told from the rays' own, and takes away what
one pass or feature holds across them.

## 1. Where the GPU's time goes

(The campaign: dumas, mountain, hydrogen_volume, ammine, seed, thermometer, molar_volume, bell_jar, siphon,
mixtures; fizz from TDD 311 §4. Each census play, the governor off, TURNS=1, at 300,000 and 75,000 points.)

## 2. What changed

## 3. The gain

## 4. Tests

## 5. Records

## 6. Open

## 7. Phases

| Phase | What | State |
|---|---|---|
| 347.1 | The GPU-bound experiments timed pass by pass, at the host's rays and a quarter | running |
| 347.2 | The change chosen by what one pass or feature holds across them | |
| 347.3 | The picture held (class A or B, by the change) | |
| 347.4 | The gain: those experiments' census against 312's | |
| 347.5 | The user's look | |
