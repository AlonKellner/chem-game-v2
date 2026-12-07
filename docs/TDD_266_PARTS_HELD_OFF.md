# TDD 266: the step's parts as a list, each entry named by its part, and parts held off (T-CORE-8, part 1)

GAME_SPEC §4.7, §18 K0. The redesign's T-CORE-8 (`docs/roadmap/REDESIGN.md`), its first part; R-CORE-2. Its next parts:
- 267: typed links (`Edge` split by kind behind its present names; contacts, ports and gel runs made when the bench
  changes; a circuit's elements in the graph);
- 268: cell roles.

The physics knobs (T-KNOB-1, 269 to 271) stand on this part.

**No behaviour changes.** Every digest, record and session is as it was: a world with no part held off steps, saves and
digests as before.

The user, 2026-12-06: after Stage 255, the physics knobs; and all of T-CORE-8 first, not the masks alone.

## 1. What T-CORE-8 asks, and this stage's share

`REDESIGN.md` §4, T-CORE-8: "typed links, cell roles, a list of processes … each process with its links and its row of
what it moved; a mask by process on cells and links".
§3, what every stage keeps: "`StepFlows`' sums by process, and the process on each ledger entry, come through every
solve that joins processes. The knobs' K0 ("an off process moves nothing") … read them."

This stage takes four parts of it:
- the list of processes;
- the process on each ledger entry;
- the masks;
- K0.

Typed links and roles are 267 and 268.

## 2. Decisions

- **The step is a table.**
  - `run_processes` runs `STEP_PARTS`, each with:
    - its process (the part its entries name and its mask's);
    - the `StepFlows` row it books under as it begins;
    - its body;
    - its cost.
  - The order is §4.5's, unchanged.
  - The circuit was booked under "reaction", the process before it. It becomes a process of its own: `Process::Circuit`,
    ninth.
  - **`PROCESSES` stays 8.** `StepFlows` keeps its rows: they are saved and digested (`state_tables.cpp`, `flows`), so a
    ninth row would move every digest. The circuit's legs stay in its `conduct` entry, as they were.
- **The entry names its part, not its row.**
  - Some joint solves book what they move under other rows: the closure books its plungers under work and its tubes
    under column, and a tube's sweep is booked under work.
  - `LedgerEntry::process` is the part that ran (`World::own`, set by `run_processes`). A row cannot say that. An entry
    made outside the parts (a command's) names `Process::None`.
  - K0 reads the ledger, not the rows: the ledger is in every trace, the flows are not.
- **Masks on cells and edges.**
  - `CellMeta::off` and `Edge::off`, a bit for each process (`process_bit`).
  - A process is held off along an edge when the edge's bit, or either end's, is set (`World::held_off`).
  - Masks are set between steps only, as the mixing is (`World::set_off`, `set_edge_off`, `Builder::set_off`). A
    change moves the topology's version, since the gas tree and the columns are read by it.
- **What "held off" means, process by process (§4.7's table).**
  - Each part skips what is held off at the one place it chooses what to move:
    - `react`'s cells;
    - `conduct_heat`'s links;
    - `do_work`'s and `pump_gases`' edges;
    - `move_open_pistons`;
    - `size_vessels`, `stratify`, `sideways` and `tend_tubes`, by the whole column, split vessel or tube
      (`Simulation::held_off`);
    - `cross_tubes`' crossings;
    - `drain_liquids`;
    - `exchange_gases`;
    - `overflow`, by the cell, the spill cell and the edge;
    - the circuit's contacts and liquid paths.
  - **The settling's mask is its equilibria's.** `project` returns at once in a cell held off for settle, whoever asks
    (the settling, the closure, the overflow's spill).
    - A vessel's filling and its closure are its mechanics: what they move is not held off.
    - Holding them off would make an open vessel sealed (`refresh_sealed` reads edges, not masks), which is a change to
      the world's topology, not a process held off.
    - K0 therefore checks the settling's transforms, not its transfers.
- **The world's own cells hold none.** Gravity's and the surface's reservoirs take no mask (a refusal, `BadValue`; a
  build refuses one too). What falls is weighed whatever moves it, and a closure that solved a fall's enthalpy finds
  its weight booked.
- **The checks that ask for what a process does pass by where it is held off.**
  - P1: a cell held off for settle.
  - V1's over-full and V2: an open rigid cell held off for overflow, which keeps what would spill.
  - L1, and L2's shares: a column held off for column.
  - Every other check holds as it stands: the random sweep under masks finds none firing.

## 3. What was measured

| Check | Result |
|---|---|
| `test_masks.cpp` (7 cases) | Every entry of a heated flask's steps names its part, none outside them. Heat held off along the burner's edge, or in the flame, leaves the flask at the room's 293.15 K. Its rated reactions held off: its malachite stays at 600 K and past, where the flask with every part on decomposes it. Its equilibria held off: no settling transform in it, and its gas still goes to the balloon. K0's self-test fires on the edge's bit and on an end's, and on a transform where its part is held off; it stays silent on another process's bit, on the settling's transfers and on an entry made outside the parts. Refusals: an unknown bit, an unknown cell or edge, the world's own cells, a build. A world held off and all on again steps exactly as one never held off |
| `test_sweeps.cpp`: the step's parts held off at random (2000 worlds of volumes and reactions, 60 steps each) | Masks are set on random cells and edges between steps from their own stream; 110,337 of the steps had some part held off. Every check holds, K0 among them, and the world's totals are unchanged. The sweeps of Stages 2 to 4 draw exactly as before |
| Mutation: the heat's mask taken out of `conduct_heat` | The sweep fails at once: "K0: the heat held off: step 0: moved along edge 2, from cell 5 to 4" |
| `test_state.cpp`: a cell's and an edge's `off` | Saved, loaded and digested where set. A lab with none saves no `off` and digests as before. An unknown bit is refused on load |
| Every `chem_tests` entry (489) | Passed: no digest, flow or result moved |

## Open

- A sealed vessel's plunger and tubes are moved by the closure (the settling's part). They are not held off by the work's
  or the column's mask: the closure solves the vessel as a whole. A knob that wants a sealed plunger to stand asks for
  it to be held (`Piston::held`), not for a mask.
- The guide does not read the masks. It may shorten a step for a process held off; it never lengthens one past its limits.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | GAME_SPEC §4.7, §18 K0 | done |
| 2 | The core: `Process::Circuit` and `None`, `STEP_PARTS`, `LedgerEntry::process`, the masks and each part's skip, K0 and the checks that pass by | done |
| 3 | The lab: `off` saved and loaded for cells and edges (`state_tables.cpp`, `lab_save.cpp`), `data/schema` | done |
| 4 | Tests: `test_masks.cpp`, the masked sweep, `test_state.cpp` | done |
| 5 | Records: every digest, record and session as it was (`make verify-check`, `make sessions-check` on this Mac); `chem_tests` under the sanitizers on Linux's runners, every shard passed | done |
| 6 | The user's sign-off | signed off 2026-12-07 ("Approved, land 266"); Stage 267: kinds and their lists, Edge's fields kept (the user's choice) |
