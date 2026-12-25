# TDD 1376: a dissolved species judged by its components' share (design)

A design, measured on a local prototype; no code of the stage is written yet. Stage 1345 found the step guide holding
alum's burner step ("Until its water is gone", step 26) on a species the fast solve sets again every step: the dish's
aluminium hydroxo ion, a few quanta of its aluminium, held 962 of its 1520 steps, and the play's worst sample cost 12.9x
main's (`docs/TDD_1345_TRACE_FILM_SETTLE.md`, "What is left"). This stage judges such a species by the pool of the
masters it is made of, not by itself, and keeps every reading a probe makes at its resolution.

Base: `stage-1345`'s tip (8ba3d73d7b, Stage 773's alum film on main's merge). The prototype is a switch in one build
(`CHEM_GUIDE_POOLS`, unset: the base, digest for digest), so base and candidate are the same binary.

## Where the guide judges a species' share (question 1)

`Simulation::guide_after` (`sim.cpp`) judges each measured cell's species by

    share = |now - was| / (limit * max(least, max(now, was)))

and notes the largest. `limit` is the share a step may change by; `least` is the floor under which an amount is held by
something larger than itself. Every place a species' measure is set:

| Rule | Where | What an amount is measured against |
|---|---|---|
| GUIDE_SHARE (Stage 117) | the cell loop and the group loop | 2 % of the larger of before and after |
| GUIDE_FLOOR, GUIDE_QUANTA (Stage 117) | `floor`, each loop | at least 1e-6 of the cell's matter, and 1000 quanta |
| loose, `apart` / `measured` (Stages 161, 175) | `loose`, `loosely` | a half (took from an outlet, no rate read it) or a tenth (its rates measured) of a condensed species |
| a gas (Stages 166, 195, 342, 515, 998) | the `is_gas` branch | its fraction, or the whole gas, at 6 %; a trace by 1e-4 of the gas |
| dissolved_gas (Stage 256) | `limit` | a gas's dissolved form (CO2(aq), NH3(aq)): 1 % of itself |
| a liquid's trace (Stage 256), by its room (Stage 712) | `trace_floor`, `room_holds` | 1 % of the larger of the cell's matter and what its room holds |
| a solid whose grains no law reads (Stages 479, 515, 773) | `trace_floor`, `grains_read` | 1 % of the cell's matter |
| a shrinking solid in a liquid (Stage 1205) | `trace_floor`, `wetted` | 1e-4 of the cell's matter |
| a trace solution (Stage 773) | `trace_solution` | what is dissolved in a solution under 1 % of its cell's matter: 1 % of the cell's matter |
| a rated reaction's driver (Stages 175, 479, 620, 1205) | the `guide_rates_` loop | its driver's own change, weighted by how much of a species the extent was |

