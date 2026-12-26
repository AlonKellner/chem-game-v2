# Stage 1461: a conduction network of any size conducts

Found by Critic (2026-12-25, the review ledger's C-12); the inbox: "one general mechanism: the network solved whatever its size, by the same law, with no special path for small networks".

## 1. What was seen

A 2 L beaker of 1.5 kg of water at 80 °C, test tubes of 8 g of water at 20 °C standing in it, a room at 20 °C:

| tubes | a tube after 1 min | after 5 min | the bath after 5 min |
|---|---|---|---|
| 14 | 59.99 °C | 71.69 °C | 71.53 °C |
| 15 | 59.76 °C | 71.33 °C | 71.17 °C |
| 16 | 20.00 °C | 19.99 °C | 79.70 °C |
| 17 | 20.00 °C | 19.99 °C | 79.72 °C |
| 18 | 20.00 °C | 19.99 °C | 79.73 °C |

In the kernel alone: a chain of one-mole cells of water, 5 W/K between neighbours, the first at 80 °C, 600 steps. Of 10, 60 or 64 cells the first comes to 56.798 °C and the second to 37.107 °C; of 65, 70 or 100 the first stands at 80.000 °C and
the second at 20.000 °C.

## 2. Why

`sim.cpp`, `conduct_heat`: a network of more than two cells is solved directly (backward Euler over the step and its halves, extrapolated; Stage 116), its matrix's rows kept sparse as bits, one 64-bit word a row (Stage 168). A network of more than
64 nodes was passed over with `continue; // (taken edge by edge, below ...)`, and nothing below takes it: its nodes' changes stayed nought. GAME_SPEC §4.3 said such a network goes edge by edge; no code did. A test tube standing in a bath is four
cells of the bath's network, so the sixteenth tube crossed the line, and the whole network, the bath's own glass with it, stopped.

## 3. The mend

One solve at any size. A row's bits are `words = ⌈z / 64⌉` words; the two helpers that read them (`above`: a row's bits past its pivot; `each`: every bit from the least) are the only places that know of words. Every sum and update runs in
the order it ran, so a network of 64 nodes or fewer is solved to the same bits (its one word, read from its least bit, as before). No second path, no size named but the word's own 64.

The cost: the matrix is dense in memory (`z²` doubles) and sparse in work; a star of chains (a bath and its tubes) fills in only among the hub's neighbours. Measured in §5.

## 4. Tests

Limits written with the tests, before the mend was run:

- `test_large_network.cpp`: chains of 65, 100 and 300 cells against the chain of 64, every check on: in 600 steps the heat reaches some twenty cells, so each chain's first 32 cells are the 64-cell chain's within 1e-9 K (a direct solve; the
  orders of elimination differ in the last bits).
- `test_water_bath_tubes.cpp` (lab): the bench of §1; sixteen tubes after five minutes within 1 K of fifteen (each tube more takes the bath some 0.4 K down).

## 5. Cost

The inbox asked whether the cap was there for speed. It was not a cost's cap: Stage 168 kept a row's bits in one word, and the solve was simply not written past it. The bench of §1 through `chem_tool run`, on the Mac under other sessions' load (so to a tenth or so), the mend against the code before it:

| tubes | a frame of 1/120 s, before | with the mend | an hour of game, with the mend |
|---|---|---|---|
| 0 | 0.47 ms | 0.62 ms | 0.02 s |
| 8 | 2.91 ms | 3.29 ms | 0.29 s |
| 15 | 4.27 ms | 4.52 ms | 0.51 s |
| 16 | 4.27 ms (conducting nothing) | 4.95 ms | 0.53 s |
| 18 | 4.95 ms (conducting nothing) | 5.57 ms | 0.58 s |

(The two builds are of different mains, da959a7ecc and 1ac6406ff7, so the columns differ by more than this stage.) A tube costs some 0.28 ms a frame on either side of 64 cells, with the mend as without: no step at the line. What a tube costs at all (0.28 ms, of which the heat's solve is a part) is Speed's to weigh, not this stage's.

After the mend the bench of §1 reads, after 1 min and 5 min: 16 tubes 59.54 and 70.97 °C (the bath 70.81), 17 tubes 59.32 and 70.62 °C, 18 tubes 59.10 and 70.27 °C; 8, 14 and 15 tubes as in §1's table to the digit.

## 6. Records

None moved. Every experiment's record was held to this stage's build on the runners (`make remote CMD='make verify-check' OS=linux`, run 51852125978 on 511423bf43: every shard passed, no reading beyond its resolution). What the run lists is its base's own, the same in three other stages' runs of the same hours (1445's, 1448's, 1456's): `entropy`'s 572 readings within 0.366 of their resolution, and digests that moved with no reading moved. No experiment's bench joins more than 64 cells in one conduction network, so none could move; the network's change is held by its own tests.
