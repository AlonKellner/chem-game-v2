# TDD 525: a step costs what its cells hold, whatever the size of the table (Stage 525)

T-FND-5 (`docs/roadmap/PACKS.md` §9), the rest of T-CORE-2; R-GEN-4, R-CORE-2. GAME_SPEC §19 "Cost by what a cell holds".
**In short:** a species table ten times the size made a step cost 2.8 to 4.2 times as much. It now costs 1.07 to 1.15
times, and a step on today's table costs 15 to 29 % less than before. Every digest, session and record is as it was.

## 1. Why

The general laws (T-GEN-3, T-GEN-4) will make species by the thousand, and packs will bring more. A cell holds 5 to 20 of
them. A cell kept a number for every species of the table, about 70 loops went over them all, and every reaction of the
list was asked in every cell.

## 2. What was measured

`chem_tool pace NAME --no-samples --table N` plays an experiment on a table of N times the species and reactions
(218 and 2,180). The copies' species are never held, so the play is the same: the same steps, ticks and state at the end.
Work is the instructions the play retires, in 10⁹:

| Experiment | Before, ×1 | Before, ×10 | Ratio | Now, ×1 | Now, ×10 | Ratio |
|---|---|---|---|---|---|---|
| titration | 18.33 | 66.04 | 3.60 | 14.04 | 15.54 | 1.11 |
| heating_curve | 20.75 | 68.14 | 3.28 | 16.78 | 18.93 | 1.13 |
| standard | 4.46 | 18.82 | 4.22 | 3.15 | 3.62 | 1.15 |
| demo | 34.12 | 95.51 | 2.80 | 29.11 | 31.27 | 1.07 |

(Measured before Stage 500 was merged. On the merge: titration 1.11, standard 1.16.)

Composing a frame's scene (`chem_tool study compose --still --table N`), in 10⁶ instructions a frame:

| Play | ×1 | ×10 |
|---|---|---|
| complexes | 16.12 | 16.17 |
| cold_flask | 32.59 | 32.60 |
| alum | 12.36 | 12.41 |
| census | 11.14 | 11.16 |

The whole frame, its lab's steps and view included, is 0.6 to 13 % more.

## 3. The design

- **A cell stores what it holds.** `chem::SparseCounts` keeps a bit a species and the numbers that are not nought, in the
  species' order. It reads and writes as the vector it replaces, so a copy of a cell and a walk over it cost what is held.
- **A loop walks what is held,** in the order it had, so every sum adds the same numbers in the same order: the same bits.
- **A reaction is looked up.** Each stands under a species it cannot go without, the one the fewest reactions name
  (`chem/reaction_index.hpp`). What a cell holds marks the reactions that could go, as bits in the list's order. A mark only
  says which are asked: each is then judged as before.
- **What a step did is kept by what ran:** its extents a cell, and the notices' tally. A save still writes the full lists, so
  its format has not changed.
- **A search of the table is a lookup:** a species by its id, by its particle, a vapour's liquid, the phase changes.
- **The view's list of laws is shared** between views until a law or the table changes.
- **An item with no cell holds nothing.** A meter or a dry electrode has no cell; a walk over what it holds ends at once. The
  first version of the notices' walk did not, and looped; `test_padded.cpp` holds it.

## 4. Tests

| Test | Holds |
|---|---|
| `table_cost` | titration and standard at ten times the table: the same steps and state, at most 1.25 times the work; a frame composed at most 1.05 times. Counted in instructions where the machine counts them, else in time (1.7 and 1.4, the least of three turns) |
| `table_cost_self_test` | the check fires on a dearer play, one that differs, and a table that is not larger |
| `test_held.cpp` (5) | the store answers as a vector does; a walk goes on while what it walks changes; two holdings walked together; no reaction that could go is left out; the lookups find what a search finds |
| `test_padded.cpp` (2) | a world on the larger table goes as on the table; a battery's bench, with items that have no cell |

## 5. Phases

| Phase | What | State |
|---|---|---|
| 525.1 | The larger table, `pace --table` and `study compose --table` | Done |
| 525.2 | The store; the kernel's and the lab's loops | Done |
| 525.3 | The reactions looked up; extents and tally by what ran; the lookups | Done |
| 525.4 | `table_cost` and the tests | Done |
| 525.5 | The commit gate; the sessions and all 79 golden records digest for digest; the sanitizers | Done |
| 525.6 | The user's sign-off | Done (2026-12-16) |

## Open

- **525.a The particles and the liquids are capped:** 128 kinds of particle and 8 liquids (`MAX_PARTICLES`,
  `MAX_LIQUIDS`). The larger table's copies share the first's, so what more of either would cost is not measured. Both are
  sized in play by T-FND-6.
- **525.b The copies are never held and never near saturation.** A generated solid that could form is a candidate in every
  cell that holds its ions. Screening those is T-GEN-4's.
- **525.c What is left at ten times the table** is the solver's scratch, cleared a number a species each solve, and the key
  its plan is found by.
- **525.d Three of the invariants' tolerances grow with the table's size** (a rounding allowed a species). At ten times the
  table they are that much looser.
- **525.e The reference page lists every species.** Its rows grow with the table.
