# TDD 160: The solve in the step (Stage 160)

The redesign's T-CORE-6 (`docs/roadmap/REDESIGN.md` §2, §4; R-CORE-1), its second part: Stage 158's switch turned
on. A lab's open cells are settled by their solve. **This stage changes behaviour**: the sessions' records are made
again, and what moved is below, reading by reading, for the user's approval.

Three things change what is measured. They are told apart in §6:

1. **A floor's contact with a film** (§2): a lab rule, found by the switch and wrong without it.
2. **The solve in the step** (§1, §3, §4).
3. **A floor under invariant P1** (§5): a check's tolerance, no behaviour.

## 1. The switch

`Simulation`'s solving is on as a simulation is made (it was off), so a bench opens at the solve's balance
(`build_settled`) and every step settles its open cells by it. `LAB_SOLVE=0` in the environment turns a lab's off:
the step's own settling alone, for a look at what the solve moves, and for harvesting the corpus
(`tools/corpus.py`), which stays the settling's record and the solve's oracle (`test_corpus.cpp` settles its cells
with the solve off). The settling stays in the step for what the solve leaves: sealed cells, pressed layers, and
the cells it has no answer for. ctest `pressure_session_unsolved` plays the pressure session that way, every
invariant checked, so that way is kept working.

## 2. Dumas, and a floor under a film

Stage 158 left one result unexplained: with the switch on the Dumas flask weighed 502.3 mg where it had weighed
521.7 (3 % less acetone).

The flask traced every ten seconds, switch off and on, is the same flask to five digits until it cools to its dew
point (51 °C) at 1,755 s. Then, with the switch on, in four seconds:

| Lab time | Flask | Acetone vapour | Liquid in it |
|---|---|---|---|
| 1,755.1 s | 50.93 °C | 0.010952 mol | none |
| 1,755.8 s | 53.94 °C | 0.010850 mol | 8 quanta |
| 1,757.1 s | 59.16 °C | 0.010680 mol | 2 quanta |
| 1,759.8 s | 61.13 °C | 0.010617 mol | 1 quantum |

The heat came from the flask's own floor: the conduction from its bottom ring into the cell went from 2.3 mJ a step
to 157 mJ a step, 68 times, as the first quanta of dew formed. `Lab::Impl::set_walls` made a floor the liquid's
(Stage 45's heated floor: convection in a liquid, boiling) where the vessel held any liquid at all:
`wet = below > 0 && liquid_m3 > 0`. A cell is of one temperature, so a floor in a liquid's contact with a cell of
vapour and eight quanta of dew heated the vapour as it would heat a pool. The gas rose ten kelvin, expanded, and
3 % of it left by the mouth.

With the switch off the same rule was there and did not show: the step's settling leaves a quantum of liquid water
in a flask of air (`water(l) 3e-12 mol` from the first step on), so the floor was the liquid's all along, and the
gas followed the glass with no jump. Neither was right: a dry flask's gas was coupled to its floor as a liquid is.

**The rule now** (GAME_SPEC §6, a vessel's walls): the floor is the liquid's by how much of it the liquid covers: all of
it where the liquid would stand a micron deep over it (`WALL_GRID_CM`, the depth the walls read a level to: no new
number), its share of that depth under it. By the rest, the floor's heat goes through the film into the gas over
it: the liquid's contact and a dry floor's in series. A bed of grains on the floor takes its fluid's conductivity
by the same share.

- A vessel with a micron of liquid or more on its floor is as it was, to the bit: the pressure session reproduces
  its record digest for digest with this rule alone.
- First written as the liquid's share of the cell's heat capacity (no constant at all): but then a pool's floor
  lost a thousandth of its contact to the gas over the pool, every vessel's digest moved, and a person-paced test
  (gravimetric) lost its timing. Coverage is the floor's, not the gas's.

With it, Dumas weighs 521.7 mg with the switch off and on, and the two flasks hold the same to four digits.

## 3. The whole state, again

Stage 158 made a sum's own species the largest where the sums' numbers were whole, and otherwise let a species that
stood in a sum with a fraction lead it (`whole_basis`). In the core's random worlds (the sweeps: reactions of two
and three of a species, amounts of 1e14) that made small species by difference from large ones, and a large amount
is known no nearer than a part in 1e13 of it:

- a gas of 1.67e14 quanta, told a quantum off, made two quanta of a solid 1.6 MJ/mol from forming (P1);
- a liquid of 1.13e14 made ten quanta of another against the cell's entropy (T1, by 4.9e-9 J/K).

Now (`make_whole`):

1. **A sum's own species is always the largest** (`in_basis`). Its numbers may be fractions (a dimer's sum led by
   the dimer holds its monomer by halves): each sum is kept as whole numbers over a divisor (up to 360).
