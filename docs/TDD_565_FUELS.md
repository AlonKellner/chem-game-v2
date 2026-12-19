# TDD 565: fuels, and a gas cartridge burner (T-BURN-8)

R-BURN-4 in part. GAME_SPEC §7 "A gas burner's flame", "Burning in a flame"; §13 "The Bunsen burner", "The spirit burner".
Built on Stage 538.

| Phase | What | Status |
|---|---|---|
| 565.1 | The sources: each fuel's heats, vapour pressure, flame speed, flame temperature, limits, soot | heats, vapour pressures, densities, diffusion, rates, flame speeds and temperatures read (§1); soot not yet |
| 565.2 | The kernel's data: propane and butane (liquid and gas), methanol, propan-2-ol, their boiling and burning | done: eight species, eight reactions, `test_fuels.cpp` (5 cases); DATA_SOURCES "Fuels (Stage 565)" |
| 565.3 | A flame of any fuel: the lab's flame, and the solver's fields for each | done: the solver's `Data::Burner` (a make of gas burner and its fuel), `gas_burner`; `chem_flamegen` solves each make's ladders and sides (a make's rungs keyed by what all share and its own reads); the lab's `flame::Bunsen` per make, `burnt_j_mol` (§3) |
| 565.4 | The cartridge burner: its gas its liquid's vapour, so it cools and weakens as it runs, and empties | done: `make` `cartridge` (§4), `test_cartridge.cpp` |
| 565.5 | The spirit burner's fuel, and its wick raised or lowered | moved to its own stage (§5) |
| 565.6 | Records, docs, the look | done: the demo's and Pressure's sessions recorded again (no reading moved); signed off by the user 2026-12-19 |

## 1. The sources

Read 2026-12-17. A value is used only once its row is in `docs/DATA_SOURCES.md` with its test.

**Flames**: H. C. Barnett and R. R. Hibbard (eds.), *Basic Considerations in the Combustion of Hydrocarbon Fuels with Air*,
NACA Report 1300 (1957), a work of the United States government, ntrs.nasa.gov/citations/19930091007; Table XXXII,
its pages 257 and 258, read from the page itself (the scan's text garbles its numbers):

| Fuel | Greatest flame speed, propane 100 | at, % of stoichiometric | Flame temperature there | Lean and rich limits, % of stoichiometric |
|---|---|---|---|---|
| methane | 87 | 106 | 4025 R (2236 K) | 46, 164 |
| propane | 100 | 114 | 4050 R (2250 K) | 51, 283 |
| n-butane | 97 | 113 | 4060 R (2256 K) | 54, 330 |
| methanol | 122 | 101 | none given | 48, 408 |
| propan-2-ol | 89 | 100 | none given | none given |

The speeds are relative to propane's, so a fuel's is the game's measured methane times its share of 87. The report's own
propane is 39.0 cm/s and methane 33.8 (its page 155), the same ratio.

**Where a flame holds**: the same report's page 197: the blow-off curves of critical boundary velocity gradient against
the share of stoichiometric air are "nearly the same" for propane, butane and Pittsburgh natural gas. So Stage 531's
blow-off line, measured on natural gas, is theirs too. For flashback the same report (its page 191, after Lewis and von
Elbe) gives the law but no propane or butane numbers: the critical gradient is the flame speed over its quenching
depth, which is the mixture's thermal diffusivity over the flame speed, so g_F goes as S_L^2 / alpha. A fuel's line is
then Stage 531's measured methane line times (its S_L / methane's)^2, the mixtures' diffusivities alike (most of each
is air): an estimate, its method `law_scaled`, its error the flame speeds' (some 5 %) twice, a tenth.

**Heats and vapour pressures**: NIST Chemistry WebBook, SRD 69 (gas, condensed and phase change data):

| | propane | n-butane | methanol | propan-2-ol |
|---|---|---|---|---|
| gas formed, kJ/mol | -104.7 ± 0.5 | -125.6 ± 0.67 | -201.49 (by its burning) | -272.3 ± 0.92 |
| gas heat capacity at 298 K, J/(mol K) | 73.60 | 98.49 | 44.06 | 89.32 |
| liquid formed, kJ/mol | | | -239.5 ± 0.2 | -317.0 ± 0.3 |
| vaporised at 298 K, kJ/mol | 16.25 | 22.4 | 37.6 ± 0.5 | 45 ± 3 |
| boils, K | 231.1 ± 0.2 | 273 ± 1 | 337.8 ± 0.3 | 355.5 ± 0.4 |
| vapour pressure, log10 bar = A - B / (T + C) | 4.53678, 1149.36, 24.906 (277.6 to 360.8 K) | 4.35576, 1175.581, -2.071 (272.66 to 425 K) | 5.20409, 1581.341, -33.50 (288.1 to 356.83 K) | 4.8610, 1357.427, -75.814 (329.92 to 362.41 K) |

