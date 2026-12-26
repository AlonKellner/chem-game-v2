# TDD 1165: each vessel's running reactions, their equations and heat, in the lab's view

GAME_SPEC §13.24, §18 RS1. The user (inbox questions 1085 and 1115, 2026-12-24, answered on the user's behalf; and the
user's own notes): a puzzle layer needs a sign on a vessel for each process running in it, every process that gives or
takes heat, dissolving and crystallizing too. The sign opens to the equation, the heat, and the atoms coloured by where
they came from.

| Phase | What | Test |
|---|---|---|
| 1 | The lab's side: `ReactionSign`, `ItemView::reactions`, `reactions_w`, `reactions_w_known`, `reacted`, `check_RS1` (`lab/lab.hpp`); `src/lab_signs.cpp` (`Lab::Impl::tally_signs`, `next_sign_quarter`, `signs_into`); `calc::equation`'s `reversed`, `calc::heat_j_mol` (`lab/calculator.hpp`); `chem::SpeciesDef::hf_estimated` (core), `chemdata::SpeciesRow::hf_estimated` (tables), printed by `chem_datagen` | `test_reaction_signs.cpp` (lab_tests) |
| 2 | The sign on the vessel and its panel (the screen's; Screen sees a mock-up first): faded over 2 s | Stage 1367, `docs/TDD_1367_REACTION_SIGNS_SCREEN.md` |
| 3 | The atoms coloured by origin, from an optional, cited `origin` map of each reaction | |
| 4 | A bench's flag hiding the products until they form | Stage 1367 (`products_hidden`) |
| N | Sign-off | |

## Phase 1: the lab's side

**What turned.** The kernel already gives every step's extent of each reaction in each cell (`StepFlows::extent`: the
rated reactions, then the equilibria, in quanta, forward positive; a sparse row a cell). As each step ends the lab adds
the rows that are not nought to the quarter of a lab-second filling (`Lab::Impl::sign_quarters`, five slots: the last
lab second's four quarters and the one filling); each quarter of a lab-second (with the detectors, `READ_EVERY`) the
oldest slot is emptied and fills next. A view sums the slots over the item's cells (`holding`: its own and its layers')
and divides by their seconds: the net rates over the last 1 to 1.25 lab seconds. Nothing is solved again.

**A net process (question 1115, 1).** The first build gave a sign a reaction, and chalk tipped into 1 M hydrochloric
acid showed six, each running: the carbonate's precipitation backward (77 W), the bicarbonate's deprotonation backward
through hydroxide (-242 W), water's ions meeting (330 W), carbonic acid's dissociation backward (45 W), the carbon
dioxide leaving the water (-103 W) and the water's evaporation. The equilibria are solved together and each is given its
own extent: which parts a process shows as is the solver's basis. Now:

- The reactions that turned are joined (union-find) where they share a species other than a hub: H2O(l), H+, OH-, which
  join nothing. Steam is no hub, so evaporation is its own sign.
- **Hub joining.** A reaction of hubs alone (H+ + OH- -> H2O) is shared among the signs whose ions it balances: each
  sign's weight is, for H+ and for OH-, how much of it the sign makes that the hub reactions take up (or takes up that
  they make), max(0, -Δ_sign × Δ_hubs), summed; each sign takes that share of the hub reactions' extents and heat. Where
  no sign's weight is above nought (an acid and a base alone, the only ions their spectators), the hub reactions are a
  sign of their own.
- Each sign keeps its exact net change of every species (`ReactionSign::changes`, mol/s): RS1 holds them.

**Its equation.** Consumed on the left, formed on the right, phase marks as the calculator's:

- a formula changing one way in two phases is one term, in the phase most of it is in (the chalk's CO2, about 88 % gone
  to the gas, 12 % still in the water: CO2(g));
- a term under 2 % of the largest is left out (`SHOWN_SHARE`; the trace of the equilibria about it);
- **rounding**: each over the least kept, times d = 1 to 12 (`MOST_DENOMINATOR`), the first d at which every one is within
  5 % of its own size of a whole number, divided by their greatest common divisor. Where no d fits, it is written with
  its shares as they are, three figures, the least 1, and `whole` is false (it is not given in formula units then).

