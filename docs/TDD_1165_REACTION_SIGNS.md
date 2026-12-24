# TDD 1165: each vessel's running reactions, their equations and heat, in the lab's view

GAME_SPEC §13.24. The user (inbox question 1085, 2026-12-24, decided on the user's behalf; and the user's own notes): a
puzzle layer needs a sign on a vessel for each process running in it, every process that gives or takes heat, dissolving
and crystallizing too. The sign opens to the equation, the heat, and the atoms coloured by where they came from.

| Phase | What | Test |
|---|---|---|
| 1 | The lab's side: `ReactionSign` and `ItemView::reactions`, `reactions_w`, `reactions_w_known` (`lab/lab.hpp`); `src/lab_signs.cpp` (`Lab::Impl::tally_signs`, `next_sign_quarter`, `signs_of`); `calc::equation`'s `reversed`, `calc::heat_j_mol` (`lab/calculator.hpp`) | `test_reaction_signs.cpp` (lab_tests) |
| 2 | The sign on the vessel and its panel (the screen's; Screen sees a mock-up first): faded over 2 s | |
| 3 | The atoms coloured by origin, from an optional, cited `origin` map of each reaction | |
| 4 | A bench's flag hiding the products until they form | |
| N | Sign-off | |

## Phase 1: the lab's side

**What turned.** The kernel already gives every step's extent of each reaction in each cell (`StepFlows::extent`: the
rated reactions, then the equilibria, in quanta, forward positive; a sparse row a cell). As each step ends the lab adds
the rows that are not nought to the quarter of a lab-second filling (`Lab::Impl::sign_quarters`, five slots: the last
lab second's four quarters and the one filling); each quarter of a lab-second (with the detectors, `READ_EVERY`) the
oldest slot is emptied and fills next. A view sums the slots over the item's cells (`holding`: its own and its layers')
and divides by their seconds: the net rate over the last 1 to 1.25 lab seconds, the mean that keeps an equilibrium's
step-to-step back and forth from flickering. Nothing is solved again.

**Running**: at least 0.1 % of its scarcer reactant a lab minute (`ReactionSign::RUNNING_SHARE`), its reactants those on
the side it runs from, as the item's cells hold them now; a reactant under a millimole counted as one
(`ReactionSign::TRACE_MOL`, this stage's addition to the decided rule, for the user to confirm). Without it the share of
a trace is a share of nothing: measured on the runners, plain water 30 s from the bench's opening ran three
(`carbon_dioxide_dissolution`, the room's CO2 going in at 1.5e-9 mol/s; `carbonic_acid_dissociation`, 1.3e-10;
`neutralisation`, under 1e-13, its hydroxide some nanomoles), and silver chloride two minutes after it settled still ran
(1.5e-11 mol/s, its silver ions a micromole, following the solution's slow change). With it the threshold is at least a
micromole a lab minute (1.7e-8 mol/s); the chalk's dissolving (5.9e-3 mol/s) and the chloride forming (3.7e-3) are far
above it.

**Its equation**: `calc::equation`, the one the calculator and the planner write: in formula units where
`data/reactions.json` gives a "written" form (43 reactions), else in its ions; as it runs (a net reverse: the sides
swapped, `reversed`). Its rate is in moles of the equation shown (the written form is a whole multiple of the ionic,
Stage 63), positive in the table's direction.

**Its heat**: `calc::heat_j_mol`, Σ ν hf at 25 °C of the reaction's own terms, times the written multiple, its sign
swapped with the equation; the watts it gives now are its ionic rate times −ΔH. None where a species has no formation
enthalpy. The item's `reactions_w` sums the watts of those known (`reactions_w_known`: all were).

**One way.** Dissolving and crystallizing are reactions of the tables (Stage 532's `_crystallization` and `_dissolution`,
Stage 539's `_precipitation`, the listed `*_crystallization`), and so are the changes of phase (`_vaporization`,
`_freezing`, `_sublimation`): each has its extent and comes through the same path. A solid with a `dissolves` row has
its formation enthalpy made by the build from that row's measured "kj" (or its solubility curve), so its sign's heat is
that row's.

**Equilibria, as the kernel solves them.** The equilibria a cell holds are solved together, and each is given its own
extent: a process that is their sum shows as its parts. Chalk tipped into 1 M hydrochloric acid (the test, 0.5 s on):
`calcium_carbonate_precipitation` reversed (CaCO3(s) to Ca2+ and CO3 2-, 77 W), `bicarbonate_deprotonation` reversed
through hydroxide (-242 W), `neutralisation` (330 W), `carbonic_acid_dissociation` reversed (45 W), carbon dioxide out of
the water (-103 W) and the water's evaporation (-5 W), each running; 101.5 W in all. The listed
`calcium_carbonate_dissolution` is a sum of those, no reaction of the simulation, and has no sign. The parts' heats sum
to the whole's, so the item's total is right; which parts a sum is shown as is the solver's basis (the screen's
phase may want to fold them). A written form names the spectators of the recipe it was written for (the chalk's:
"CaCO3(s) + 2 NaCl(aq) -> CaCl2(aq) + Na2CO3(aq)"), whatever the vessel holds.

**Cost.** A step adds a loop over the cells' extent rows (a word read for each that is empty) and an add for each
reaction that turned in a cell; a quarter of a lab-second clears the slot's rows. The rest is done as the screen's view
is made (a shaped `item_view`), never for a reading's.

**Not known, in the tables as they are.** A species with no thermodynamic data cannot be in a cell with a temperature,
so no reaction that runs has one: in the built tables every running process has a heat. Six phosphates
(`magnesium_hydrogen_phosphate`, `zinc_phosphate`, `nickel_phosphate`, `barium_hydrogen_phosphate`, `cobalt_phosphate`,
`silver_phosphate`) have a formation enthalpy the build makes from an estimated entropy (`chemdata::SpeciesRow::estimated`,
"volume_entropy"); that mark does not reach `chem::SpeciesDef`, so their precipitations' heats are shown as known.
The test holds the rule on a table made by hand.

Records: no save, digest or export holds a sign; no verify digest moves (checked on the runners).
