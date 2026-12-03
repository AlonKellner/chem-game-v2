# TDD 149: The corpus and the costs (Stage 149)

The redesign's T-CORE-1 (`docs/roadmap/REDESIGN.md` §2, §4; R-CORE-1). The step's fast equilibria are to be solved as
one problem a cell (T-CORE-5, T-CORE-6). Before that solver is written, this stage keeps what it will be held to:
real cells as the step's settling met them and left them, from every experiment. It also says where a step's cost
goes, part by part, so that "the equilibria's share of a step" is a number in the pace table. **No behaviour
changes:** every digest stands.

## What was there

- **The settling of a cell** (`Simulation::project`, `src/sim.cpp`) was private and left no record. What it met
  and what it left were seen only as a step's whole change. Stage 132's three cases of a dependent reaction set
  (alum's acid on hot aluminate, the ammine salt's copper hydroxide, copper's complexes) were found by playing the
  experiments through and counting rounds.
- **The pace survey** (`chem_tool pace`, Stage 132) said how many steps a sample took, what the guide measured most
  often, and the sample's CPU as one number. Which process the CPU went to was found each time with a profiler.
- **The step's processes were written twice**, in `Simulation::advance` and in `Simulation::step(StepTrace &)`. A
  stage that added a process (Stage 110's `conduct` and `cross_tubes`) added it in both.

## Design

- **One body.** `Simulation::run_processes` holds the processes between the step's start and its close, in their
  order. `step` and `advance` call it, and differ only in how they close (a trace, or none).
- **An observer of the settlings** (`Simulation::set_settle_observer`, a `std::function`). `project` calls it for
  each cell it **moved**, with `Settled`: the cell, its state as it was met and as it was left, its meta as it
  stood, the rounds taken and whether the joint solve took part.
  - The state before is copied only while an observer is set. With none, `project` does a branch more.
  - It is not state: no save, digest or trace holds it; a lab loaded from a save has none.
- **`Simulation::settle_cell`**: one cell to its fast equilibria and nothing else (`project` behind a public name,
  after what a step's start makes ready), for tools and tests.
- **A step's cost by its parts** (`Simulation::set_cost_clock`, `costs`, `clear_costs`; `enum class Cost`,
  `cost_name`). The core reads a clock a host gives it (a function returning seconds; null as built) once after
  each part and adds what passed to that part: 18 parts, 23 readings a step (the lab's own, five more).

  | Part | What |
  |---|---|
  | `begin` | the step's start: columns grown and configured, the flows cleared |
  | `guide` | the guide's measuring, before and after (`guide_before`, `guide_after`) |
  | `size`, `pistons`, `react`, `circuit`, `heat`, `work`, `pump`, `drain`, `exchange`, `stratify`, `tubes`, `ports` | the processes, in the order they run (`size_vessels`, `move_open_pistons`, `react`, `conduct`, `conduct_heat`, `do_work`, `pump_gases`, `drain_liquids`, `exchange_gases`, `stratify`, `tend_tubes`, `cross_tubes`) |
  | `closure` | `close_vessels`: the joined vessels' pressures, with the equilibria its rounds take |
  | `equilibria` | the rest of `settle`: the gas tree, each cell's equilibria and its filling, the layers', a sealed vessel's sizing after |
  | `overflow` | what does not fit spilled (and the spill's equilibria) |
  | `close` | what no flow carried dropped, the trace made (or skipped), the clock, the joined sides closed |

  It is not the ledger's `Process`: nothing of the state names these parts.
- **The lab passes both through** (`Lab::set_cost_clock`, `costs`, `clear_costs`, `set_settle_observer`). `costs`
  gives name and seconds: the core's 18 parts, then two of the lab's own, timed in `step_once`:
  - `check`: every invariant on a checked step's trace (`check_all`);
  - `lab`: the lab's passes around the core's step (where everything stands, the pours, the walls, the facings,
    the thermometers, the loggers, the notices, the signals).
- **`chem_tool pace`** sets the thread's CPU clock on each sample's copy. Its JSON gains `cost` (the worst sample's
  CPU by part, as shares; a part under 0.5 % left out; `other`: what no part took) and `cost_all` (every
  sample's). `-v` prints each sample's four largest. `tools/pace_survey.py`'s table gains "where its cost goes",
  the worst sample's two largest. `tools/check_pace.py` and `data/pace.json` are as they were.
- **The corpus** (`chem_tool pace EXPERIMENT --corpus FILE`): the observer on the play's own lab (never a sample's
  copy), a JSON line a settling kept.
  - **A line** holds all that makes the cell again alone: `experiment`, `at` (the tutorial's step), `standing`
    (`open`, `sealed` or `pressed`), `meta` (the fields a cell's thermal state and its equilibria read:
    `rigid`, `sealed`, `layer`, `pressed`, `volume`, `room`, `over`, `cushion`, and `tube`), `energy`, `before` and
    `after` (species id to quanta), `particles_before` and `particles_after`, `rounds`, `joint`. Amounts and the
    energy are decimal strings: they pass 2^53.
  - **What is kept**: by key (the standing and the set of species the cell held), the key's first settling, its
    10th, 100th and 1000th, and the one of the most rounds.
  - `--no-samples` plays without the pace samples (a corpus needs none). `pace session:NAME` plays a session's
    commands, and `pace scene:NAME` a scene made for the corpus (`native/tests/data/corpus/NAME.json`, a session's
    format).
- **`tools/corpus.py`** plays every experiment, both sessions and the made scene (four side by side) into
  `build/corpus/`, then writes the sample checked in, `native/tests/data/corpus/settled.jsonl`: every key once (its
  line of the most rounds over all the plays), then the plays' other lines in turn, one each, up to 1.5 MB; sorted
  by play and place, no time in it. The same plays give the same file.
- **The made scene** (`pressed.json`, `pressed_bench.json` beside the sample): a bottle of copper sulfate solution
  under dodecane, capped, warmed and left to cool. See Found.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 149.1 | `run_processes`: one body for `step` and `advance` | Done |
| 149.2 | `Settled`, `set_settle_observer`, `settle_cell`; `Cost`, `set_cost_clock`, `costs`; the lab's pass-through, `check` and `lab` | Done |
| 149.3 | `chem_tool pace`: `cost`, `cost_all`, `--corpus`, `--no-samples`, `session:`, `scene:`; `tools/pace_survey.py`'s column | Done |
| 149.4 | `tools/corpus.py`; the sample checked in; its tests | Done |
| 149.5 | GAME_SPEC §3, `docs/ARCHITECTURE.md`, CHANGELOG | Done |
| 149.6 | The commit gate, the pre-land, the user's sign-off; the roadmap's row marked | Done: signed off 2026-12-03 ("Approved, land 149 and proceed") |

## Tests

- `corpus: every settling kept from the experiments, its cell made again alone, settles to the state that was left,
  to the quantum (Stage 149)` (`native/tests/test_corpus.cpp`): for each line, a world of that one cell
  (`World::Builder`: its amounts, its particles, its energy by `set_energy` as a save's loader sets it, the room's
  pressure), `settle_cell`, and the state left equal to the line's in every amount, the energy and every particle
  count. The observer is told once, of the line's state before, its rounds and its `joint`. The world's own record
  of the cell (`rigid`, `sealed`, `layer`, `pressed`, `volume`, `room`, `over`, `cushion`) is checked to be the
  line's before it is settled.
  - A rigid cell that was open stands beside an empty elastic cell, a gas edge between them: the world keeps
    `sealed` from its edges (V3). It is built as a saved world (`set_saved`, a spill): mid-step it may hold more
    than fits.
  - A layer stands under an empty top, the top sealed where the layer was pressed (`set_layer_pressure`), else
    open.
  - A tube's cell is built as a saved tube's (`set_slug`).
- `corpus: the comparison fires ... (Stage 149)`: a line with one amount of what was left a quantum off, its energy
  a quantum off, its rounds one off, one amount of what was met a quantum off, or a solid's grains one off, is
  told as not what its cell settles to.
- `corpus: an observer of the settlings and a clock on the step's parts change nothing of a step ... (Stage 149)`:
  twelve of the corpus's cells stepped three times with an observer and a counting clock and without, state for
  state; the clock's readings all given to the parts; no clock, nothing measured.
- `step cost: a lab with a clock on its steps' parts and an observer of its settlings is the lab without them,
  digest for digest ... (Stage 149)` (`native/tests/game/test_step_cost.cpp`): the demo's malachite heated for a
  minute in two labs; the parts' names; a lab loaded from a save measures nothing and tells no one.

## Measured

2026-12-03, an Apple M-series laptop shared with other sessions' gates (a load of 40 on 12 cores).

**The plays.** `python3 tools/corpus.py --jobs 4`: all 69 experiments to their ends in 6 min 55 s (557 s of CPU;
alum and ammine 232 s each), the two sessions and the scene in 6 s more. None left out.

| | |
|---|---|
| Settlings seen | 5,654,884 |
| Keys (standing and species held) | 666 |
| Lines kept by the plays | 2,813 (2.85 MB) |
| Plays that make no settling | 9: beer, boyle, carbonate, divider, hydrate, kc, manometer, salts_ph, spectra |

**The sample checked in**: 1,557 lines, 1,499,722 bytes, from 63 plays, every one of the 666 keys.

| | |
|---|---|
| By standing | 1,429 open (1,384 a rigid vessel open to its room, 35 elastic, 10 a layer), 124 sealed (22 of them a tube's cell), 4 pressed |
| The joint solve took part | 938 |
| Rounds | 2 in 484 lines, 3 to 9 in 978, 10 to 99 in 84, 100 or more in 11; the most 775 |
| Species in a cell | 1 to 30, the median 11; 119 species in all |
| A solid there | 457 lines; one appears in 15, one is used up in 3 |
| A number past 2^53 | 9 lines |
| A room not at one atmosphere | 5 (the mountain's, 70 kPa) |
| The most lines from a play | ammine 171, alum 78, hardness 57, copper_cycle 54 |

**Every line kept is made again exactly**: all 2,813 (the sample's 1,557 in the gate), in 0.4 s for the three
cases. Stage 132's cases are among them: alum's acid on hot aluminate (step 6: 775 rounds, and 166), the ammine
salt in ethanol with its copper hydroxide (step 7: 183 rounds) and its wash (step 12: 733 and 265).

**Where a sample's cost goes** (`tools/pace_survey.py --jobs 3`, twelve experiments; each one's worst sample):

| experiment | worst speed | steps | where its cost goes |
|---|---|---|---|
| copper_cycle | 1.5x | 2,400 | check 56%, equilibria 13% |
| bell_jar | 2.8x | 784 | equilibria 72%, check 21% |
| buffer | 5.9x | 555 | check 57%, equilibria 12% |
| ksp | 6.4x | 289 | check 61%, heat 9% |
| precipitate | 6.4x | 896 | check 50%, equilibria 28% |
| demo | 7.4x | 705 | check 52%, equilibria 17% |
| titration | 10.8x | 288 | check 56%, equilibria 18% |
| mixtures | 15.3x | 63 | equilibria 70%, check 20% |
| thermometer | 15.6x | 119 | closure 57%, check 19% |
| syringes | 18.5x | 63 | closure 50%, check 24% |
| hydrate | 23.7x | 872 | check 60%, lab 9% |
| boyle | 451.0x | 63 | check 51%, lab 22% |

**The same with no lab checking** (`LAB_CHECK=0`; the steps are the same):

| experiment | worst speed | where its cost goes (the five largest) |
|---|---|---|
| bell_jar | 3.6x | equilibria 92%, heat 3%, lab 2%, guide 1%, react 1% |
| copper_cycle | 4.3x | equilibria 35%, heat 22%, lab 16%, react 8%, guide 7% |
| precipitate | 13.3x | equilibria 59%, heat 12%, lab 9%, react 7%, guide 5% |
| demo | 16.2x | equilibria 38%, lab 26%, heat 16%, react 6%, guide 6% |
| thermometer | 19.7x | closure 71%, ports 6%, close 6%, lab 4%, equilibria 4% |
| ksp | 19.8x | heat 27%, equilibria 23%, lab 22%, guide 10%, react 6% |
| mixtures | 21.8x | equilibria 90%, lab 4%, heat 4%, guide 1%, react 1% |
| buffer | 22.5x | equilibria 31%, heat 23%, lab 22%, react 8%, guide 7% |
| syringes | 28.2x | closure 69%, lab 20%, heat 4%, guide 2%, ports 1% |
| titration | 31.6x | equilibria 47%, heat 18%, lab 15%, guide 8%, react 5% |
| hydrate | 103.8x | lab 25%, heat 21%, equilibria 15%, react 13%, guide 8% |
| boyle | 1631.4x | lab 48%, heat 25%, closure 8%, react 7%, begin 3% |

**Held**: both sessions reproduce their records digest for digest; `chem_tool pace` on boyle, calorimeter,
bell_jar, capillary and galvanic_cell gives the same samples, steps and reasons as before the stage; the pace
floors of boyle, bell_jar, calorimeter, titration, demo, thermometer, syringes, precipitate and copper_cycle pass
(`tools/check_pace.py`); the core's conservation sweeps pass; the commit gate's fast tier passes whole
(`GATE_TEST_BUDGET_S=0`); a play's corpus file is the same played again, and with
samples as without. The clock costs 138 ns a reading here (the thread's CPU time), about 4 µs a step with the lab's.

## Found

- **A pace sample checks every invariant on every step, and that is half its cost.** A sample's copy is a lab
  loaded from a save, and a lab checks unless told not to. The screen checks one step a frame (`ui.cpp`, Stage 36).
  So `check` is 50 to 61 % of the worst sample in eight of the twelve above, and with no checking ten of the twelve
  are past 10x where six are with it. `data/pace.json`'s records and the count "22 of 69 under 10x" are of checked
  steps. Nothing is changed here (the floors stand as recorded); see Open.
- **A settling reads the cell and nothing else.** Every line is made again from the cell alone, so `project` reads
  only the cell's state, its meta and the tables. By the code, of the meta: `sealed`, `rigid`, `reservoir` (the
  standing); `volume` where it is sealed or pressed; `over` and `cushion` where it is pressed; `room` always. An
  open cell's `volume` is not read: its filling comes after.
- **A settling moves no energy**: in no line does the energy differ (a transform is at fixed enthalpy).
- **A settling that moves takes two rounds at the least**: the round that moves and the round that finds nothing
  more. None reaches the 1,024 it may take.
- **A precipitate's grains are counted at its first reach, not at its balance.** Where a solid appears, `project`
  sets its particles from the amount the first transform made, and later rounds change the amount without counting
  again. In ammine's step 15 a copper hydroxide of 3,861 quanta has 114,137 grains, the count of the 65 quanta its
  first reach made; in its step 6 one of 368,763 quanta has the grains of 17 million quanta, most of which the
  rounds after dissolved again. A solver that takes the cell to its balance in one transform gives another count.
  The sample has 15 such lines. (The equilibria do not read a solid's grains: they only write them.)
- **No play has a sealed vessel's layer that settles.** Of the 69 experiments and the two sessions, none gave a
  line of the pressed standing: their sealed vessels are one cell, or their layers never move. The corpus's own
  made scene gives 4 (a capped bottle of two liquids, warmed and cooled). It is labelled `scene:pressed`, and is no
  session of the game.
- **The screen may put another lab in its lab's place** (a take refused is the lab as it was before, loaded:
  `ui_press.cpp`). An observer is the lab's, so `chem_tool pace` sets it again after every gesture and frame.

## Open

- **Whether the pace samples should check.** With checking, the survey measures a step no host takes at 10x.
  Without, it would no longer hold the checks' cost (T-CORE-2's aim: a checked step from 4.3 unchecked ones toward
  1.5). A change moves every record in `data/pace.json`: the user's choice.
- **The pressed standing rests on a made scene alone**, four lines of one bottle. A wider set wants a scene (or an
  experiment) whose sealed layers boil and dissolve.
- **The grains of a precipitate** (above) are the only part of a line a one-transform solver cannot give as it is.
  T-CORE-6 restates the count (from the amount left, likely) or keeps the first reach.
- **The closure's own equilibria are in `closure`**, and the spill's in `overflow`: `equilibria` is the settling
  outside them. The fast equilibria's whole share needs `project` timed wherever it is called, two readings a
  call.
- **The result cache keys the corpus's test by its binary** until main's verification maps what it reads
  (`tools/impact.py`): a corpus changed alone, on a branch, is not run again by `make gate`. Run
  `chem_tests -tc="corpus:*"` after `tools/corpus.py`.
- **`cost_all` weighs every sample alike** (ten of the lab's seconds each), not the play's own time.
