# TDD 571: friction and flashes worked out once

GAME_SPEC §6 (Tubes), §10 (Liquids that do not mix). After the solves that gave up (Stage 562), the experiments slowest at
100x's step that a step's cost holds (ammine and alum are held by the steps their hidden heat asks for) were profiled. No
behaviour changes: every digest is as it was.

## 1. Where Torricelli's time goes

Sampled through its strict, person and free plays: 55 % of a step in the closure, 28 % in the equilibria. Under them:

| What | Share of the samples | Why it is waste |
|---|---|---|
| Two liquids' flash (mercury under water), from the equilibria's probes | 15 % | 30,305 flashes of 11,846 compositions |
| A tube's friction in each turn | 8 % | every turn worked out the straight pipe's friction twice more, and Churchill's sum, at the Reynolds number its stretch already had |

## 2. The changes

1. **`turn_heads_with`, `curved_with`** (`conduit.cpp`): a stretch's turns take its straight friction, and share Churchill's
   sum (`churchill_sum`), worked out once a stretch. The same operations in the same order: the same bits.
2. **`flash_kept`** (`excess_nrtl.cpp`): the flash kept for the last eight mixtures asked, by the table, the liquids' species
   and their composition compared bit for bit. What the flash reads beyond these (the pairs' tau and G, which split) is the
   table's for those species.

## 3. What it gives

Instructions, 1e9, against main at Stage 562 built alike, the state's digest the same in each:

| Experiment | Main | Both changes |
|---|---|---|
| emulsion | 109.4 | 57.4 |
| oil_and_water | 2.90 | 1.93 |
| torricelli | 3.98 | 2.82 |
| manometer | 0.183 | 0.176 |
| siphon | 7.76 | 7.53 |
| bell_jar, vacuum, separate, dumas | | within 0.2 % |

Every experiment's strict play on Linux, against its record: 101 of 101 digest for digest.

## 4. Test

`test_liquids.cpp`, "two liquids' flash kept": water and cyclohexane at twelve shares, more than are kept, each share's
activities worked out alone on a thread of its own, then on one thread in turn, backwards and twice: the same bits.

## 5. Open

- The bell jar (17 lab-seconds a CPU-second at 100x) has no turn and no second liquid: not touched here.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | The profile | done |
| P2 | The two changes, digest for digest | done |
| P3 | The test | done |
| P4 | Every experiment against its record on Linux (on main at Stage 560); the gate; ASan | done; ASan: every shard passed (72 min) |
| P5 | The user's sign-off | to do |
