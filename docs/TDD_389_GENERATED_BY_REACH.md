# TDD 389: a generated header moves only the keys that reach it (Stage 389)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): CI's waste and a train's length. This stage
changes only the tools. Every digest, record and session is as it was.

## 1. What was found

A game train runs nearly every entry again, even when its stages touch a corner of the lab.

- **The evidence.** Train run 48426621702 (151b60439: Stages 347, 376 and 319) planned 2,461 entries, and only 10
  were unchanged. Its reach keys moved for 448 of the 449 `chem_tests` entries keyed by reach, although no stage on
  it touched the kernel.
- **The cause.** `impact.key_of` hashed every file under the tree's `generated/` into every reach key:
  - the three embedded tables (`builtin_tables.cpp`, `builtin_flow.cpp`, `builtin_optics.cpp`);
  - `include/chem/builtin_ids.hpp`;
  - the lab's 16 generated data headers (`lab_include/lab/*_data.hpp`, `*_built.inc`, `renderer_key.hpp`,
    `optics_globals_fresh.inc`).

  319 changed `data/shimmer.json`, and with it one lab data header. That one header moved every key in the build, a
  kernel test's included.
- **Why the blanket was there.** A generated table holds only data, never a line run, so the coverage map (clang's
  source-based coverage) has no record of it. The blanket covered that gap.
- **The gap is only the generated sources'.** A generated header or `.inc` is already in the dependencies of every
  object that includes it (`ninja -t deps`), so `Deps.closure` of each source that includes it hashes its content.
  On main's release tree, 25 of 393 objects include one of the lab's generated headers, and none of them is a
  `chem_core` or `chem_tests` object.

## 2. The design (`tools/impact.py`)

- `key_of` hashes the generated **sources** alone (`GENERATED_SOURCES`: `.cpp`, `.cc`, `.c`) into every key, as
  before.
- A generated header or `.inc` moves the key of an entry only when a source it reached includes it. That goes
  through the source's closure, which hashes the header's content.
- The map's version is unchanged: no entry needs mapping again.
- **One full run after the land.** Every reach key changes once, because the hashed lines changed. After that, a lab
  data change moves only the entries that reach a source including its header.

## 3. Tests (`tools/test_impact.py`, ctest `impact_keys`)

The fake tree gains two generated headers, `x_data.hpp` (in the reached source's dependencies) and `y_data.hpp`
(in none of them):

- **unchanged** when `y_data.hpp` changes;
- **changed** when `x_data.hpp` changes;
- **changed** when the generated `tables.cpp` changes, as before.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 389.1 | `key_of`: generated sources alone in every key; headers through closures | done |
| 389.2 | `test_impact.py`: a generated header reached and one not | done |
| 389.3 | after the land: a game train's unchanged count, against run 48426621702's 10 of 2,461 | after the land |

## Open

- **Binary keys still hold the data's fingerprint.** An entry keyed by its binary (not mapped, or its test file
  changed) hashes `fingerprint(["data", "bench"])`, and every game train records its sessions again. Those entries
  still all move on every game train. A narrower key wants an entry's reads, which is what the map is, so the
  answer is to map more entries, not to change the binary key.
