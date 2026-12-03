# TDD 158: A cell settled by its solve (Stage 158)

The redesign's T-CORE-6 (`docs/roadmap/REDESIGN.md` §2, §4; R-CORE-1), its first part: the solve of Stage 152 gives a
state a step can take, and the step can take it, **behind a switch that is off**. With the switch off the game is
what it was, to the bit. With it on, this document measures what changes; turning it on is the next stage's, the
user's decision on that evidence.

## 1. The solve's answer as a state

The solve (`equilibrium_open`) gives real amounts. A state is whole numbers that keep, exactly, what the cell's fast
reactions conserve. `settle_open` (`EquilibriumSolver::settle`) makes one:

1. **The basis.** The cell's conserved sums (Stage 150) are combined so that each of the species the answer holds
   most of stands in one sum alone, with 1 (`in_basis`, the solve's own). Where another species then stands in a sum
   with a fraction (the sum's own species holds two of it: a dimer leading its monomer's sum), that species leads
   the sum in its place, until every number is whole (`whole_basis`).
2. **Rounding.** Every species that leads no sum is rounded to its nearest whole amount. Each sum's own species then
   takes what keeps the sum, in checked 64-bit arithmetic. The sums' own species are the largest amounts, so what
   they take up of the others' rounding is nothing to them.
3. **Grains.** A solid that appears comes as its grains (`grain_um`, as the step's settling makes a precipitate).
4. **Taken or at rest.** The state is taken unless the cell stands at it already, as near as the solve can tell:
   no species differing by more than two quanta, nor by any where two quanta are more than a millionth of it
   (`SMALL`, two million quanta). So the state taken, solved again, is at rest (1,411 of the corpus's 1,413 moved
   cells; the other two move once more, a small species the solve leaves at a half), and a cell at its boiling
   point, whose steam two solves tell a quantum or two apart in ten to the thirteenth, is not moved back and forth.
   First written as "more than a quantum in any species that leads no sum": that let several small species each
   stand a quantum off, and with them three hydrogen ions where the answer has none (the ammine's drying crystals:
   P1, a hydroxide that could dissolve).

**A small species for a sum's own.** A sum's own species is the one there is most of, and what it takes up of the
others' rounding is nothing to it. A sum of small species alone has a small one for its own (the charge of a film of
solution on drying crystals, kept by its hydrogen ions). Where such a species (under `SMALL`) is left a quantum or
more from the solve's amount, the species of its sum whose rounding was nearest the other way is rounded that way
instead, while one can be without standing a quantum from its own amount.

**The range's edge.** A cell held at the edge of the activity model's range (`Equilibrium::bounded`) is rounded to
the range's side of it: each species to the whole amount that takes the ionic strength's measure down, counting what
its sums' own species give back. Rounded to the nearest, a drop drying in a beaker stood two quanta of water past
the edge (an ionic strength of 20.00003), where nothing holds a cell (`within_range`) and P1 asks the whole of the
water's evaporation of it: found by `analysis: a filter funnel's first drops`, the capillary's tubes and the salts
boiled down, with the switch on.

**The second tier.** Rounding a species by half a quantum moves the activities of the others in its mixture by a
part in the mixture's amount. A species that answers by its own amount moves less than a quantum for it. A mixture's
main species does not answer by its own amount (a nearly pure liquid's activity is 1 whatever there is of it): its
balance is restored by its partner elsewhere, by that partner's amount times the change. Where the mixture is small
beside the partner the two disagree by far more than a quantum: in the fizz's balloon, 14,151 quanta of water under
60 million of steam, the 0.43 quanta of carbon dioxide dissolved in the water made 0 or 1, the water and its vapour
stood 1,950 quanta from their balance (P1 allows 213). So `settle`:

1. makes the first solve's answer whole, as above;
2. holds every reacting species at its whole amount but the sums' own and each mixture's main species (the liquid
   there is most of, the gas there is most of), and where a reaction is left among those, solves them again
   (`EquilibriumSolver::open`'s `fixed`: a species held takes part in no reaction) and makes that answer whole.

Where no reaction is left among them (water that is its sum's own and most of the cell: the usual flask) there is no
second solve. What is rounded last is each main species against its partner: a species' own half quantum.

The move is not decided by the two states' entropies, as first written: a large cell's entropy (the room's air: 2e5 J/K) is
known to a part in 1e16, more than a move of a few quanta gains, and the difference is noise (the demo failed P1 at
its fourth step that way). The solve's answer is the state of greatest entropy, so a move to the whole state next to
it gains unless the cell is already next to it. Invariant T1 holds every move taken to that, within what the
entropy's difference can tell (§3).

**A cell past the activity model's range** (its ionic strength over the most the model is held to, §10) is brought
back to the range's edge by the solve, against its entropy. Where the whole state has less entropy than the cell
(beyond T1's tolerance), it is not taken: the cell is left to the step's own settling, which holds what would take
it further and moves nothing back. One cell of the corpus (`separate`, "Pour it through").

**The change as extents.** The lab reads each reaction's extent in a step (`StepFlows::extent`: a reaction's rate in
the report, the gas a reaction makes for the bubbles). A settling's change is told as whole extents of the cell's
independent reactions: each independent reaction is cleared of the others at a species of its own, and the change
at those species gives the extents. They make the whole change exactly (`Settling::exact`) on every cell of the
corpus that moved (1,401 of 1,401): the table's reactions reach every whole change that keeps the sums (Stage 150),
and so do the independent ones of every holding met.

## 2. `World::settle`: transform's second form

`transform(cell, reaction, extent)` applies one reaction. A solve's change is of several at once, and writing it as
a chain of transforms would pass through states that are no one's (amounts under nought on the way). So:

    Refusal World::settle(CellId cell, std::span<const SpeciesAmount> delta);

- Refused, the state untouched, unless `delta` keeps every element and the charge (what every combination of
  balanced reactions keeps), leaves no amount under nought and nothing overflows. The energy is unchanged.
- One ledger entry: a `Transform` whose extent is 0 and whose change is written out. C5 (the state's change is the
  ledger's sum), C1 and N1 read it as any transform.
- It is not a fourth primitive: a transform's change, validated by what makes a reaction balanced rather than by a
  `Reaction` value. **This is the stage's one addition to what may change a cell's state** (GAME_SPEC §4.3), and the
  user's to accept.

## 3. Invariant T1's clause

A transform of one reaction is held to its own affinity. A settling has no one affinity, so T1 asks: the cell's
entropy after it is not lower than before it, at the same matter and energy, within 1e-9 J/K and 4e-16 of the two
entropies. Self-test (`test_invariants.cpp`): an honest step of water under dry air with solving on is clean; the
same settling written three times over (past the balance, further from it than it began) fires T1 and P1, and
neither C1 nor C5.

P1 is as it was: each fast reaction within a quantum of its balance. A state within a quantum of the solve's answer
passes it in both sessions and every test below; restating P1 cell by cell is the switch's stage's, if it is needed.

## 4. In the step

`Simulation::set_solving(bool)`, off as a simulation is made. In `project()` (a cell's settling), after the tests
for a cell at rest and a cell of nothing but wall:

- an open cell (neither sealed, nor a pressed layer) is given to the simulation's `EquilibriumSolver`;
- solved and at rest: the cell is at rest (its rest key kept);
- solved and moved: `World::settle` with the change, the appearing solids' grains, the extents into the flows, the
  settle observer (Stage 149) called with the solve's rounds; the kept thermal state is dropped first (as
  `Simulation::transform` does: a rigid cell was otherwise filled against the temperature before the change, and V1
  fired at the demo's step 4,250);
- not solved: counted (`unsolved()`), and the step's own settling runs as before.

A rigid cell's filling, the columns' layers and the vessels' sizing follow as they follow a settling. Sealed cells
and pressed layers are the step's own settling's: the solve has one mode, the open cell (T-CORE-5's other modes).

The lab: `LAB_SOLVE=1` in the environment turns it on in every lab of the process. For measuring; no command, no
save and no screen control names it.

## 5. The solver's cost

Measured on the demo session's steps, unchecked (`LAB_CHECK=0 chem_tool bench`, instructions a step), as the work
went (the first five rows before main's Stages 153 to 157 were merged in, the last two after):

| | Instructions a step |
|---|---|
| Solving off (the step's own settling) | 2,635,000 |
| On, as first wired | 4,500,000 |
| On, a plan kept for each holding | 2,839,000 |
| On, a series taken at once | 2,739,000 |
| On, rest at a tenth of a quantum | 2,684,000 |
| Off, on today's main | 2,881,000 |
| On, with the second tier and the rest of §1 | 3,064,000 |

The pressure session: 1,939,000 off, 1,953,000 on.

- **A plan for each holding.** Which reactions can go, their components, each species' weights and what turns a
  change into extents depend only on which species the cell holds (and which are held, for the second tier).
  `EquilibriumSolver` finds them once for each holding (a bit a species) and keeps them: the corpus's 1,429 cells
  are 837 plans (the second tier's among them); a session's cells are a few tens. The invariant factors are not found again
  (`components_of(..., false)`): the table's whole set has them. Each round's activities are found for the reacting
  species alone (`detail::activities` of listed species: the same mixture, the same numbers), and the sums' basis
  is made again only when the species' order by amount changes. All of it is a memo of pure functions: the corpus's
  every cell solved by one solver and by a new one gives the same amounts, rounds and extents, to the bit.
- **A series taken at once.** The rounds' slope is an ideal mixture's. In a strong solution the activity
  coefficients turn with the amounts, and the steps fall by a steady share a round (0.26 in the demo's flask of
  sulfuric acid: twelve rounds to rest from a cell 150,000 quanta away). Two full steps in a row that lie along
  each other, the second between 0.05 and 0.9 of the first, are taken as the series they begin: the second over one
  less the share. Every other round at most; rest is judged by a round's own step.
- **Rest** is a full round that moves no species by a tenth of a quantum (it was a fiftieth): what is left of the
  series is then a few hundredths of a quantum, less than the whole numbers can tell.
- **Numbers that are none.** A cell far past the activity model's range (an ionic strength of 84 in
  `bench/states/t1_expulsion_rounding.json`) has an excess that is no number; the solve said it had converged, with
  amounts that were none. A round whose answer is not finite is now no answer, and the cell is the step's own
  settling's.

The corpus: 6.13 rounds a cell for the first solve (7.41 before the series and the rest). The solve is not yet
cheaper than the settling it replaces in scenes whose settling was already cheap; what it buys is in §6 and in what
T-CORE-7 builds on it.

## 6. Measured with the switch on

**The sessions** (`LAB_SOLVE=1 chem_tool bench SESSION --check RECORD`; every invariant at every step):

| Session | Readings moved | Beyond an instrument's resolution | The most moved |
|---|---|---|---|
| demo | 687 | 4: the condenser's conductivity 0.225 to 0.851 µS/cm and its pH 6.560 to 5.830, at commands 17 and 18 | of the rest, 0.012 of a resolution (the beaker's conductivity) |
| pressure | 217 | none | 0.0012 of a resolution (the flask's conductivity) |

The condenser's distillate is water that has stood in air. At its balance with the air's carbon dioxide its pH is
5.8; the step's settling leaves it at 6.56 because the way from dissolved carbon dioxide to bicarbonate passes
through a species of a quantum, where it stops (`docs/TDD_152_EQUILIBRIUM.md`, Measured).

**Every test** (`LAB_SOLVE=1 ctest`, 1,518 entries, the long tier too). Three sweeps; each but the last found
defects of this stage's, now §1's and §5's:

| Sweep | Failed | Of them |
|---|---|---|
| First | 42 | 5 that hold a record's digests and 20 that start from one (as they must); 1 timed out under the machine's load; 16 by invariant P1 |
| Second (the range's edge, the second tier, numbers that are none) | 30 | the same 25; ammine twice, a syringe and a tubing by P1 (a liquid that had gone left a quantum; hydrogen ions by the others' rounding); Dumas's result |
| Third (whole amounts kept whole at the edge, the rest rule, a small own species) | 26 | the same 25, and Dumas's result |

So with the switch on every test that checks invariants passes, P1 as it stands among them, and one measured
result moves past its experiment's tolerance:

- **Dumas** (`lab_tests.liquids_lab.4`): the tube's gain is 502.3 mg where it was 521.7 (the report: "yours is off
  by"). The flask at its second weighing holds 0.010611 mol of acetone where it held 0.010946, at 3,115 s where it
  was 3,099 s. With the switch on it held 0.0110 mol as it left the bath, so the 3 % goes while it cools. **Not
  explained yet**: it is the first thing the switch's stage owes (Open).

**The pace** (`tools/pace_survey.py`, run twice back to back on a quiet machine, the switch off and then on; every
experiment's worst ten seconds, as a host's 3 ms of an 8.3 ms frame allow; `data/pace.json` holds floors, not these):

| Worst moment's speed | 10x step's cap: off | on | 100x step's cap: off | on |
|---|---|---|---|---|
| under 10x | 4 | 3 | 4 | 3 |
| 10x to 30x | 23 | 19 | 17 | 14 |
| 30x to 100x | 31 | 39 | 27 | 28 |
| 100x or more | 14 | 11 | 24 | 27 |

The median experiment is as fast as it was (a ratio of 1.01, and 1.02 at the 100x cap). Seven of the 72 take other
steps in their worst ten seconds; the rest take the same steps, at the solve's cost in place of the settling's.

| Experiment | Off | On | Steps in the worst ten seconds | |
|---|---|---|---|---|
| precipitate | 17.2x | 85.0x | 896 to 179 | the hydroxide comes down in one settling, where the settling crept through its hydroxo ion |
| mixtures | 22.4x | 95.5x | 66, the same | each step cheaper: the liquids' equilibria at once |
| copper_cycle | 5.5x | 11.4x | 2,400 to 1,122 | out of the guide's least step |
| ammine | 1.0x | 2.4x | 2,262 to 2,397 | still the guide's least step: the flask's copper hydroxide (T-CORE-7's) |
| yield | 21.1x | 33.0x | 333, the same | |
| oil_and_water | 36.3x | 49.6x | 66, the same | |
| combustion | 25.1x | 16.3x | 2,400, the same | **slower**: the wick's cell is one the solve has no answer for, so each step pays the solve and then the settling |
| demo | 24.1x | 20.7x | 705, the same | **slower**: the solve costs more than a settling that was cheap (§5) |
| alum, bell_jar | 4.2x, 4.7x | 4.6x, 4.7x | | under 10x still: heat's (T-CORE-3, T-CORE-9), not the equilibria's |

At the 100x step's cap: precipitate 18.8x to 128x, mixtures 29.5x to 190x, copper_cycle 5.7x to 12.3x, ammine 1.0x
to 2.5x; combustion 25.9x to 16.7x.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 158.1 | The whole state (`settle_open`), held on the corpus | Done |
| 158.2 | `World::settle`, T1's clause, the step's hook, the switch | Done |
| 158.3 | The solver's cost: plans, activities of the reacting, the series, rest | Done |
| 158.4 | The change as extents; the settle observer | Done |
| 158.5 | Measured with the switch on: the sessions, every test, the pace survey | Done |
| 158.6 | GAME_SPEC §4.3, §8, §18; ARCHITECTURE; CHANGELOG; the commit gate; the pre-land | Done |
| 158.7 | The user's sign-off | Done: "Approved, land 158 and proceed" (2026-12-03), `World::settle` with it |

## Open

- **Dumas's result with the switch on** (§6): 3 % less acetone in the flask at its second weighing, lost while it
  cools. Whether the solve's flask or the settling's is the right one is not known. The switch's stage starts here.
- **The switch itself** (T-CORE-6's second part, a change in behaviour: the user's on this document's evidence and
  that stage's reading-by-reading table). With it: the records made again; `Simulation::project`'s sweep and the
  joint solve kept only for what the solve leaves (below), then retired; P1 is held as it stands by every test
  today, so restating it cell by cell is a choice, not a need.
- **What the solve leaves to the step's settling.** Sealed cells and pressed layers (the solve has the open cell
  alone: T-CORE-5's other modes). Of the corpus's 1,429 open cells, 15: no rest in 200 rounds (5), a round's system
  with no answer (3: combustion's wick of ethanol alone at 1,264 K), no activity for the hydrogen ion as a liquid
  forms (1), no basis of whole numbers among the species for the conserved sums (5), the range's edge against the
  cell's entropy (1). A cell the solve fails on pays for the solve and then for the settling: combustion is slower
  for it. Each failure should be found before its rounds are spent, or removed.
- **The solve's cost** where the settling was cheap (the demo: 6 % more instructions a step). A round's activities
  are found from the whole mixture each time; the second tier is a second solve where a mixture's main species is
  not its sum's own.
- **Extents are of the independent reactions**, not of each reaction as the settling took them: a reaction that is
  a combination of others shows no extent of its own in a settled cell's flows (the report's rates, the bubbles'
  gas). Exact as a sum; the split among dependent reactions is not the settling's.
- **`LAB_SOLVE`** is an environment variable for measuring. The switch's stage makes it the lab's own (a save's, a
  knob's or nothing's) and removes the variable.
- The test's own trace aid for Dumas (`TRACE_DUMAS`) stops at a step's title with the switch off; it is no gate.