**What it means for a cartridge.** Butane stands at 2.07 bar at 20 C and 1.05 bar at 0 C, so a butane cartridge weakens as
its liquid cools and gives next to nothing near freezing; propane does not, at any temperature a room has.

**More, read 2026-12-18** (in full in DATA_SOURCES "Fuels (Stage 565)"): the liquids' densities and heats at 25 C from
the WebBook's fluid tables (propane 492.36 kg/m3 at 9.52 bar, butane 572.83 at 2.43 bar, methanol 786.24; their heats
of vaporisation 14.80, 21.01, 37.46 kJ/mol); propan-2-ol's density from Alaoui, Montero and Bazile 2012 by NIST's ThermoML
(780.8); the vapours' diffusion in air from Tang et al. 2015 as NIST TN 2279 lists them; Westbrook and Dryer's one-step
rates for propane and methanol as a CFD reference reprints them (its ethanol row is the game's, which another reprint
gave). PubChem's robots.txt refuses Claude's crawler: not used.

**Choices.** The fuels are given what burning and boiling need, not a liquid's whole rows (viscosity, tension, colour,
how it mixes with each other liquid): a cartridge is sealed and a spirit burner is filled from its own bottle. A liquid
without its own rows flows as water does (GAME_SPEC §8), so a jar of methanol on the bench would still pour. Equations
with half moles of oxygen are written for two moles of fuel, the rate's prefactor halved, so the fuel burns at the
source's rate.

**The kernel needs nothing new**: `Simulation::feed_flames` already feeds whatever gas a burner's main holds and burns it
by whichever gas-law reaction takes it (any coefficient). What is methane's alone is in the lab (`flame::methane_j_mol`,
the main's methane, the flame field's ladder).

## 3. A flame of any fuel

The solver read one gas burner, the Bunsen, on methane. A **make** is now any object of `data/flame.json`'s "field" that
names a `fuel` (its row in "fuels"), with its bore, its gas wide open, its least and its primary air: `Data::Burner`.
`gas_burner(d, make, valve)` is the Bunsen's stream with the make's numbers; `bunsen(d, valve)` builds the Bunsen's make
from the old fields and calls it, so every Bunsen rung is what it was, to the bit. `chem_flamegen` solves each make's
ladder and its sides as the Bunsen's.

**Keys.** A rung's key is the solver's text and every value it read. A make's rows are read after all the rest
(`shared_reads` counts what came before): a Bunsen's and a spirit burner's rungs are keyed by that prefix alone, so a make
added solves none of theirs again, and each other make's by the prefix and its own reads (its object's and its fuel's
paths), so a second make solves none of the first's again. The solver's sources changed in this stage, so every rung was
solved again once, on the runners (`make flame-fields`).

