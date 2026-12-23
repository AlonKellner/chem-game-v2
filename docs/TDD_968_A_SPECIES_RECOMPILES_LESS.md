# TDD 968: a new species recompiles what names one, not the whole lab

No behaviour of the lab, no record and no limit moves: includes, and one function's place.

`chem/builtin_ids.hpp` is made from data/species.json: a number for each species, by name. A stage that adds a species rewrites it (the
vapours' numbers, after the listed ones, move with it), and every source it reaches is compiled again. Of 24 branch gates between
09:41 and 12:03 on 2026-12-23 that compiled anything, those of Stages 898, 924, 939 and 951 (twice), which add species, missed the compiler cache for 193 to
228 files and built for 499 to 721 s; gates whose files were all had built for 31 to 58 s.

It reached 189 of the 617 sources, 77 of them the lab's own, through `lab_impl.hpp` and `ui_impl.hpp`. The first used it for one line,
the glass of a porous divider; the second not at all.

| Phase | What | Test |
|---|---|---|
| 1 | `porous_divider` (used when a bench opens and at a command) is defined in `lab.cpp`, declared in `lab_impl.hpp` | the lab's tests |
| 2 | Neither header includes the ids; the eleven sources that had them from there include them | the build |

It now reaches 128 sources, 16 of the lab's, and each of them names a species. How much sooner such a gate builds is not measured: the lab's
sources are the slow ones, some half of those builds' time, and three quarters of them no longer wait on a species.

What is left is the tests (`native/tests/tables.hpp` includes it for all who use it) and the sources that name one: any list of all
the species changes with each new one.
