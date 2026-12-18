# TDD 565: fuels, and a gas cartridge burner (T-BURN-8)

R-BURN-4 in part. GAME_SPEC §7 "A gas burner's flame", "Burning in a flame"; §13 "The Bunsen burner", "The spirit burner".
Built on Stage 538.

| Phase | What | Status |
|---|---|---|
| 565.1 | The sources: each fuel's heats, vapour pressure, flame speed, flame temperature, limits, soot | heats, vapour pressures, densities, diffusion, rates, flame speeds and temperatures read (§1); soot not yet |
| 565.2 | The kernel's data: propane and butane (liquid and gas), methanol, propan-2-ol, their boiling and burning | done: eight species, eight reactions, `test_fuels.cpp` (5 cases); DATA_SOURCES "Fuels (Stage 565)" |
| 565.3 | A flame of any fuel: the lab's flame, and the solver's fields for each | |
| 565.4 | The cartridge burner: its gas its liquid's vapour, so it cools and weakens as it runs, and empties | |
| 565.5 | The spirit burner's fuel, and its wick raised or lowered | |
| 565.6 | Records, docs, the look | |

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
