# TDD 606: the flame table off the stack (Stage 606, fix forward of main's sanitizers at bb8bc1baa)

**In short:** the generated flame table no longer builds its rungs on the stack, so main's ASan run stops overflowing
it. The table's values are the same bit for bit; no behaviour of the lab changes, and no record does.

## 1. What was found

Main's sanitizer run at bb8bc1baa (run 50591571974) failed on all ten shards, 178 entries. Each one crashed in
`lab::flame_field::built_kinds` (`generated/lab_include/lab/flame_field_built.inc:2`), reached from whatever first
asked for a flame (`soot_under`, `flame_rect`, a burner's valve). Some were reported as a SEGV writing to a wild
address and some as a stack overflow; the gap between the frame's base and stack pointers was about 19 MB.

- `chem_flamegen` (Stage 354) wrote each rung as a block in one function:
  `{ Rung r; r.mean = { ... }; r.wave[w] = { ... }; ...; kinds.back().rungs.push_back(r); }`.
- A `Rung` holds its grid's mean and harmonics as `std::array<float, GRID>`. Each block's `Rung` and each braced list
  (a temporary `std::array`) are stack slots.
- An optimised release build shares those slots between blocks. Under ASan every block keeps its own slot with
  redzones, so the frame grows with the whole table.
- The table grew from 21.9 MB of source to 40.8 MB with Stages 565 and 587's new burners (stage-595's Meker: 45.6 MB).
  The last green sanitizer run was a33b173b6.

## 2. The fix

`native/datagen/flamegen.cpp` writes:
- every mean and harmonic grid as a `static const float flame_field_N[]` at file scope (read-only data, never the
  stack);
- each rung made in place in its list (`Rung &r = kinds.back().rungs.emplace_back();`) and the arrays copied into it
  (`std::copy`).

The function's frame no longer depends on the table's size. The small lists (`soot_under`, `captured`) stay as
they were.

`flamegen.cpp` is not among the rung cache's key sources (`CHEM_FLAME_SOLVE_SOURCES`: the solver and the math), so no
rung is solved again. The generated file's text changes, and it is one of the renderer key's files (Stage 86): the
pictures built ahead are captured again once, on each machine's next `make play-ready`.

## 3. What was checked

- **The same table.** The old generated file (main's inputs, 40.8 MB) and the new one (40.2 MB, 946 arrays) parsed into
  their kinds, floors, rungs (each scalar, list and grid, in order) and checks: the same, 232 rungs and 2,906,112
  floats. `chem_flamegen`: 0 rungs solved, 237 from the cache.
- **The crashes.** 176 of the 177 reports in run 50591571974 are in `built_kinds`; the last has the same 19 MB gap on
  a worker thread.
- **Under ASan on the runners** (`make remote-check RE=... ASAN=1`, run 50609812991): 37 entries, every one passed.
  Among them are 25 that crashed at bb8bc1baa, covering each path to the table: `lab_tests.walls.5`, `lay.2/3/5`,
  `ui.3/4/6/9/18/20`, `flame_field.9/13/14`, `flame_flicker.2/4/6`, `threaded.1-7/9` (worker threads) and
  `verify_keys.sulfate`.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 606.1 | The table's arrays as constants, its rungs made in place | done |
| 606.2 | The crashed entries pass under ASan | done |
