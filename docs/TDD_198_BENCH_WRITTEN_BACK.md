# TDD 198: A lab written back as a bench (Stage 198)

The roadmap's T-ED-2, its first part (`docs/roadmap/EDITOR.md` §2.2, §3 step 2; R-ED-1): `Lab::bench()`, the lab as
it stands written back as a bench (`chem-bench/2`) that opens to the same lab. **Bit:** every digest, record, printed
schema and refusal as it was; no format changes. `chem_tool verify` is Stage 199.

## 1. What was there

- **A lab could be saved (`chem-save/2`), never written as a bench.** The author mode (T-ED-4) arranges a bench with
  the player's gestures and keeps it as a bench, and it needs this primitive.
- **A bench made from the state cannot be the same lab** (the map, from `lab.cpp`, `state_tables.cpp`):
  - Cells and edges are numbered in the order they were made, and the digest reads those numbers. A command (a
    supply taken out, a tubing, a tip's handled edge) adds them where it runs.
  - A bench adds the room's air to each vessel's gas and settles the fast equilibria again. A temperature gives the
    energy that its contents have at that temperature, not the energy the lab holds.
  - A stepped lab also holds the clock, the remainders, the flows and each edge's own state: what a save holds.

## 2. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| How a lab is written as a bench | **The bench as opened, with every command taken since in its `setup`** (exact, no format change; unknowns stay unknowns) |
| A lab after time has passed | **Refused, its save named** (a bench is a lab before it runs) |

## 3. Design

- **Kept by the lab** (`Lab::Impl::opened`, `arranged`; declared derived, not saved, D6):
  - the bench it was opened from, as parsed, after its own setup has run;
  - every command it takes while no time has passed, in order. A refused command is not kept (a refused take's
    rollback puts back the lab before it, the list too).
- **`Lab::bench(why)`** (`lab_save.cpp`): that bench, its `setup` its own commands followed by the kept ones, as
  text. The bench's seed is in it, so its unknowns (ranges, `one_of`) draw the same again. Opening it runs those
  commands on that bench, in order: the same lab.
- **Refused** (empty, with why):
  - after any step (`bench_after_time`);
  - for a lab loaded from a save (`bench_of_loaded_lab`).

  A save holds those labs.
- **What is news is not part of a bench.** A bench's start is no news (`detect(true)` after its setup), where the
  commands that arranged the live lab were news as they came. So the two labs' notices detector (not digested) differ;
  every other field of their saves is the same.
- **A copy is arranged as its lab** (Stage 188: the members copied).
- **The C API:** `cg_lab_bench`, borrowed text; `CG_ERR_REFUSED` with the reason.
- **`chem_tool run SESSION --bench FILE`**: the session's lab as a bench, as it stood after its last command before
  time passed.
  - The demo session's bench holds its first two commands, `heat` and `tip`.
  - Its third, `attach`, changes the connections, so it first closes the step the `tip` began: time has passed.

## 4. D8

**A lab written as a bench opens to it:** the same digest, the same save but for what is news, the same bench written
again, and both go on alike.

It is held by `lab_tests.bench_of`:
- every bench in `data/benches` (78);
- the demo's bench arranged by four commands, stepped on 240 times beside its bench;
- the free lab with supplies taken out, a refused command and a refused take among them, stepped on 120 times;
- the refusals.

Its self-test: the arranged bench with its last command taken away opens to another digest. ctest
`chem_tool_bench_out`; the C API's smoke test.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 198.1 | `opened`, `arranged`, `Lab::bench`, the refusals; D8's tests | Done |
| 198.2 | `cg_lab_bench`, `chem_tool run --bench`; the docs; the gate; the pre-land; the user's sign-off | Gate and pre-land done; sign-off asked |

## Open

- **A save does not keep the bench** (`opened`, `arranged` are derived): a lab saved at step 0 and loaded cannot be
  written back as a bench. Keeping them in `chem-save/2` is a format change, for the author mode if it wants it.
- **The bench as written is a list of gestures.** A command that only moves a bench item (`place`, `move`) could be
  folded into that item's `at`. That is safe only as a trailing fold, because later commands such as `stand` are
  checked against where things stood. It is for the author mode's file, not for correctness.
- **The screen's own arrangement** (the author mode, T-ED-4): the screen runs the clock each frame, so an author
  arranging by gestures would want the clock held. Nothing in the screen calls `bench()` yet.
- **A command that closes a step** (a change of connections in the middle of one, after a `tip`) passes time, so the
  bench stops there. The author mode could hold such a command until a step boundary of its own.
