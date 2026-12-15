# TDD 124: The spirit burner (Stage 124)

## The request

Curriculum step I (`docs/CURRICULUM.md`: C10 burning; experiment 25, the enthalpy of combustion of an alcohol), split
off Stage 108 by the user on 2026-11-30 ("Split: burner next stage"). The user's choice for burning (2026-11-28): a flame
as a reacting gas, its temperature and the heat it loses the physics' own. The plan, approved 2026-11-30: a burner whose
flame is a cell of its own, every flow a process of the step, weighed before and after it heats a flask of water.

## The design

- **Three cells** (`native/game/src/lab_spirit.cpp`, `Item::Spirit`): its flame's **zone** (a rigid cell of its gases,
  100 mL, open to the room's air, `item.cell`), its **wick's top** (0.1 mL, its only gas path into the zone) and its
  **bottle** (60 mL: its ethanol and the air over it, vented to the room).
- **The wick**: the bottle's drain into the wick's top at Spalding's burning rate, `4π r (k/c_p) ln(1 + B)`, while lit
  (its zone above ethanol's autoignition, 363 C, its cap off, or a match at it). The zone's heat boils it there (0.01
  W/K), and its vapour passes into the zone. A probe of the design in the core showed why the wick's top is a cell of
  its own: liquid drained straight into a zone at 1800 K stayed a liquid, the solution model extrapolated so far that
  carbon dioxide dissolved in it without end (1.6 mmol "aqueous" in 0.2 mmol of water) and water condensed with it.
- **Air**: the zone's exchange with the room's air by diffusion (1 m: air never limits it; the flame moves 1.5 % from
  0.5 to 2 m). Diffusion alone takes only the products away (nitrogen diffuses in and stays): the zone ran to 5000 K.
  The **plume** carries heat into the room's air as the air it entrains would, `plume_mol_s` at air's heat capacity,
  calibrated so a burner alone, radiating nothing, stands at 2196 K (ethanol's adiabatic flame temperature, Cantera
  with NASA's data): 2195.2 K at 0.000916 mol/s (Stage 129: 2196.03 K at 0.000898, steam's diffusion in NIST's form; Stage 483: 2196.09 K at 0.000918, its burning's heat over the step).
- **Its light**: 0.22 (methanol's measured radiant fraction) of the heat its burning released the step before, to the
  room's reservoir.
- **What stands over it**: Sibulkin's laminar stagnation-point law from the zone to the floor of the vessel over it,
  over a disc of the flame's diameter's radius, set each step.
- **The match** (`light`): 50 W from the mains into the zone for a second, its whole energy whatever the steps; **the
  cap** (`snuff`): the wick fed nothing, the flame goes out as its zone cools under 363 C.
- **The step**: a lit burner holds the step to 1/60 s (`hand_longest`). The zone's burning is released at a step's start
  and its losses read at their peak: at 0.1 s steps a 100 mL zone stood 9 % cooler than at 1/60 s, a 50 mL one 34 %.
- **Weighed** as a vessel is (its bottle's and wick's contents and its glass in its view); what stands on an instrument
  is picked before the instrument (a burner on a balance's pan, within the balance's rectangle).
- **The screen**: a glass lamp (its fuel's level, its collar, its wick or its cap), its flame a cone of its zone's
  temperature, blue with a little yellow; "light" and "cap" in its readout.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 124.1 | The probe in the core (the zone, the wick's top, the plume); the data, its sources and gates | done |
| 124.2 | The lab: the item, its cells and edges, `set_spirits`, `light`, `snuff`, weighing, save, load, digest, take, trash | done |
| 124.3 | The screen: the lamp, its flame, its buttons, its picture; the step held while lit (Stage 117's guide) | done |
| 124.4 | The experiment `combustion` (strict, free, at a person's pace) and its report | done |
| 124.5 | Documents, the commit gate and the pre-land, the user's sign-off | done |

## Measured

- It burns at Spalding's rate, 0.1807 g a minute (the gate: 1e-3), its flame steady at 1481 C alone; alone and
  radiating nothing, 2195.2 K (2196).
- Its light 22.6 % of the 83.3 W it releases (0.22, within 3 %: Stage 128 made the check relative; the step's splitting carries a little more than 0.22).
- Weighed before and after a minute, it lost 0.18 g, its bottle 0.1806 g.
- Under a 250 mL flask of 100 g of water: its zone at 1016 C, the water warming 0.038 K/s (16 W of its 81).
- `combustion`: 1.62 g burned, the water 20.08 K warmer, -239 kJ/mol, 17.5 % of the table's 1367.

## Open

- **The heat to the flask is its stagnation disc's alone**: the plume spreads across the flask's floor past it (a wall
  jet), which would give the water more. No measured flux from a lamp's flame onto a flask was found; teaching sources
  report 30 to 70 % of the table's value, the game 17 %.
- **The zone is one temperature**: the flame's sheet is hotter than its mean, and what radiates and what reaches the
  flask go with the sheet's; the zone's 1016 C under the flask stands for both.
- **Soot and incomplete burning**: none; what leaves unburned is vapour (some 4 % of the fuel).
- **Other fuels** (methanol, propanol for the experiment's series): each a liquid of the table, its B and droplet
  constant read.
