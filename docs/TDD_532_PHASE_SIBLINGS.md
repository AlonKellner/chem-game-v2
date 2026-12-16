# TDD 532: a substance's other phases (Stage 532)

T-GEN-2 (`docs/roadmap/GENERAL_LAWS.md` §3.2, §3.3); R-GEN-1. **In progress.**

## 1. Why

Today a phase is there only if somebody listed it. Cyclohexane in an ice bath stays liquid below its freezing point of
6.5 °C, dodecane stays liquid in an ice and salt bath, ice never sublimes, and a liquid that a pack adds with no vapour never
evaporates.

## 2. What there is

| Substance | Solid | Liquid | Vapour | Missing within a bench's reach (some −20 °C to a burner's) |
|---|---|---|---|---|
| water | yes | yes | yes | ice to steam, directly |
| cyclohexane | | yes | yes | the solid, under 6.5 °C |
| dodecane | | yes | yes | the solid, under −9.6 °C |
| ethanol, acetone, mercury | | yes | yes | none: they freeze at −114, −95 and −39 °C |
| iodine | yes | | yes | the liquid, over 114 °C |
| lead, zinc, magnesium, aluminium | yes | | | the liquid, over 327, 420, 650 and 660 °C |

## 3. Pressure

A phase change is a reaction between two species, so pressure is in it already: a vapour's activity is its partial
pressure, and a condensed species' potential grows by its volume times the pressure over the room's (`potential_over`).
Every pair this stage makes boils, melts and sublimes by the pressure it stands at, with no rule of its own.

- Boiling by pressure is held by `test_pressure.cpp`, `test_give.cpp`, `test_room.cpp` and `test_head.cpp`. Melting was not:
  `test_ice.cpp` now holds ice to Clapeyron's slope, 0.0075 K colder an atmosphere, to 50 atmospheres. It passed as the
  kernel stood.
- **Not covered: a real gas.** Every gas is ideal, so there is no critical point. Glassware bursts at 1 to 3 bar, where that
  is sound. Liquid carbon dioxide (some 60 bar at room temperature) needs an equation of state of its own:
  T-GEN-13, put on the roadmap by the user (2026-12-16).

## 4. The scope

**This stage:**
- **Phase pairs as a family:** a substance's phases in the table give its reactions (vaporization, freezing, sublimation)
  where none is listed. A listed one overrides it.
- **A phase the table lacks,** made as the table is made: measured values first, else an estimate that says its method and
  error.
- **Four more estimated quantities,** scored on the measured rows: boiling and melting points, heats of vaporization and
  fusion, by Joback and Reid's groups. (The scope first named Trouton's and Walden's rules. Joback's method gives the
  temperatures too, fits the data's liquids better, and its source was already read.)
- **Solids for the five liquids**, from measured melting points and heats of fusion. Cyclohexane and dodecane are the two
  that a bench can freeze.
- **Ice gives its vapour** to dry air, as iodine's crystals do.
- **The first crystal's rate counts the liquid's own mass.** It takes every liquid's molar mass for water's today.

**Not this stage:** molten iodine and molten metals. A table holds eight liquids (`MAX_LIQUIDS`) and has six. They want
T-FND-6, which sizes that in play. Molten salts are ions with no solvent, another model.

## 5. What was built

- **A liquid's row says where it goes over:** `"melts"` and `"boils"`, the temperature and the heat at one atmosphere. The other
  phase's enthalpy and entropy are worked out from those, so its melting point is exact and nothing is fitted.
- **What is made stands after what is listed,** species and reactions both, so no index of the data's moves. A pack's own
  rows come before the made ones, so the lab holds a set to the species the data lists (`SPECIES_LISTED`), not to every one
  of the build's. Without that, a lab refused every set with a species of its own; the Stage 478 tests caught it.
- **The family's freezing is ice's law and its sublimation iodine's.** Iodine's listed row comes out of the family's formula
  (5.643e10, 62.421 kJ/mol), and water's listed barrier out of its rule within 2 %.

### What the first whole freezing found

A tube of 8 g of cyclohexane and one of dodecane, stood in ice and salt for 15 minutes, was played under every invariant.
Main's game takes 1,575 steps over it and nothing freezes. The first play here crawled, then failed P1, then L1.

| What went wrong | Why | What was done |
|---|---|---|
| Steps of 1/240 s while the tube froze | the solid sublimed into the gas its own melt's evaporation had just filled, and back | a solid wet with its own melt gives no vapour (§7) |
| P1: a film of water 154 quanta of vapour from its balance | the cell's solve held liquids that lie apart in one sum, as if they mixed. It met their mean's balance at once, then traded one film for the other by a tenth of a quantum a round, and took that for rest | a sum for each liquid the cell stands as: 4 rounds, and the whole system's slope is right |
| L1: a layer holding something under an empty one | a layer whose last liquid froze sank whole; a layer of one quantum diffused away | the column closes up after the solids move, and as its process ends |
| The frozen plug carried from cell to cell each step; 26 layers of dry ice; 92,819 steps | one quantum of a second liquid was a layer; a film of dew lay apart from the plug it should freeze onto | no layer thinner than a molecule, over the cross-section it lies on (a round bottom has next to no floor) |

The play is 5,228 steps now, 148 times real time, every invariant held. The last three faults were in the
game before; nothing a bench held could freeze dry under another liquid's dew.