2. **Every sum must divide.** The others are rounded to their nearest whole amounts; where a sum is then left with
   something over its divisor, the species of it nearest its own amount the other way is rounded that way, among
   those that leave no other sum worse (a species the cell and the answer hold none of is not there to be
   rounded). Where that finds no way, Stage 158's exchange is the fallback.
3. **A solvent's last quantum.** A dissolved species needs a liquid (X2). The last of a solvent has activity
   nought and never leaves: the answer holds a share of a quantum of it, which whole is none. Where the cell would
   hold a dissolved species and no liquid that dissolves, the liquid the answer holds most of keeps a quantum, as
   the settling leaves it one (the sweeps: a liquid gone to a solid under two quanta of a solute).
4. Then, as in 158: the range's edge, a small own species' give-back, the second tier.

The corpus: 1,419 of 1,429 open cells are given a whole state (1,414 before: the five with "no basis of whole
numbers" have one now), every one keeping every conserved sum, every change told exactly as extents, 1,416 of the
1,418 moved at rest where they were taken to.

## 4. Where the solve gives up

- **64 rounds** (200 before): the corpus's cells that come to rest do in 37 at the most.
- **Sixteen rounds in a row that take under a thousandth of their step**: a cell the rounds do not lead out of. A
  lit wick's cell is liquid ethanol alone at 1,264 K; its liquid has to go, and an amount held by its logarithm
  goes by a share a round. It was given up at 58 rounds; now at 16, and the settling takes it.
- **A round whose answer is not finite** (Stage 158).

Of the corpus's 1,429: 10 unsolved (six with no rest in 64 rounds, three that crawl, one at the range's edge
against its entropy).

## 5. A floor under P1

