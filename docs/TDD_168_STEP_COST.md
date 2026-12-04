# TDD 168: A step's cost (Stage 168)

GAME_SPEC §19. The redesign's T-CORE-2, its first part (`docs/roadmap/REDESIGN.md`); R-CORE-1, R-CORE-2. **No
behaviour changes: every digest, record and golden as it is.** What a step computes is the same to the bit; it
asks less of the machine to compute it.

## 1. Why

After Stage 166, 34 of 72 experiments are under 100x with the steps on their thread, and about twenty of them
within a factor of two of it. What holds each is its own (hidden heat, a rated solid, a gas through a mouth:
`docs/TDD_166_GAS_SHARE.md` §1, §4), but every one of them pays for each step it takes, and a step is dear: over
twenty of those experiments' worst ten seconds, 465 microseconds a step on benches of six to thirty vessels (the
heat network 122, the equilibria 121, the lab's own passes 93, the guide 40, the rated reactions 32, the frame's
checked step 23).

Before choosing this, the hidden heat's ceiling was measured (its limits a thousandfold looser, by a switch not
kept): heating_curve 583 steps to 120, dumas 530 to 131, gravimetric 261 to 70, a titration 116 to 75, demo 537 to
295, buffer 439 to 274, activity_series 491 to 290; alum, combustion and freezing_point no fewer, held by the next
thing at once. So that remedy, which changes behaviour and needs the heat solved in its enthalpy, lifts six
experiments by two to four times; a cheaper step lifts every one, and changes nothing.

## 2. Where a step's time went

A sampling profile of whole plays (`sample`, the call tree's own time by function and line) showed no one hot
place but three habits:

- **Asking every species of every cell.** A bench of 110 cells holds some 90 that are a ring of glass and nothing
  else, and a cell of solution holds five to twenty of the table's 211 species. `react()` and `project()` each
  scanned a cell's every amount to learn that it held matter at all; the guide scanned them four times a changed
  cell (compared, summed, compared again, copied) and its every reaction's extent three times.
- **The heat network's solve by a full matrix.** A vessel is a network of 16 to 26 nodes (its rings in a chain,
  its layers, its contents), nearly a tree; it was factored twice a step as a full matrix, and each network read
  every link of the bench to find its own.
- **Proving a bound by copying the cell.** After its solve the network checks, for each of its nodes, that the
  heat it is given leaves the cell's temperature within the network's extremes (Stages 100, 155): by a copy of the
  cell's whole state and its temperature derived afresh, for every node of every network, every step.

## 3. What changed, and why each is the same to the bit

- **What a cell holds, kept** (`Simulation::present`, `KeptPresent`: by the cell's matter revision, as its sums
  and its mixtures are). The species whose amount is not nought, in their order, and whether any is matter that is
  no wall. `react()` and `project()` ask the flag; a cell of nothing but wall has its remainders cleared once
  (`react_idle_`), not at every step.