### The supercooling

Water's share of its melting point (10.45 K of 273) was the first default. Cyclohexane would then have needed −4 °C, and an
ice bath would never have frozen it. Teaching laboratories freeze it there every year.

| Liquid | Vessel | Under its freezing point | Source |
|---|---|---|---|
| water | glass tube, 0.3 mL | 10.45 K | Wilson and Haymet 2016 |
| dodecane | bulk, by calorimetry | about 3 K | OGST 2018, one line of it read |
| cyclohexane | glass tube in an ice bath, stirred | under 0.1 K | University of Calgary, Experiment 15, Figure 15-1 |
| cyclohexane | a droplet that touches nothing | about 6.5 K | arXiv 2505.22001, Figure 3b |

Cyclohexane has its tube's. A liquid whose own is not given has dodecane's share.

### The estimates' scores

Root mean square on the data's four liquids with a structure: boiling point 11.8 K, heat of vaporization 2.8 kJ/mol,
melting point 59 K (cyclohexane 111 K low), heat of fusion 5.0 kJ/mol. All the melting points in play are measured, so the
59 K is a pack's to meet. An estimate that would have a liquid solid or boiled away at 25 °C contradicts its row, and is
not used.

### The readings that move

Every experiment's golden record was played on the runners. Digests move throughout, since the table and the list of
reactions are longer. Beyond its instrument's resolution one experiment moves, the heating curve.

**Why.** In main's game some 30 ng of supercooled water stays on the ice at −10 °C for good. The beaker's side wall gives
a whole liquid's contact to a solid that is wet at all, so ice at −10 °C took the burner's heat as fast as water would. Now the ice
takes that film up by way of its vapour, is dry, and warms through a dry solid's contact until it melts. The run is 758 s,
from 644.

| Reading | Main | Now |
|---|---|---|
| step 5: the ice, °C | −9.870 | −9.986 |
| step 10: the cubes in the emptied beaker beside it, °C | 7.42 | 12.80 |
| step 12: the same, °C | 13.61 | 15.74 |
| step 12: the melted ice, °C | 4.849 | 4.701 |
| step 13: the cubes, °C | 17.92 | 18.55 |
| the cup's conductivity, uS/cm | 0.832 | 0.888 |
| the cup's pH | 5.644 | 5.615 |
| the plateaus; what melted (5 g) | as they were | as they were |

The neighbours' readings move because 114 s more of the room has reached them.

The user approved the heating curve's new record on 2026-12-16.

## 6. Tests

| Test | Holds |
|---|---|
| `ice: pressed, it melts colder` | a melting point by its pressure, Clapeyron's |
| `measured: each liquid's solid melts where it was measured to` | five melting points within 0.02 K, five heats within 0.1 % |
| `phases: a liquid cooled past its freezing point supercools` | the first crystal's temperature; the plateau; melting; every invariant |
| `phases: ice in dry gas gives its vapour off` | 259.9 Pa over ice at −10 °C (IAPWS R14-08), within 2 % |
| `phases: the family's surface step` | iodine's listed row and water's listed barrier from the family's formulas |
| `phase family: ...` (four) | what is made, by what, in what order; a pack's liquid; a listed row or change stands; refusals |
| `phases: films of two liquids that lie apart` | the solve's films each at its own vapour's balance; with one sum, 4.5e-5 of RT left |
| `freezing: a tube of cyclohexane in ice and salt` | the play above: all of it solid, its plateau, its steps, its layers; every invariant |
| `estimate: each law gives its source's own example` | acetone's four by Joback |

## 7. Open

- **A cold wall takes no frost:** iodine alone deposits on a wall (Stage 425). Water's dew and frost are Stage 441's.
- **A solid's own liquid,** where the table lacks it: T-FND-6.
- **A solvent mixture's crystal** (ethanol and water freezing): a first crystal's rate counts the liquids' amounts as the
  freezing one's.
- **Cyclohexane's other crystal form,** under −87 °C.
- **A wall beside a dry solid** gives it no heat: the floor does, through the bed, and a ring of the wall only a liquid
  or the gas. The wall also counts a vessel wet with any liquid at all, so a nanogram of it has the wall's whole contact.
- **Two films that both dry up in one step** are beyond the cell's solve, as one always was; the step's own settling
  takes them.

- **What freezes solid stands as a heap.** The lab gives every solid a heap's packing, half of it gaps (Stage 500), so 8 g
  of cyclohexane, 10.3 mL as a liquid, stands 18 mL tall once it has frozen. Water in a tube does the same, in main's game
  too. What freezes in a bed's pores should fill them: the bed's bulk stays and its share rises, and what it has become is a
  block, which neither pours nor slumps. That is the deposits' own law (`Lab::Impl::pack_strata` and all that reads
  a share), in stages that are waiting to land; a stage of its own after them, the user's decision (2026-12-16; T-LIQ-21).

## 8. Phases

| Phase | What | State |
|---|---|---|
| 532.1 | What there is; pressure held for melting | Done |
| 532.2 | The measured values and the estimators, read at their sources and scored | Done |
| 532.3 | The family and the phases made with the table | Done |
| 532.4 | The five solids, ice's vapour; their look, their texts | Done |
| 532.5 | The table of readings that move; the golden records; the gate | Done |
| 532.6 | The user's look and sign-off | Done (2026-12-16) |
