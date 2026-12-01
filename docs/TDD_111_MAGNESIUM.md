# TDD 111: Magnesium burned in a crucible, and a metal's specific heat (Stage 111)

## The request

Curriculum step I's last experiments (`docs/CURRICULUM.md`): 9, the empirical formula of magnesium oxide, and 21, a
calorimeter's constant and a metal's specific heat. Reserved at Stage 108's planning. The user's choices (2026-11-30):
- **Scope:** 9 and 21; experiment 51 (alum, a copper ammine brought out by ethanol, salts in mixed solvents) the stage
  after.
- **Nitride:** magnesium makes oxide and nitride, the nitride forming where the oxygen runs out, its rate calibrated (none
  measured; teachers who tested the crucible's product found none).
- **Buoyant exchange:** a crucible probe showed lifting its lid barely mattered, the mouth exchanging by diffusion alone.
  The user chose a general mechanism: every vessel whose gas is lighter than the room's exchanges it by buoyancy too.
  On every vessel it broke boiling (a beaker on a full burner stalled at 86 C: a wet vessel's gas is held saturated, a
  real one's is not, and its mouth carried some 17 times the measured evaporation of hot water); the user chose
  (2026-12-01) that a vessel holding a liquid keep to diffusion until a liquid's evaporation is rated at its surface.
- **Goldens:** the demo's and the pressure session's records re-recorded with the user's approval (2026-12-01).

## The design

- **A gas driver** (GAME_SPEC §7): the surface law's driver may be a gas, its activity its partial pressure over the
  standard's, its transport the gas's diffusion to the grains (Sh 2) from its concentration to nought at the surface.
- **Magnesium's reactions**:
  - its oxidation (Ea 148 kJ/mol, Nie et al.; the prefactor calibrated to Wu et al.'s bulk magnesium at 500 C);
  - its nitridation (a thousandth of the oxidation's prefactor: a calibration);
  - the nitride burning in air to the oxide (design);
  - the nitride's hydrolysis to the hydroxide and ammonia (design);
  - the hydroxide's dehydroxylation (Kissinger's fit to Trittschack et al.'s DTG peaks).
- **Buoyant exchange** (GAME_SPEC §6): `Edge::convection`, a volume each way a second, every gas alike, beside the
  diffusion in the same relaxation; the lab sets it at each dry vessel's mouth by Epstein's law (`walls::exchange_flow`),
  through a stopper's bore or a lid's gap the smaller of the two, cut by a net outflow as Cooper's combined model has it
  (`walls::exchange_left`: a boiling flask purges its air). Only gases cross an exchange (a convection carried no
  diffusion coefficient to stop a solid). Every edge's exchange from the fractions as the process began (two flasks
  alike, on one room's air, now exchange alike whatever their order).
- **The crucible**: porcelain (CoorsTek's density and conductivity; mullite's heat capacity; glazed porcelain's emittance),
  CoorsTek's 66136, a cone from its base; its lid a stopper with `lid_mm` and a gap; a pipeclay triangle on the screen.
- **What the probe found**: with the lid on, the ribbon burns over some six minutes as air comes through the gap, the
  crucible at 1090 C, the product all oxide; lifted, it flares (100 mg in ten seconds), the flare using its oxygen up so
  fast that nitrogen takes some (0.00076 mol of nitride), which the air burns to oxide within a minute while the
  crucible is hot. A crucible taken off the heat mid-burn keeps its nitride: the water step's case.
- **Aluminium and lead** as metals (lead a new element), their optical constants measured.
- **A thermometer's `caught_up`** condition: a tutorial waits for the reading before taking it.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 111.1 | Data: the species, the reactions, their calibrations and gates; sources | done |
| 111.2 | The core: the gas driver; buoyant exchange; invariants (E1) | done |
| 111.3 | The lab: porcelain, the crucible and its lid, the probe | done |
| 111.4 | The screen: the crucible, its lid, the triangle; pictures | done (pictures with the play) |
| 111.5 | The experiments `magnesium_oxide` and `specific_heat` (strict, free, at a person's pace) | done |
| 111.6 | Docs, the commit gate and the pre-land, the user's sign-off | done |

## Measured

- Oxidation at 500 C: 5.47 mg/cm² of oxygen in 22 h (Wu et al.'s 5.49).
- Dehydroxylation: every DTG peak within 1.8 K of Trittschack et al.'s, 1 to 32 K/min.
- Nitride in an open crucible at 700 C: 0.2 % of the product.
- `magnesium_oxide`: 0.2498 g of magnesium took 0.1644 g of oxygen, Mg : O 1.000 (weighed cold: weighed at 50 C the
  crucible read 3 mg light, its warm air lighter than the cold it displaces).
- `specific_heat` (aluminium): the cup's constant 1.5 J/K (its foam's 3.0), c 0.933 J/g K (the CRC's 0.897 at 25 C).
- The demo: its dry flask cools to 30 C 22.6 s sooner; its crystals 10.057793 g (10.057796), its distillate 26.6728 g
  (26.6910), in 14,318 guided steps (28,425). The pressure session prints what it printed.

## Open

- **Smoke**: magnesium burning in open air loses 82 % of itself as oxide smoke (Coffin); a lifted lid here loses none.
- **Magnesium's flame**: a ribbon burns in its vapour at over 3000 K, blinding white; here the crucible's contents glow at
  their cell's temperature.
- **Heat capacities held constant**: over 25 to 100 C the metals' means are 1 to 3 % higher than at 25 C (aluminium
  0.922 J/g K); the lump's c is the table's 25 C value.
- **Water carried with a lump**, its heat into the cup: none here.
- **Buoyant exchange at a crucible's density ratio** (4) is beyond what was measured (Δρ/ρ̄ ≤ 0.2).
- **A wet vessel's buoyant exchange** waits for a liquid's evaporation rated at its surface (its gas then no longer held
  at saturation): an open beaker of hot water exchanges by diffusion alone here.
- **A hot dry vessel's heat by buoyancy**: the exchange moves gases down their fractions, so the same air at two
  temperatures carries no heat by it (the crucible's air cools by its walls).