A dissolved species that is none of these (no trace, no gas's form) is held by 2 % of itself, down to the floor: the
dish's hydroxo ion is that. The components' measure fits as one more term of the `max` in the denominator, in both
loops, for a dissolved species alone (the cell loop's `note(d / (limit * max(least, own)))`, the group loop's `share`),
beside `least`: no rule is replaced, and a species none of them takes is judged as before.

## What a component is (question 2)

Three candidates in the kernel:

- **The table's elements** (`SpeciesDef::atoms`): general, but too coarse. Hydrogen and oxygen are mostly water's: the
  hydrogen ion's "pool" would be the solution's water, and a pH would be free to move by 2 % of the water a step.
- **The reactions' conserved rows** (`chem/components.hpp`, `components_of`): exact, but a basis over the rationals of
  what a cell's reactions conserve, found per cell's set of reactions; its rows are combinations (no row need be "the
  aluminium"), and they carry water and the proton too. Not cheap per step, and no row is a reading's.
- **The masters** (`SpeciesDef::basis`, Stage 64, GAME_SPEC §4.6): every dissolved species as whole numbers of master
  species, water making up the rest (AlOH2+: Al3+ 1, H+ -1; HCO3-: CO3 2- 1, H+ 1; NH3: NH4+ 1, H+ -1; methyl orange's
  acid form: its ion 1, H+ 1). A master is its own (H+, Na+, CO3 2-, an indicator's base form). The table checks each
  basis against the species' charge and atoms (`species.cpp`), and the lab already reads matter by it (`formula_units`).

**The choice: the masters.** They are the table's own statement of which dissolved species are one family, they are
static (built once beside `guide_dissolved_gas_`, in `guide_before`'s first call), and the per-step cost is one pass
over the cell's species summing a few counts. A master is a **pool** where no basis counts it below nought: the proton
(counted -1 by the hydroxide, -4 by the aluminate) is the one master of the data that is not (16 bases count it so);
found, not named, so an electron or another such master would be excluded the same way. The pool of master m in a cell
is the sum, over its dissolved species, of each one's count of m times its amount, the larger of before and after.

## The rule

A dissolved species is measured by the larger of its own amount and the **least, over its pool masters, of the pool
over its count of that master**, where all of these hold:

1. it has a basis (it is no master): a complex, a hydrolysis product, an acid's conjugate, an ion pair. A master keeps
   its own share (below, readings);
2. no rated reaction names it (the table's `reactions_`): a rate is taken as the cell stood when the step began, which
   is what the 2 % is for (GAME_SPEC §3); a species a rate reads keeps it. Today these are the bicarbonate, hydrogen
   phthalate, hydrogen tartrate and bisulfate ions (crystallizations), the copper tetrahydroxo ion, the aluminate,
   copper's tetraammine and dissolved ammonia;
3. it is no gas's dissolved form (Stage 256's 1 %: the mouth's exchange reads it).

The hydroxo ion is then measured against the dish's dissolved aluminium. The hydrogen ion and the hydroxide ion have no
pool master and keep their own share; so does every master.

## Readings (question 3)

The guide is told nothing by the probes: no "reads" is passed from the lab to the kernel. The probes read the cell's
**speciation** (`Lab::Impl::speciation`, `Simulation::speciation`): the cell's equilibria solved again in real numbers
from its amounts, at its temperature, so a reading is a function of the cell's conserved sums and its temperature, not
of a minor species' own quanta. A minor species reset by the solve every step is no state of its own: what it reads
moves only as its pools, the water and the temperature move, and those the guide measures.

What a longer step can still miss is a reading that amplifies its pools' change: a pH near an end point moves units for
a part in ten thousand of the titrant. That reading is the hydrogen ion's, and the rule keeps it on its own share by
construction (no pool master): 2 % of [H+] a step is 0.0086 pH, under the meter's resolution (0.01,
`data/instruments.json`). The others:

| Reading | What it reads | Kept by |
|---|---|---|
| pH meter | the hydrogen ion's activity | the hydrogen ion's own share (no pool master) |
| an indicator's colour, a spectrophotometer | the indicator's two forms | its base form is a master (own share); its acid form is pooled by the indicator, and its fraction moves by f(1 - f) of the hydrogen ion's change, at most a quarter of 2 %, a half of a percent of the indicator a step (phenolphthalein's two protons, one percent) |
| an electrode (`nernst`, `galvanic_cell`) | a metal master's activity (Cu2+, Zn2+) | a master: its own share |
| conductivity meter | every ion, by its mobility | the masters, its bulk, keep their own; a pooled species moves by 2 % of its pool at most |
| balance, volume, temperature | the cell's matter, heat | not dissolved species' (untouched) |

So no reading needs the lab to say what it reads: what a reading is most sensitive to (the proton, a master ion) is
already what keeps its own share. Were a future reading to read a non-master species alone, the rule's form for it is
the second condition widened: a species something reads at its own resolution is named by a law or a probe and keeps
its own share; until such a reading exists it is no work of this stage.

The inbox said this stage "changes a titration's pH steps too". Measured, near an end point it does not: titration,
titration_curve, vinegar, buffer and redox_titration take the same steps; the first three are their records digest for
digest, and buffer moves no reading. standardise (sodium hydroxide against potassium hydrogen phthalate) takes 6 fewer of its 1386, while its
salt dissolves ("Water, stirred"), not at its end point, its readings moved by 0.000179 of a resolution at most. The
pH holds by the hydrogen ion, which stays its own.

## Measured (question 4)

`chem_tool pace ID -v`, the 10x step's cap, in instructions; the base the same binary unswitched. Prototype: the
rule above (`CHEM_GUIDE_POOLS=4`).

| Experiment | steps | work, G | worst sample, G | steps at 100x's cap | what held its steps (candidate) |
|---|---|---|---|---|---|
| alum | 19152 -> 17798 | 413.5 -> 360.3 | 57.0 -> 30.4 | 6341 -> 4974 | dish sulfate_ion 299; dish hydrogen_ion 258; dish burnt_alum 233 |
| copper_cycle | 4633 -> 4633 | 81.0 -> 81.0 | 5.84 -> 5.83 | 2669 -> 2669 | beaker copper_oxide 635 |
| separate | 3313 -> 3310 | 21.5 -> 21.5 | 1.17 -> 1.16 | 1462 -> 1450 | dish hidden 152 |
| standardise | 1386 -> 1380 | 10.26 -> 10.25 | 0.56 -> 0.56 | 306 -> 298 | the cap 59 |
| titration | 1037 -> 1037 | 5.90 -> 5.91 | 0.56 -> 0.56 | 337 -> 337 | the cap 52; flask hidden 51 |
| titration_curve | 986 -> 986 | 5.66 -> 5.66 | 0.56 -> 0.56 | 342 -> 342 | the cap 52 |
| buffer | 1045 -> 1045 | 8.07 -> 8.09 | 1.78 -> 1.78 | 546 -> 546 | buffer sodium_acetate 68 |
| vinegar | 1236 -> 1236 | 8.85 -> 8.84 | 0.63 -> 0.63 | 494 -> 494 | the cap 53 |
| redox_titration | 1937 -> 1937 | 22.98 -> 22.99 | 1.16 -> 1.16 | 711 -> 711 | flask2 hidden 50 |
| neutralisation, salts_ph, carbonate, carbonate_curve, antacid, hardness, kc, job, lechatelier, ksp, qualitative | the same | within 0.5 % | within 0.03 G | the same | |
| ammine, iodine_clock, crystal_violet, conductivity, nernst, galvanic_cell, yield, demo, precipitate | the same | within 0.3 % | within 0.03 G | the same | |

Alum's step 26: 1520 steps -> 837; its worst sample 57.0 G -> 30.4 G, against main's record 4.41 G: 12.9x -> 6.9x;
the whole play 413 G -> 360 G. The hydroxo ion holds none of it. Every other experiment measured takes the same steps
but standardise (6 fewer) and separate (3 fewer).

What held the dish, step by step (the prototype's trace of each step's holder where it passed half its limit, `--to
27`): on the base, the hydroxo ion 6626 times, between 1,500 and 600,000 quanta against a floor of about 3,700 (the
dish's matter is some 3.7e9 quanta), falling by about 2 % a step 6357 times and rising 269 (it follows the liquor as
it dries and heats: no state of its own); burnt alum 935, the sulfate ion 783, the hydrogen ion 655. With the rule:
the sulfate ion 2296, the hydrogen ion 1160, burnt alum 1157, steam 263, and the hydroxo ion none. The sulfate and
hydrogen ions fall in nearly every such step (sulfate 2288 of 2296, the hydrogen ion 1156 of 1160): in the hot,
drying acid liquor they become bisulfate, and the sulfate is the minor form of its family (1.4e7 quanta down to
1.8e5). Both are masters, the hydrogen ion is the pH's and alum's growth reads the sulfate: they keep their own share,
and what is left of alum's 6.9x is theirs and the burnt alum's, real changes of a drying solution, not the solve's.

### Readings moved (`chem_tool verify ID --modes strict`, the base recorded, the candidate checked against it)

| Experiment | Digests | Readings moved | The largest |
|---|---|---|---|
| titration | the same, digest for digest (against the branch's own record) | 0 | |
| standardise | moved | 452 | 0.000179 of a resolution |
| alum | moved | 437 | 3.33 resolutions: the dish's temperature at "Until its water is gone" (448.09 C -> 448.42 C), the wait ending 0.5 s later (its warning 3 at 12590.3 s against 12589.8 s); the ice bath's ice 17 mg (1.7) |
| separate | moved | 490 | 11.3 resolutions: the funnel's and the flask's water at "Washed" (0.11 g), the conductivity of its filtrate 6.2 (3308 -> 3414 uS/cm) |

Also checked against the branch's own records with the candidate: buffer, a digest moved with no reading moved (the
base build moves the same digest against those records: they were made on another build); vinegar and
titration_curve the same, digest for digest.

Convergence (`chem_tool pace ID --no-samples --converge 1`: from each point, ten seconds at the 100x step's cap
against short steps, the farthest reading beyond the short steps' spread, in resolutions):

| Experiment | points | steps at 100x | the worst point | points over a resolution | where the rule changed the steps |
|---|---|---|---|---|---|
| standardise | 22 | 306 -> 298 | 4.33 -> 4.33 | 4 -> 4 | "Water, stirred", "Until it is dissolved": 43 -> 39 steps, 0.004 -> 0.007 |
| separate | 47 | 1461 -> 1450 | 13.0 -> 13.0 (the pour, step 5, the base's own) | 3 -> 5 | steps 11 to 14: 19 -> 18, 24 -> 23, 59 -> 51 steps, 0.66 -> 0.23 and 0.12 -> 0.24 |

separate's two points more over a resolution are "Washed" and "Until it has drained again" (0.001 -> 9.8, the flask's
water 0.1 g): their steps are the same (84 -> 84), and they begin from another state (the drained funnel ended 0.1 g
apart). The funnel's drain at the cap stands 9.5 to 13 resolutions from short steps on the base already (steps 5 to
7): the drain's own sensitivity at the cap, not the rule's; a stage of its own (the drain at the cap) if it is to go.
alum's survey is long (its 260 points): on GitHub's runners, `tools/converge_survey.py --remote linux alum`, before the
sign-off.

## Risks

- **A wait's end moves by a step.** Alum's and separate's moves beyond a resolution are waits until a threshold (the
  dish dry, the funnel drained) ending at another step's edge; a reading taken at that moment (a hot dish's
  temperature, the drained water) moves by what the lab does in that step. They are records to make again and list for
  the user (`make approvals`), and the convergence survey says which run stands nearer short steps.
- **A rate reading a pooled species where no rated law names it.** The rule's second condition is table-wide: a law
  added later that reads a complex makes it its own again at once (data, no code). A law reading a species through
  another (an affinity over a reaction's terms) names it.
- **A master minor in its own family** (carbonate in acid water, Cu2+ under ammonia) keeps its own share and can still
  hold a step; not freed here, on purpose (electrodes read masters).
- **The hydrogen ion still holds.** In alum's dish it is the second holder (258 steps); it is the pH's species and is
  kept (above). A dish's liquor that no meter could read (under `least_ml`) is the place a later stage could free it,
  told by the lab (no such link exists today).
- **Cost.** One pass a measured cell summing a few counts a species (MAX_BASIS), a scratch per master: under the
  guide's own 1-2 % of a sample (`cost: guide`).
- **Determinism.** Integer amounts summed in double of whole numbers below 2^53, the same everywhere.

## Test plan

Tests (`native/tests/test_guide_components.cpp`, chem_tests, each `(Stage 1376)`):

1. **A hydrolysis product is judged by its metal's pool.** A dish of alum's liquor (a few mg of water, aluminium sulfate,
   a trace of sulfuric acid) heated as the burner heats it, guided as `test_guide_dry_grains.cpp`'s `guided` takes it:
   no step's `changed()` names the hydroxo ion, and its steps are fewer than with the rule off (a `GuideLimits` switch,
   `components`, default on, so the test and M4's self-test can turn it off).
2. **The proton keeps its own.** A titration flask (sulfuric acid, sodium hydroxide from a burette) through its end
   point: the steps there and the hydrogen ion's holds are the same with the rule on and off, and the pH read between
   steps moves by no more than its resolution a step.
3. **A species a rate reads keeps its own.** A cell where a rated law names a non-master (bicarbonate crystallizing):
   the bicarbonate's measure is its own.
4. **A master keeps its own.** Copper ion under ammonia (tetraammine its bulk): the copper ion's measure is its own,
   the ammines' the copper's pool.
5. **The pool is the masters'.** A unit check of the pool's sum over a cell with several families (aluminium, sulfate
   with bisulfate, an indicator), the least over a species' masters, a master counted negatively in a basis excluded.

Invariants: no new catalogue entry. M4 (converged) is the guard: GAME_SPEC §3 asks a stage that changes the guide to
show the convergence survey before and after (`tools/converge_survey.py --remote linux`, every experiment; locally
`chem_tool pace ID --no-samples --converge 1`). M4's self-test (limits a hundredfold) stands as it is.

Records: alum's, separate's and standardise's digests move; alum and separate beyond a resolution (approvals); pace
rows: alum's worst sample down to 30.4 G (its owed row, q1310), the rest unchanged within the hold's quarter.

## Prototype (not committed)

`sim.hpp`: `guide_pools_` (per dissolved species, its pool masters and counts), `guide_pooled_` (judged by them),
scratch per master. `guide_before`: both built beside `guide_dissolved_gas_`. `guide_after`: `pools_of(list, was,
is)` summing a cell's (or a group's) pools, `pool(s)` the least over its masters, one more term in each loop's `max`.
About 90 lines.
