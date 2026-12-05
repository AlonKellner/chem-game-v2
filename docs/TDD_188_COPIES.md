# TDD 188: A lab copied cheaply; supplies as patterns (Stage 188)

The roadmap's T-LAB-4 (`docs/roadmap/REDESIGN.md` §4, T-LAB). **Bit:** every digest, record, printed schema and
refusal as it was. A lab is copied as itself, member by member, in place of writing its save and loading it; a
supply's template is built once and shared by every lab of the process that holds it.

## 1. What was there

- **A copy was a save and a load.** Six places copied a lab by writing its save's text and loading it again:
  - a controller's trial (`tune`, `lab_controls.cpp`): two copies;
  - a command that takes out a supply (`Lab::command_run`): a save before it, loaded again if it is refused;
  - the screen's supply pressed, and dropped onto equipment (`ui_press.cpp`): a save, loaded again to roll back;
  - the menu's guided step (`ui_menu.cpp`): a copy to try the command on;
  - `chem_tool pace`'s samples and its convergence's runs (`pace.cpp`).
- **Each lab built its supplies' templates.** A supply (Stage 61) is a template lab of it alone. Every open, every
  load and so every copy built each one again: the free lab (`lab.json`, all of it supplies) cost 54-97 ms a load.

## 2. Design

- **`Lab::copy()`** (`lab_save.cpp`, `Lab::Impl::copied`): `Lab::Impl` copied member by member. The world and the
  simulation are held by value, so they are copied whole, with everything they keep from step to step (what a save
  holds and what a load makes again: the same). A trial's two labs are copied in turn (`Trial`'s copy, each made a
  trial's as a load makes it). The tables (the caller's) and the supplies' templates are shared.
- **What is of the lab object, not its state, is as a load leaves it:** a new stamp; no journal (Stage 186: the
  copy is not recorded unless a journal is set on it); no cost clock, no settle observer, costs and the simulation's
  counts cleared (`Simulation::clear_counts`, not state); the checks the process allows; the step's length and the
  guide's limits as opened; the last command's and the last step's answers cleared. `above_of`, the one cache that
  points at the lab's own world, points at the copy's.
- **Where it is used:** each of the six places above. A save and a load stay where a save's text is wanted: the
  journal's records and its replay (the text and its hash), exports, a saved file opened by the screen, the C API,
  `chem_tool schema`.
- **Supplies as patterns** (`Lab::Impl::Pattern`, `pattern_of`, `lab_items.cpp`): a supply holds a shared,
  never-changed template. A process-wide cache keeps each one while a lab holds it, keyed by the tables (the species
  table by its address; each reaction's id, law, constants and terms) and the bench of the supply alone. The bench's
  building and a save's load both ask it. Taking a copy out only reads the template. A view of the template fills
  its caches, so a view of it, and a copy taken out of it, hold its `viewing` lock: the labs that share it may run on
  other threads.

## 3. What it gives

Release build, median of 50, the machine loaded (the "before" figures varied with the load):

| Bench, after 600 steps | A copy, before (save and load) | After (`copy()`) | A load, before | A load, after |
|---|---|---|---|---|
| demo (`demo.json`) | 6-12 ms | 0.07 ms | about 4 ms | about 4 ms (no supplies) |
| the free lab (`lab.json`) | 54-97 ms | 0.10 ms | 54-97 ms | 0.9 ms (while a lab holds its templates; else as before) |

## 4. Tests

`native/tests/game/test_copy.cpp`:
- the demo's bench mid-run: the copy and a load of its save have the original's digest and save, and go on as it does
  over further commands and steps;
- a copy is a lab of its own (each changed leaves the other as it was), and a copy of a copy is the same lab;
- the free lab with supplies taken out, poured and stepped, copied and loaded, goes on as it does;
- a command refused after taking out a supply leaves the lab as it was, and it goes on as a lab that never took it;
- a copy made mid-way through a controller's trial carries the trial's copies and ends at the same tuning;
- a copy, a load and the bench opened again build no template again (`lab::supply_templates_built`).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 188.1 | `Lab::copy`, `Trial`'s copy, `Simulation::clear_counts`; the six places copy | Done |
| 188.2 | Supplies' templates as shared patterns, the process's cache; a view and a take under the template's lock | Done |
| 188.3 | `test_copy.cpp`; the docs; the gate; the pre-land; the user's sign-off | Gate and pre-land done; sign-off asked |

## Open

- **A refused take's rollback loses the host's settings** (since Stage 186, unchanged here): `Lab::command_run` puts
  the lab before the command in place and keeps only `check`, so a journaled lab stops recording, and its cost clock,
  step length and guide limits are as opened. Fixed by the journal's owner in Stage 196 (the journal, the step's
  length, the guide's limits and the cost clock carried over; `test_journal.cpp`); whichever of 188 and 196 lands
  second keeps that carry-over around the copy.
- **Shadow labs and a replay's seeking** (REDESIGN T-LAB-4) can now start from `copy()`; the journal's replay
  still loads its checkpoints from their saves, as their text is what it holds.
- **A pattern's key names the species table by its address:** right while the labs that share the pattern hold the
  table (the caller's contract); two equal tables at two addresses build two patterns.