**In formula units (question 1115, 2), never authored per reaction.** Each ion of the net equation is paired with the
most plentiful spectator ion of the other charge in the vessel (in its cells, dissolved; one the sign does not change:
no species any of its reactions names). A salt's formula is its ions' (charges stripped) in the counts their charges
need, an ion of more than one atom bracketed where there are more (`(NH4)2SO4`, `Zn3(PO4)2`). The spectators a side was
given and the other was not are paired with each other on that other side (silver nitrate and sodium chloride: Ag+ with
NO3-, Cl- with Na+, and NaNO3 on the right); alike salts are summed, those on both sides taken off both, and the whole
put in least whole numbers again. Where an ion has no spectator to pair with, the extras are not one cation and one anion
that balance, or no whole numbers fit, the sign is shown in ions. A sign with no ions has no molecular form (its ionic
one is shown). `data/reactions.json` "written" is not read for signs (the calculator and planner still read it).

**Its heat.** Each reaction's `calc::heat_j_mol` (Σ ν hf at 25 °C) times its extent, summed over the sign's reactions
(with its share of the hub reactions), as the watts it gives now; per mole of the equation shown, minus those watts over
its rate (its largest term's rate over that term's coefficient). None where any of its reactions has a species with no
formation enthalpy or one the build estimated. The item's `reactions_w` sums every reaction's watts, as before.

**Estimated heats (question 1115, 3).** `chemdata::SpeciesRow::hf_estimated` is set where the build made a formation
enthalpy from an estimate, and `chem_datagen` prints it into `chem::SpeciesDef::hf_estimated` (a lab opened on a table
set read in play copies it in `load_tables`):

- a salt whose "dissolves" gives its constant and neither its heat nor a curve: its entropy by its volume
  (`volume_entropy`), its enthalpy what that leaves the constant (the six phosphates: magnesium hydrogen, zinc, nickel,
  barium hydrogen, cobalt and silver phosphate); and a salt made of a part whose enthalpy is;
- a phase `phases.cpp` makes (`level`): where its heat capacity, the other phase's, the change's temperature or its heat is
  estimated (Kopp, Joback), or the other phase's enthalpy is.

The built table marks fourteen (the test lists them): the six phosphates, and eight solids made of liquids whose melting
heat or heat capacity was estimated (`solid_mercury`, `solid_ethanol`, `solid_cyclohexane`, `solid_dodecane`,
`solid_propane`, `solid_butane`, `solid_methanol`, `solid_isopropanol`): their freezing's heat is not known either.

**As measured on the runners** (0.25 to 0.5 s after each was begun):

- chalk in 1 M HCl: `CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)` (ions: `CaCO3(s) + 2 H+(aq) -> CO2(g) + Ca2+(aq) +
  H2O(l)`), five reactions, 5.9 mmol/s, -17.8 kJ/mol (-15.3 for CO2 all gone to the gas, the rest its share still in the
  water), 105 W; the water's evaporation beside it, its own sign;
- silver nitrate poured on sodium chloride: `NaCl(aq) + AgNO3(aq) -> AgCl(s) + NaNO3(aq)`, -65.5 kJ/mol, 245 W, running;
  two minutes on, under the floor;
- zinc sulfate poured on trisodium phosphate: the tetrahydrate coming out with the phosphate's equilibria, one sign
  (`8 Na3PO4(aq) + 2 Na2HPO4(aq) + 16 ZnSO4(aq) + 19 H2O(l) + 2 NaOH(aq) -> 5 Zn3(PO4)2.4H2O(s)`), its heat not known (it
  touches the anhydrous salt, estimated); a net process is what all its equilibria did, and an equation of a buffer's
  shifting can be long;
- plain water, the room's CO2 going in: `12 CO2(g) + H2O(l) -> HCO3-(aq) + 11 CO2(aq) + H+(aq)` at nanomoles a second, not
  running.

**Running (question 1115, 1).** At least 0.1 % of its scarcer consumed species (the one whose share turned is largest, as
the item's cells hold it) a lab minute, and at least a micromole a lab minute (`LEAST_MOL_MINUTE`): a change smaller than
that a player could neither see in the vessel nor read off any instrument the bench gives in a minute's watching.

**RS1 (question 1115, 4).** `lab::check_RS1(ItemView)`: the signs' changes summed species by species equal the net change
the item's cells' reaction extents made over the same lab second (`ItemView::reacted`, Σ ν × extent of every reaction that
turned, made beside the signs from the same sums), to a billionth of the largest. Checked by `CHEM_ASSERT` as each
screen's view is made; its self-test corrupts a sign's change, drops a sign, and moves the kernel's side.

**Cost.** A step adds a loop over the cells' extent rows (a word read for each that is empty) and an add for each
reaction that turned in a cell; a quarter of a lab-second clears the slot's rows. The rest is done as the screen's view
is made (a shaped `item_view`), never for a reading's.

Records: no save, digest or export holds a sign; `hf_estimated` is read by the signs alone. No verify digest moves
(checked on the runners).
