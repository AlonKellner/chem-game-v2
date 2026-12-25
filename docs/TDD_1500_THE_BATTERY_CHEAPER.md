# Stage 1500: the battery cheaper (T-CORE-11b)

GAME_SPEC §3 (speed across the board), §4.3, §8 (fast equilibria), §18 (P1, a new RS1). ROADMAP T-CORE-11b: since
Stage 704 `battery`'s left half-cell holds 2 layers of liquid where it held 1. Its pace has been recorded at 1.54x since
Stage 909, under the inbox's request 624 (the user's behalf, 2026-12-23), and a later stage was to bring it back.

This is the design stage (2026-12-25). It holds the measurements, the design, the failing tests (guarded off) and the
plan. No implementation is committed. The build is tomorrow's.

## 1. Measured (2026-12-25, main 5a4972cf3b, the Mac, a busy machine)

Main's tip as this worktree began (e88ed68ff9) is nine commits later, and none of them touch the kernel. The build
slots were full (a build was refused at 344 s and 593 s), so every figure below comes from the
`stage-film` worktree's `native/build-core/chem_tool`, which was read and never rebuilt.

### 1.1 The pace (`chem_tool pace battery -v`)

| | Whole run, instructions | Steps | Dearest sample | Steps a sample |
|---|---|---|---|---|
| Before Stage 704 (data/pace.json, before 909) | 10.57e9 | 1069 | 0.662e9 | 66 |
| Recorded since 909 (1.54x, request 624) | 16.35e9 | 1069 | 1.031e9 | 66 |
| Measured today | **18.63e9** (1.76x the old figure, 1.14x the record) | 1069 | 1.161e9 | 66 |
| 100x: before 704 / recorded / today | 2.685e9 / 4.012e9 / 4.686e9 | 344 / 344 / 344 | | 40 |

- **The step count did not move.** There are 1069 steps at 10x and 344 at 100x, before 704, at 909 and today. All of
  the extra cost is work per step: 9.89e6 instructions a step before 704, 15.3e6 at 909, and 17.4e6 today.
- **What holds the guide.** At 10x, 59 of each sample's ~62–66 steps are at the cap. The trace `zinc_ion` in
  `pot1.right1` (zinc crossing the divider into the copper side) holds the other 3–5. At 100x the same trace holds 30–34
  of the first parts' 36–40 steps, and about half of the ten-minute wait's 11–13. Neither changed with 704: the step
  counts are the same.
- **The cost by part** (`cost_all`, 10x / 100x):

  | Part | 10x | 100x |
  |---|---|---|
  | check | 27.1 % | 10.6 % |
  | stratify | 20.6 % | 26.6 % |
  | lab | 17.9 % | 21.2 % |
  | equilibria | 14.0 % | 17.0 % |
  | circuit | 6.6 % | 8.3 % |
  | react | 4.8 % | 5.9 % |
  | heat | 2.9 % | 3.4 % |
  | begin, guide, overflow, close, exchange | ≤ 2 % each | ≤ 2.3 % each |

### 1.2 A sampled profile (`sample`, 40 s of `pace battery --no-samples`, 24,514 samples; inclusive)

| Where | Share | Of it |
|---|---|---|
| `Simulation::stratify` | 24.4 % | `sideways` 6.3 (thermal 1.4, diffusion_moves 1.3, activity_drift 1.2); the column's implicit solve (`$_47`) 3.4, a third of it allocation in `linear_step`; `carry_profiles` 2.9; `note_layers` 2.5 (all self); `share_out` 0.6 |
| `Simulation::settle` → `project` → `EquilibriumSolver::settle` | 18.9 % | `open_from` 11.3; `thermal_state` 1.8 |
| `lab::Lab::Impl::set_walls` | 13.8 % | **`chem::split_offset` 6.8 % (self)**; liquid_m3 1.6; profile_wall 1.5 |
| `chem::excess::first` (Pitzer `at_25`) | 14.5 % | through `kept_thermal` → `matter_sums` 4.8, `EquilibriumSolver::open_from` → `activities` 4.6, `thermal_state` → `matter_sums` 3.1, `activity` 0.6, P1's and react's `AffinityProbe` 0.7 |
| `Simulation::conduct` (the circuit) | 7.1 % | `solve_circuit` itself 0.7 |
| `Simulation::react` | 5.4 % | |
| `lab::Lab::Impl::set_stirring` | 4.7 % | the lab's `settle` 2.9, `follow_strata` 1.6 |