**In the lab** `flame::Bunsen` is per make (`gas_burner(kind)`: the Bunsen's or the cartridge's), and `gas_at`,
`stream_at`, `holds`, `burnt` and the limits take one. Its heat of burning is `burnt_j_mol(table, fuel)`, from any
CxHyOz's formation and the table's carbon dioxide, steam and oxygen (methane's `methane_j_mol` to its bit). A flame
strikes back as its fuel's speed squared over methane's: butane's line is 1.24 times the Bunsen's (NACA Report 1300,
page 191); it blows off on methane's line (its page 197).

## 4. The cartridge burner

A bench `burner` with `"make": "cartridge"` (`fuel_g`, 190 unless given). Its main is a rigid cell of `can_ml` holding the
fuel's liquid and its vapour (set at the rated pressure as it is made; the first steps bring it to the liquid's vapour
pressure at the room's temperature), joined to the room's air by `can_w_k`. Its gas at a valve is the Bunsen's way of
the make's `gas_ml_min`, times `jet_share`, the square root of (its can's pressure over the room's) over the rated
(`rated_kpa`, butane's at 20 C less an atmosphere). Nothing new in the kernel: the feed takes the vapour, the fast
equilibrium boils the liquid to stand at its vapour pressure, and the boiling's heat comes out of the can's. So:

- wide open at 20 C it burns 60 g/h (the maker's), 0.77 kW;
- the can cools (6.6 W of boiling against 0.3 W/K from the room: toward some 0 C) and its gas falls with it;
- in a room at 0 C butane stands barely over one atmosphere: a small flame; at 30 C 1.3 times its rating;
- empty, its vapour falls to the room's pressure and its flame goes out (`follow_burners`: less than half its gas burnt).

Measured (`test_cartridge.cpp`, 2026-12-19):

| | its gas | its can | its flame |
|---|---|---|---|
| 20 C, its first minute wide open | 59.3 g/h | 19.2 C, 203 kPa | 748 W |
| half an hour on | 37.5 g/h (63 %) | 8.8 C, 143 kPa | |
| a room at 0 C | | 103.3 kPa (NIST's 103.4) | 105 W |
| a room at 30 C | | 284 kPa | 1,000 W |
| 4 g, ten minutes on | none left | 100.3 kPa | 0 W |

**Names.** As first written the new liquids were `propane_liquid` and `butane_liquid`, their gases `propane` and
`butane`: the other way round from the table's own (`ethanol`, `ethanol_vapour`), so Stage 563's generator made
`solid_propane_liquid`. Now the liquids are `propane` and `butane`, the gases `propane_vapour` and `butane_vapour`; a
fuel in `data/flame.json` names its gas by `flame::fuel_gas` (the species of its name where that is a gas, as methane,
else its `_vapour`).

**The records.** The demo's and Pressure's sessions' digests moved at their first steps: the table is larger (eight
species and their generated solids, twelve reactions), so every cell's amounts and the table's hash are. No reading moved
(0 of either session's): recorded again, as the rule has it.

**A fault found in the kernel's builder.** A bench with a cartridge was refused: "a temperature is set in a cell that
cannot have one". `World::Builder::build` asked whether a cell had a temperature before giving it the energy of the
temperature set: at no energy a sealed can of liquid butane works out to some 1,300 K, where its liquid (growing as
water's does past its range) leaves no room. Methanol, propan-2-ol and ethanol passed by chance (2,000 K and more, past
where the growth stops). Now its energy at the temperature asked comes first, then its state there: a world that was
built is the same to its bit; only a sealed cell of a liquid whose vapour stands over the room's could have been
refused.

Its view: `make`, `can_c`, `can_kpa`, `fuel_left_g`, in its readout. Saved: `gas_make` (the can is a cell, saved as
any). Its picture: a low can and its burner's tube; its flame field the make's own ("cartridge", solved at build). About:
`kind:cartridge_burner`. The palette offers it.

## 5. Moved: the spirit burner's fuels and its wick

The spirit burner's other fuels want their own flame fields (the solver's spirit is ethanol's: its wick's vapour at its
boiling point, its soot) and their own measured burning (Spalding's B, the film's k/cp, autoignition, the radiant
share), and a wick raised or lowered is a new control (a command, its journal, its condition, its readout and its
keys, as the collar was in Stage 523). Each is a stage's worth: they go to the next stage of the track, with methanol and
propan-2-ol already in the tables (565.2).

## 2. Open

- The Bureau of Mines' own measurements of flashback and blow-off (Grumer, Harris and Rowe, Report of Investigations 5225,
  1956) are held by two sites that refuse automated readers: not read. A person could download it.
- Each fuel's soot and smoke point (TDD 535, 535.2): NACA Report 1300's chapter IX (its Figure 232, Schalla et al.'s
  smoke-free fuel flows) is the lead.
- Westbrook and Dryer 1981 itself not read (the course copy at ronney.usc.edu did not answer; the Internet Archive lists
  a copy and serves none). Butane's and propan-2-ol's rates are estimates (propane's and ethanol's).
- Propan-2-ol's vapour pressure at a room's temperature is its 57 to 89 C row extrapolated: 5.8 kPa at 25 C.
- An ideal vapour boils on its vapour pressure's slope: propane takes 18.6 kJ/mol to boil where the fluid tables give
  14.80 at 25 C, so a propane cartridge cools a quarter faster than a real one; butane a tenth.