P1 asks of each fast reaction that nothing is left to go its affinity's way, by a probe of the affinity's sign. The
step's settling stops at that same probe's change of sign, so the two never differed, at any size. A cell settled
by its solve is at its balance as near as the solve's numbers come: a part in 1e13 of an amount, a dozen quanta of
1e14, where P1 allows N (the table's species and one: five in the sweeps' worlds, 213 in the game's).

**An affinity under 1e-10 R T is none.** For every reaction with a species of fewer than 2e12 quanta (2 mol) that
is under the slack P1 already had, and changes nothing; it is felt only where every species of a reaction is more.
With it the sweeps pass with the solve on: every invariant on every step of every random world.

## 6. What moved

### The sessions

`chem_tool bench SESSION --check RECORD`, against the records on main. "The floor alone": `LAB_SOLVE=0` (the lab's
steps by the settling; a bench still opens at the solve's balance).

| Session | | Readings moved | Beyond an instrument's resolution | Of the rest, the most |
|---|---|---|---|---|
| demo | the floor alone | 608 | 4 (below) | 0.50 of a resolution |
| demo | the stage | 815 | the same 4 | 0.50 of a resolution |
| pressure | the floor alone | 205 | none | 0.0009 of a resolution |
| pressure | the stage | 258 | none | 0.0012 of a resolution |

The four, at commands 17 and 18 (the distillation's end, and the valve after it):

| Reading | Recorded | Now | Resolutions |
|---|---|---|---|
| condenser µS/cm | 0.2251 | 0.8344 | 146 |
| condenser pH | 6.560 | 5.839 | 72 |

and with them, within a resolution: the condenser holds 5.0 mg of water where it held 0.7 mg (0.43 of a
resolution), the beaker 5 mg less (0.50). **It is the floor's rule that moves them, not the solve**: with the solve
off they read the same (pH 5.83904 against 5.83901). Under the old rule the condenser's floor was the liquid's from
its first quantum of dew, and it ended holding 0.7 mg; under the new it holds 5 mg, and 5 mg of water that has stood
in air reads what such water reads: pH 5.84. (Why the old rule's 0.7 mg read 6.56 has not been traced further.
Stage 158 put the change on the solve: its own switch-on run had dried the stray liquid that hid the floor's rule,
as in Dumas.)

### Every test

`ctest`, 1,518 entries, the long tier too, as the stage stands: all pass but the five that hold the sessions'
records (`demo_record`, `record`, `tables`, `pressure_session`, `session_record`) and the 20 that start from the
demo's. They pass once the records are made again. Two expectations were the settling's and are changed:

| Test | Was | Is | Why |
|---|---|---|---|
| `precipitation.4`, copper sulfate with base past the copper (0.14 mol) | over 99.99 % of the copper as the hydroxide | over 99.8 % | in 0.4 mol/kg of base left over, 0.17 % of the copper is held as Cu(OH)3- and Cu(OH)4 2- (MINTEQ's constants, Stage 92): the cell's balance; the settling stopped at a hundredth of it |
| `corpus.1`, `corpus.2` | settle with the simulation as made | with the solve off | the corpus is the settling's record |

No other test's expectation moved: every experiment's own test (followed, person-paced, free) passes as written.

### The pace

`tools/pace_survey.py`, three runs back to back on a quiet machine (main at Stage 158; this stage with
`LAB_SOLVE=0`, "the floor alone"; this stage). Every experiment's worst ten seconds, as a host's 3 ms of an 8.3 ms
frame allow. A scene whose step is cheap varies by a third between two runs of the same build on this machine, so a
ratio under that is not a finding; the steps are exact.

| Worst moment's speed | 10x cap: main | the floor alone | the stage | 100x cap: main | the floor alone | the stage |
|---|---|---|---|---|---|---|
| under 10x | 5 | 5 | 4 | 4 | 4 | 3 |
| 10x to 30x | 25 | 25 | 21 | 19 | 19 | 15 |
| 30x to 100x | 31 | 29 | 33 | 26 | 26 | 28 |
| 100x or more | 11 | 13 | 14 | 23 | 23 | 26 |

The median experiment: 1.06 of main's speed at the 10x cap, 1.03 at the 100x cap; the floor alone 1.02 and 1.01.

| Experiment | Main | The stage | At the 100x cap | Steps in the worst ten seconds | |
|---|---|---|---|---|---|
| precipitate | 16.1x | 69.3x | 16.3x to 126x | 896 to 179 | the hydroxide comes down in one settling |
| mixtures | 21.3x | 80.3x | 25.3x to 155x | 66, the same | the liquids' equilibria at once |
| copper_cycle | 5.0x | 10.1x | 5.2x to 11.3x | 2,400 to 1,122 | out of the guide's least step, and of "under 10x" |
| ammine | 1.0x | 2.3x | 1.0x to 2.4x | 2,262 to 2,397 | the floor's rule gives 1.9x of it; still the guide's least step |
| yield | 18.9x | 29.1x | 21.3x to 39.9x | 333, the same | |
| oil_and_water | 34.0x | 45.9x | 179x to 287x | 66, the same | |
| dumas | 46.7x | 35.8x | 55.4x to 47.1x | 530, the same | **slower**: its flask of vapour is solved each step |
| combustion | 23.0x | 18.1x | 23.0x to 18.8x | 2,400, the same | **slower**: the wick's cell fails the solve each step, then is settled |
| demo | 20.8x | 19.1x | 22.1x to 20.1x | 705, the same | **slower**: the solve costs more than a settling that was cheap |

Seven other experiments' worst ten seconds take a step or two more or fewer (divider, buffer, quota,
carbonate_curve, siphon), or other steps (crystal_violet 221 to 283, bell_jar 784 to 732).

`data/pace.json` is made again: each experiment's steps (the same in every survey of this build), and for its
CPU's floor the slowest of three surveys (one quiet survey's figures failed `pace_separate` and
`pace_solution_heat` under the gate's load, at 0.47 of the record where the check asks 0.5).

A step's cost in instructions, unchecked (`LAB_CHECK=0 chem_tool bench`): the demo 3,083,000 (main 2,886,000:
7 % more); the pressure session 1,924,000 (main 1,939,000: 1 % fewer).

## 7. The experiments against 100x

R-CORE-1 asks 100x in every experiment while no hand is at work. At the 100x step's cap, after this stage, of 72
experiments: **26 reach it**. For the other 46, what the survey says holds each one's worst ten seconds, and the
planned stage that answers it. The second column is a forecast, not a measurement.

| Group | Experiments (their worst moment's speed) | What holds them | Answered by |
|---|---|---|---|
| Reached | 26 | | |
| Within the simulation thread's reach (36x or more: a core of their own is 2.8 times the steps) | 23: antacid 37, standardise 39, titration_curve 39, yield 40, gravimetric 40, titration 43, iodide_electrolysis 46, dumas 47, hydrogen_volume 52, iodine_clock 53, freezing_point 55, heating_curve 60, siphon 61, crystal_violet 61, solution_heat 64, solubility 65, rates 65, specific_heat 65, carbonate 72, hydrate 72, separate 81, lechatelier 81, fizz 96 | the same things as below, less | T-CORE-14 |
| A spectator's or a slaved ion's 2 % a step (a titration's end point, a pour's dilution) | ksp 22, redox_titration 20, carbonate_curve 25, vinegar 34 | the guide watches a species the equilibria slave, or one nothing reads | T-CORE-4 (the guide watches components), then T-CORE-14 |
| Hidden heat (a boil's plateau, a reaction's heat the guide does not see) | activity_series 12, demo 20, buffer 20, conductivity 29, hardness 33 | steps cut on a cell at a phase change | T-CORE-3, T-CORE-9, then T-CORE-14 |
| A rated solid against its solution | copper_cycle 11, quota 19, standard 27, prepare 33 | the guide's least step while a solid dissolves or grows through a refilled solute | T-CORE-7 (rates with the equilibria answering), then T-CORE-14 |
| The closure's cost (joined vessels, a mercury column) | peroxide 14, torricelli 19, thermometer 27, molar_volume 35 | 29 to 74 % of each step is the closure | T-CORE-10 if measured to be needed; T-CORE-14 |
| A layered column | divider 35 | the layers' exchange (38 % of a step) | T-CORE-11, T-CORE-14 |
| **Needing more than the plan names** | ammine 2.4, alum 4.5, bell_jar 4.8, combustion 19, magnesium_oxide 23 | below | |

The five that need more:

- **ammine** (2.4x): 2,334 of its worst ten seconds' 2,397 steps are held by the flask's copper hydroxide (a rated
  solid): T-CORE-7's, but two powers of ten is more than a forecast can promise.
- **alum** (4.5x): its crucible's hidden heat and an aluminium hydroxo ion, 2,400 steps: T-CORE-3 and T-CORE-9 for
  the heat, T-CORE-4 for the ion.
- **bell_jar** (4.8x): 92 % of its steps' cost is the equilibria of a beaker under a sealed jar, which the solve
  does not take yet (sealed cells are the settling's): the solve's sealed standing (T-CORE-5).
- **combustion** (19x) and **magnesium_oxide** (23x): a lit burner holds the step to 1/60 s by Stage 124's design
  (2,400 and 2,167 steps in ten seconds). 100x there needs the flame solved over a longer step, or a looser rule
  for a lit flame: **a decision**, at the stage that takes it.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 160.1 | Dumas explained: the floor under a film; the rule by coverage | Done |
| 160.2 | The core's tests with the solve on: the whole state by the largest species, a solvent's last quantum, P1's floor | Done |
| 160.3 | The solve's limits (64 rounds, the crawl) | Done |
| 160.4 | The switch on; `LAB_SOLVE=0`; the corpus by the settling | Done |
| 160.5 | Measured: the sessions, every test, the pace, the list against 100x | Done |
| 160.6 | The user's approval of the change; the records made again (the sessions, `data/pace.json`); the gate; the pre-land | Done: "Approved, re-record, land 160 and proceed" (2026-12-03) |
| 160.7 | The user's sign-off | Done, with it |

## Open

- **The settling is still in the step** (`Simulation::project`'s sweep, the joint solve and its cycle detector):
  for sealed cells, pressed layers and the cells the solve has no answer for. It retires when the solve has those
  standings (T-CORE-5's sealed cell and pressed layer) and its last unsolved cells are solved.
- **A cell the solve fails on pays twice**: up to 64 rounds, then the settling. Combustion's wick fails every step
  (a liquid alone far over its boiling point: it should be gone in one move, as a solid that is used up is). A
  liquid that is all of its mixture wants to be a variable by its amount, like a solid, not by its logarithm.
- **The solve costs more than the settling where the settling was cheap** (a cell a quantum or two from its
  balance, most steps of most scenes). Each round finds the whole mixture's activities again; the second tier is a
  second solve.
- **The `speciation` view** (T-CORE-6's third part): pH, conductivity, indicators and the electrodes still read
  the whole amounts. With the solve in the step a real-number view of a cell's species costs one solve.
- **P1 cell by cell** was planned for this stage and is not needed: P1 holds as it stood, with a floor (§5).
- **Why the demo's condenser read pH 6.56 under the old floor's rule** (§6) has not been traced further than the
  amount of water it held.
- **A floor's contact with a film** goes by the liquid's depth over the whole floor. A liquid that beads (mercury)
  covers less than its volume over a micron's depth says; the liquids' contact angles (Stage 100) could say how
  much.
- **`LAB_SOLVE=0`** remains as a measuring aid. It goes with the settling's retirement.