- **The guide over what a cell held or holds** (`guide_after`: `GuideCell::present`, `guide_either_`, the two
  lists' union in order). Every other species is nought before and after: it adds nothing to a sum of whole
  numbers, is no change, and was never the largest share. The species are met in their order, so the first of two
  equal shares is the one it was.
- **The extents' rows by who wrote them** (`flowed_`, `flowed_cells_`). A step's `flows_.extent` (each cell's every
  reaction) is cleared where a step wrote it, not whole, and the guide's three readings of a cell's extents are
  made only of a cell that has any.
- **The elimination over the entries that are not nought** (`conduct_heat`: `Factors::has`, a row's entries as
  bits, 64 nodes at most). Every sum and update runs over those entries in the order it always ran. An entry that
  is nought adds nought to a sum and to an update (the conductances are positive and finite), so each number is
  made by the same operations on the same operands; the fill an elimination makes is carried in the bits. The
  matrix is symmetric to the bit (a product's two orders are one number), which is what lets a row's bits name its
  column too.
- **Each network's links once** (`by`, `nodes_of`, made before the solve): a network reads its own links, in the
  bench's order as before, not every link.
- **Each node's heat in one pass** (`gains`, `touches`): each node's sum takes its links in their order, as its own
  loop took them.
- **A plain cell's bound from its own line** (`Thermal::plain`, `Thermal::formation`). A cell neither sealed nor
  pressed has `T = T0 + (E - formation) / capacity` (`thermal_state`'s last lines); with the heat in, that is the
  same expression on the same sums the cell's kept thermal state was made with. Sealed and pressed cells are
  checked as before, by their own state.

While it was written the old `conduct_heat` stood beside the new and every step's heats, link by link, were
compared bit for bit through the plays of titration, heating_curve, ksp, demo, combustion, thermometer, bell_jar
and iodide_electrolysis (hundreds of thousands of steps): none differed. The comparison was removed with the copy.

## 4. What it gives

Instructions retired by a whole play (`chem_tool pace NAME --no-samples`, `/usr/bin/time -l`: not the machine's
load), in thousands of millions:

| Play | main | this stage | |
|---|---|---|---|
| titration | 14.06 | 10.01 | -29 % |
| ksp | 352.2 | 240.9 | -32 % |
| standard | 5.55 | 4.19 | -25 % |
| heating_curve | 12.71 | 10.43 | -18 % |

`tools/pace_survey.py`, three surveys (on a machine other sessions loaded heavily; the steps are exact): every
experiment's steps as Stage 166 recorded them (all 72, at both caps: all its steps and the most in a sample), and
all complete. At 100x or more at the 100x cap with the steps on their own thread: 38, 38 and 39 of 72 in Stage
166's three surveys; 43, 48 and 48 in this stage's. `data/pace.json` made again from the three (the steps the
same; the floors a median of 1.13 of what they were; by them 36 to 42).

One bound of a test is restated for it: `test_signals.cpp`'s "three monitors cost little at 600x" held their work
under a tenth of a frame's. The monitors' work is what it was; the frame's fell by three tenths, so their share
of it went from 6.9 % to 10.3 %. The bound is 0.15 of the frame as it now is (the same work, as before). What three
monitors read each step is the lab's own, for its stage.

## 5. Tried and not kept

- **A vessel's level kept by its profile and the volume asked** (`glass::Vessel::level`: a nested search, some 8 %
  of a play by the samples, asked by the lab's passes). Of 40,000 askings in a play 218 were of a volume asked
  before: a liquid's volume moves in its last places at every step. It wants another remedy (the search's table
  kept with the vessel; a level followed from the last), in the lab's stage.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 168.1 | The survey's cost by parts; the hidden heat's ceiling measured; the choice | Done |
| 168.2 | The heat network: the sparse elimination, each network's links, the bound's line; compared bit for bit with the old | Done |
| 168.3 | What a cell holds, kept; `react()`, `project()`, the guide, the extents' rows | Done |
| 168.4 | Every test (release: 1609 entries; the core's and the guide's, the signals' and some experiments' in the sanitizer build: 551 of 551); the sessions, digest for digest; every experiment's steps as they were | Done |
| 168.5 | The gate; the pre-land; the user's sign-off | Done: "Approved, land 168 and proceed" (2026-12-04) |

## Open

- **The rest of a step** by the profile after this stage: the activity model's mixtures (`complete`, `mix_from`: 6 %
  of a play), the solver (6 %), a cell's fill (`fill_of`, 4 %: asked by the lab's passes and the step alike, a
  scan of the table each time), the lab's passes (`Vessel::level`, `set_walls`, `set_exchanges`, `detect`), the
  heat pass's many small allocations (3 %), the copies of a cell's state the checks make. `Simulation::present` is
  what the scans can now read.
- The hidden heat (T-CORE-3, T-CORE-9), by its measured ceiling above.
