# TDD 1444: an invariant's id is its alone

Names and messages only: no check, no limit and no record moves. QA's first pass (2026-12-25; the findings ledger's
Q-4), Chem's review (the kernel's and the data's owner): GAME_SPEC §18 gave L1 to three invariants and L2 to two, so a
failure's "L1: ..." could be any of three checks, and `tools/catalogue_names.py` named it "one / another / a third".

| Id | Now | Was | Where it is checked |
|---|---|---|---|
| L1 | A liquid among liquids is at its NRTL activity, or its hull's (Stage 108) | L1 | `check_L1(table, cell, activity)` |
| L2 | Gibbs and Duhem (Stage 108) | L2 | `check_L2(x, before, after, step)` |
| RF1 | A refused command leaves the lab as it was (Stage 7) | L1 | `lab: a refused command says why and changes nothing` |
| CL1 | A vessel's column holds together (Stage 47) | L1 | `check_CL1(table, trace)`, its messages "CL1: step ..." |
| CL2 | A vessel split side by side is two columns under one top (Stage 112) | L2 | `check_CL2(table, trace)`, "CL2: step ..." |
| CL3 | A column's mouth set in another's liquid (Stage 900) | L3 | `check_CL3(table, trace)`, "CL3: step ..." (the column family's third, renamed with it so no L3 stands beside NRTL's L1 and L2) |

| What | Where |
|---|---|
| The §18 rows, UX5's "Tested as", and §6's and §11's mentions of the column's checks | GAME_SPEC.md |
| The column family's three checks and their messages; the step's `check_all` list | `native/core/include/chem/invariants.hpp`, `native/core/src/invariants.cpp` |
| Comments that named them | `native/core/src/sim.cpp`, `native/core/include/chem/world.hpp` |
| Their tests and self-tests, by their new names | `test_column.cpp`, `test_brim.cpp`, `test_sides.cpp`, `test_membrane_link.cpp`, `test_sweeps.cpp` |
| A second row of an id refuses the catalogue (the lab's build fails and names the id); its self-test | `tools/catalogue_names.py` |

No record moved: a violation's text is in no digest and no record (`bench/`, `data/`: none holds "L1: step").
