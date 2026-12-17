# TDD 561: two sealed vessels at one pressure

GAME_SPEC §6 (Sealed vessels), §10 (Volumes that mix). After alum (Stage 555), the next slowest experiments were profiled. No
behaviour changes: every digest is as it was.

## 1. Where the time goes

| Experiment | Its slowest stretch | What it does there |
|---|---|---|
| ammine | drying on the suction, 384 steps | spread: the lab's own work 26 %, settling 30 %; its steps held by hidden heat |
| bell_jar | the water boils and cools, 381 steps | 83 % settling: bringing beaker and jar to one pressure 37 %, the equilibria of each 46 % |
| torricelli | taking the air away, 276 steps | the closure 43 %, settling 38 % |
| activity_series | a metal in each, 465 steps | spread; its steps held by hidden heat |

The sealed pair is the one with waste in it. `equalize` halved the share of gas to run down to a quantum, some thirty times, and
each time worked out both cells' thermal state; a fifth of the whole run went on the volume of mixing of a solution that does
not change while gas runs.

## 2. The changes

1. **`equalize`**: the gap between the two pressures falls as the share grows, nearly in a straight line. Secants between the
   ends find where it turns, with a measure two quanta to either side. The halvings then go as they went, taking a middle's
   sign from what is known and measuring only what lies between: the same share, to its last bit.
2. **`volume_of_kept`**: the electrolyte's volume of mixing kept for eight mixtures, as Stage 383 keeps its excess: a function
   of the table, the solvent and the particles alone.

## 3. What it gives

Instructions, 1e9, the state's digest the same in each:

| Experiment | Stage 555 | Both changes |
|---|---|---|
| bell_jar | 23.3 | 14.0 |
| torricelli | 5.12 | 4.28 |
| vacuum | 14.8 | 13.8 |
| dumas | 510 | 503 |
| boyle | 2.18 | 2.17 |

The second change alone takes alum from 1,672 to 1,641 over its whole play, and bell_jar to 20.1.

## 4. Test

`test_pressure.cpp`, "warm water sealed under a cool jar": 5.5 measures a balance, 30 without the secants.

## 5. Open

- ammine and activity_series are held by the steps their hidden heat asks for, not by what a step costs.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The profiles | done |
| P2 | The two changes, digest for digest on five experiments | done |
| P3 | The test | done |
| P4 | Every experiment against its record (84 with one, digest for digest, on Linux); ASan; the gate, on main at Stage 555 | done |
| P5 | The user's sign-off | signed off 2026-12-17 |