This run took no samples, so it checked no step (`check_all` 1.5 %). A second profile, of the pace as it is recorded
(45 s, 33,930 samples), puts `check_all` at 2.4 % of the time, of which P1 is 39 %, T1 14 %, T2 10 %, J3 and J4 9 %
each. Pace's own count, by instructions, gives "check" 27 % at 10x, from the sample windows, where every step is
checked. So the shares above are shares of the unchecked work. **In pace's terms each is about 0.73 of itself.**

The excess model is shared: one cell's Pitzer sums are evaluated three or four times a step at the same state, by
`kept_thermal`, `thermal_state`, the solve's `activities` and `activity`.

`split_offset` is a 60-round bisection, each round a `disc_left` (the core's own `acos` and `sqrt`). `set_walls` calls
it for every split vessel on every step, and its share never changes. `split_chord` already keeps its last answer;
this caller does not.

### 1.3 Where the extra cost goes

- **The second liquid layer.** Since 704 each pot has 3 liquid cells instead of 2, so the battery has 6 instead of 4.
  Each is solved by the settle, its excess heat summed, its walls and knots set, its link to the next layer solved
  (909's front), its profile carried, and its equilibria checked by P1, every step. A third more cells, plus the
  front's own machinery, gives most of 1.54x.
- **Not the circuit:** 6.6 %, and its solve under 1 %.
- **Not the step count:** the same 1069 / 344.
- **The rest since 909** (1.54x became 1.76x) is main's own drift, which `make pace-hold` lets through up to a quarter.
- Before 704 no breakdown by part was recorded, and with the slots full no build from before 704 could be made. So the
  split between "the extra cell" and "the drift" is an estimate, from the share of the work that scales with liquid
  cells.

## 2. The design

The user's rule (REDESIGN §3, Stage 1048): the fewest cells that stay realistic, and a cell splits only by a measured
test. Stage 909 asked whether the left's light cap deserves its cell, and the answer is yes. A 2 mL copper-rich cap
over 100 mL of zinc sulfate fails a uniform shape's fit by some 40 units of `SPLIT_ABOVE`, against a bound of 1. Folding
it back into one cell would be the unrealistic one, the copper spread through the zinc side, so **the two cells
stay**.

What changes is what a cell costs while it barely moves. There are three parts, each general, none special to the
battery, a split vessel or a field:

### 2.1 Part A: answers kept, not asked again (exact; no digest moves)

- **A1. `split_offset` kept by its share.** It keeps its last share and answer, as `split_chord` does
  (`thread_local`, one split's share asked again and again). The same bits, so nothing moves. This is about 6.8 % of
  the battery, and every split vessel gains (sides, divider, galvanic_cell, the electrolysis benches).
- **A2. The excess model's answer kept by the cell's matter revision and temperature.** Today a cell's excess sums are
  asked by `kept_thermal`, `thermal_state`, `activities` and `activity`. Instead, one per-cell memo keyed by (matter
  revision, the temperature's bits, the mixture's subset) holds `excess::first`'s result, and each of them reads it.
  This is the shape of `sums_` (Stage 75) and `present_` (Stage 168): a memo, not state, so it is neither saved nor
  digested. The same bits. About 5 % of the battery, out of the 14.5 %: the calls inside the solve's own rounds see a
  new state each round, so they stay.

### 2.2 Part B: a cell rests near the state it last settled at (moves digests)

Stage 64's rest key (`rest_key_`, `project`) skips a cell's fast equilibria where the cell is *the same* as when it
was last found at rest: the same matter revision. In the battery no cell is ever the same. The current takes 2.6e-8 mol
of zinc a step from 0.1 mol, 909's front and the divider move a little across every link, and the level's trickle lands
a parcel. So every liquid cell is solved every step, at a cost that does not depend on how little it moved.

- **The rule.** A cell rests while it lies within `REST_BELOW` of the state it last settled at:
  - by `contrast` (strata.cpp's measure, in units of what is worth a layer: a kelvin, or a thousandth of the
    solution's mass in what is dissolved): `REST_BELOW = 1e-3` of that unit, so 1 mK, or a millionth of the
    solution's mass;
  - and with **no species present that was absent** at its last settle (a component cannot be projected from nothing);
  - and with no change of standing (sealed, pressed, a face to a gas), and no edge of the activity model crossed
    (`at_edge`).

  A resting cell is not solved. What transfers brought stays as the species they brought. Every limit of the rule is
  written here, before any number is measured (the inbox's rule: a limit widened afterwards is a loosening).
- **The key.** `ThermalKey` keeps the cell's amounts and temperature at its last settle in release builds too (today
  only debug builds keep them). That is one `SparseCounts` a cell. The distance is measured from the key, never from
  the last step, so error never builds up past the bound.
- **Off is a limit.** `REST_BELOW = 0` is today's rest key, bit for bit (REDESIGN §3: off a limit, never a part taken
  out). `Simulation::set_rest_below(double)` sets it for a test, and a knob may follow later.
- **P1 restated** (GAME_SPEC §18, written first): a resting cell's reaction is within P1 when its affinity is within what
  the change since its last settle can move it:

  > |A| ≤ R T Σᵢ |νᵢ| (|nᵢ − kᵢ| + N) / nᵢ

  Here kᵢ is each species' amount at the rest key, and N is today's rounding term. A cell that was solved is held to
  today's P1 unchanged.
- **RS1** (new, exact): every cell a step left resting lies within `REST_BELOW` of its rest key and holds no species its
  key lacked. The trace carries it: `StepTrace::rested`, a `Rested` for each resting cell, holding the cell, its contrast from
  the key, whether a species appeared, and the key's amounts (`SparseCounts key`, which P1 reads). `contrast` becomes
  public (`chem/sim.hpp`).
- **What it saves in the battery** (estimated from the profile). Of the 6 liquid cells, the two zinc bulks move about
  3.6e-8 of their mass a step and rest some 28 steps at 10x between solves. The copper bulks are as slow. Each cap takes
  the trickle's parcel into a copper-rich cap of almost its own composition, and rests a few steps at a time. The
  `zinc_ion` trace on the right counts by its mass, a few nanograms a step, so it rests too. Settles fall by 80–95 %,
  which is 12–16 % of the profiled work (settle 18.9 %, with its `thermal_state`), 9–12 % in pace's terms. `check` is
  unchanged: P1's probe still reads every cell, and RS1 is cheap.

### 2.3 Part C (not in this stage, asked): the guide on an implicitly solved link

At 100x the trace `zinc_ion` in the receiving cell holds the guide, by its share of itself. Stage 909's note gives the
alternative: "a later stage has the guide judge what a front carried against the two layers' difference, not the
receiver's content". The exchange across a front and a divider is solved implicitly (Stage 452), so the guide's 2 %
of a receiving trace is an accuracy limit, not a stability one. This would cut 100x's steps in the battery's first parts
(30–34 of 36–40 are held by it), and in divider and density_column. It moves step counts and so every digest of those
experiments. It is a step-error question, T-CORE-15's ground, so it is proposed to the inbox and not built here.

### 2.4 Considered and not taken

- **The cap folded into the bulk as its profile** (one cell, with a "cap" of per-species shares): this is a cell under
  another name, which REDESIGN §3 forbids. It fails the fit test by ~40 units against 1, and it puts the copper where
  the zinc rod reads it. Stage 909's choice (request 570: two layers with a front on their link) stands.
- **Merging thin parcels into a neighbour**: withdrawn in Stage 909 (battery 2.63x, divider 10x dearer).
- **704's landing off**: battery back to its record, and the sides beaker's 0.47 % copper through its water again.

## 3. The expected saving

Pace's terms: the profile's share times 0.73, since pace's "check" (27 % at 10x) is mostly P1 on every cell, which
none of the three parts removes.

| Part | The profile's share | Battery's pace at 10x | Digests |
|---|---|---|---|
| A1 `split_offset` kept | 6.8 % | −5 % | none |
| A2 the excess memo | 4–6 % | −3 to −4 % | none |
| B resting cells | 12–16 % | −9 to −12 % | most experiments with solutions (below) |
| **All** | | **−17 to −21 %**: 18.6e9 to 14.7–15.5e9 | |

This brings the battery to 0.90–0.95x of its record (16.35e9), and 1.39–1.46x of its figure from before 704 (10.57e9).
The ceiling is written lower by `make pace-work ONLY=battery` at the measured figure, and its `work_why` is kept only
while the figure stays over 1.25x the old one. **This stage alone does not bring the battery back to its figure from
before 704.** Getting there also needs:
- main's drift since 909 (+14 %) found, on its own;
- P1's cost on the sixth cell. The check counts 27 % in pace's terms, so a cheaper P1 (one excess evaluation per cell,
  A2's, already counted; or P1's verdict kept by a cell's matter revision where neither the state nor the
  temperature moved) is the next lever;
- at 100x, Part C.

The honest figure is measured in 1500.1 and 1500.3, and the ask says it. The 100x figure
falls by the same parts (A1 and B a little less, since stratify's share is larger there). Every experiment gains
from A, and every experiment whose cells take small transfers between settles gains from B.

## 4. Invariants (GAME_SPEC §18)

| Id | Statement | Tolerance | Self-test |
|---|---|---|---|
| RS1 | A cell rests only near its last settle (Stage 1500; `chem/invariants.hpp`): each cell the step left resting (`StepTrace::rested`: the cell, its contrast from its key, whether a species appeared, the key's amounts) lies within `REST_BELOW` of its rest key by `contrast`, and holds no species its key lacked | exact (the bound) | fires on a rested cell 2 × `REST_BELOW` from its key, and on one holding a species its key lacked (`rest: RS1 fires on ...`) |
| P1 (restated) | as today, but a resting cell's reaction may stand within R T Σ\|νᵢ\| (\|nᵢ − kᵢ\| + N)/nᵢ of its balance | the bound | fires on a rested cell whose affinity is past that bound (its key moved back to the state, the amounts left) |
| MEMO (test, not an invariant) | a kept answer is the model's: `split_offset` and the excess memo return the model's bits | exact | a memo given a stale key differs (the memo's own key test) |

## 5. Tests (`native/tests/test_battery_cheaper.cpp`, guarded off by `CHEM_STAGE_1500`)

The convention is Stage 1498's: the file builds to no case until the stage builds the API. The build then removes the
`#if`, its `#endif` and the alias. The cases:

1. `cheaper: split_offset kept by its share is the bisection's, bit for bit, shares asked in turn (Stage 1500)`
2. `cheaper: the excess model is asked once per cell state: a battery's step asks it no more than its liquid cells' solve rounds and one each (Stage 1500)`
3. `cheaper: a cell moved under REST_BELOW since its last settle is not solved again; past it, it is (Stage 1500)`
4. `cheaper: a species absent at a cell's last settle wakes it, however little arrives (Stage 1500)`
5. `cheaper: REST_BELOW nought settles as today: every liquid cell that changed, each step (Stage 1500)`
6. `cheaper: the battery's two cells drive the diode the same current resting as at REST_BELOW nought, within 1e-4, and lose zinc alike (Stage 1500)`
7. `cheaper: the battery settles under a quarter of its liquid cells a step over two minutes (Stage 1500)`
8. `cheaper: RS1 holds over the battery's two minutes, and fires on a rested cell past its bound and on a species its key lacked (Stage 1500)`
9. `cheaper: P1 restated fires on a rested cell whose affinity is past what the change since its key can move it (Stage 1500)`

Cases 1 and 4 would hold on main today. They guard what the memo and the rest must keep. The others fail
there, or do not build.

The syntax was checked with the define on, against main's headers (`-fsyntax-only`): the only errors are the planned
names (`REST_BELOW`, `set_rest_below`, `StepTrace::rested`, `Rested`, `check_RS1`, `excess_evaluations`).

The lab's own and the experiments' tests are unchanged: `battery`, `galvanic_cell`, `divider`, `sides` and
`electroplating` played strict, and Stage 140's and 909's tests as they are.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1500.0 | The measurements, the design, the guarded tests | done (this document) |
| 1500.1 | A1 and A2, exact: `make check`, `make quick`, `chem_tool pace battery` (the saving measured), no digest moved (`make verify-check` on a few) | |
| 1500.2 | B: the key in release, the rule, `set_rest_below`, `StepTrace::rested`, RS1, P1 restated, GAME_SPEC §8/§18; the guard removed | |
| 1500.3 | Pace measured: battery, divider, sides, galvanic_cell, electroplating, alum (the longest), `make pace-work ONLY=battery` (its `work_why` gone) | |
| 1500.4 | `make records` (the digests on the runners), the approvals list for readings beyond resolution; ROADMAP T-CORE-11b; CHANGELOG; ARCHITECTURE | |
| 1500.5 | The ask (Part C named as left out, and asked) | |

## 7. Records expected to move

- **A1, A2:** none. The same bits, held by `make verify-check` on battery, sides, divider and one unsplit experiment
  before B begins.
- **B:** the digest of every experiment where a liquid cell takes a transfer smaller than `REST_BELOW` between solves.
  That is nearly all of them: every solution under a current, a front, a divider, a slow evaporation, a trickle.
  Readings should stay within resolution. A reading moves by what the speciation of a millionth of a cell's mass can
  move it, so pH by about 1e-6, and a potential by microvolts. Any reading beyond resolution goes to the approvals list
  (land first, approve after, Stage 597). The gases' and solids' experiments with no liquid gain nothing and move
  nothing.
- **Pace:** battery lower; the others lower or held. No experiment can take more steps: the guide is untouched.

## 8. Risks

- **P1's restatement is the user's ground.** P1 is a tolerance invariant whose limit is the rounding. Part B widens it
  for a resting cell by the change since the last settle, and that is a limit moved. It is written here first, and it
  is asked at sign-off (or before 1500.2, if the inbox prefers). If it is refused, Part A alone lands (−8 to −9 % in pace's terms), and
  B becomes a smaller rule: a resting cell is solved with one Newton round from its key's speciation.
- **Hidden thresholds.** A cell resting near a solubility edge could miss a precipitate's first quanta by up to
  `REST_BELOW`. The "no new species" rule wakes it once the solid's species is made, but not before. The ksp and alum
  experiments' readings are the check.
- **Heat.** A resting cell's heat of reaction from the unsolved speciation is skipped too. It is bounded by the same
  1e-6 of the mass times the reactions' enthalpies, which is micro-joules. The entropy check (T2) reads the settle's
  entropy: a skipped settle makes none, so it stays one-sided.
- **The A2 memo's key.** A temperature changed by conduction alone keeps the matter revision, so the key needs the
  temperature's bits as well.
- **Saves.** The rest key is a memo, so a loaded lab settles each cell once on its first step, as today. A save and load
  mid-rest gives the same digest only if the key's absence is the same as a fresh settle's answer, and it is not. Stage
  177's "loaded goes on alike" tests may then move. Then the key is declared state (saved), or the loaded lab settles at
  load. The build decides by the test, and the TDD will say which.

## 9. Open questions (for the inbox, before 1500.2)

1. **P1 restated for a resting cell** (§2.2, §8): may the build widen P1 by the change since a cell's last settle? If
   not, Part A lands alone and Part B becomes the one-round warm solve.
2. **`REST_BELOW = 1e-3` of a layer's unit** (1 mK, or 1e-6 of the mass): written before any measurement. Is that the
   bound, or should it be tighter?
3. **Part C**, the guide on an implicitly solved link (100x: the `zinc_ion` trace on the copper side holds 30–34 of 36–40
   steps). Is it a stage of its own, under T-CORE-15?
4. **The target.** This stage measures to about 0.9x the battery's current ceiling, still ~1.4x its figure from before
   704. Does T-CORE-11b close at that, with its `work_why` naming what is left (main's drift since 909, P1's cost on
   the sixth cell), or stay open?
5. **The prototype was not run.** The machine's build slots were full all session, and a build was refused at 344 s
   and 593 s, so every saving above is an estimate from the profile. 1500.1 measures A first, exactly, before B is
   begun.
