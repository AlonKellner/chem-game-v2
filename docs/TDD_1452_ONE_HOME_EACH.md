# TDD 1452: one home each for water's surface tension and borosilicate glass; water's two permittivities held

The findings ledger's Q-8 (QA, 2026-12-25); Chem's choices (the data's owner). No number changes: every value read
from its new home is the same double (2.23 x 1000 = 2230.0; 63 x 1e9 = 63e9; the tension's B in N/m 0.2358 is
235.8 mN/m), so no record should move; a digest that moves by a unit's last bit is said in the ask.

| What stood twice | Its one home now | Readers changed |
|---|---|---|
| Water's surface tension against its vapour (IAPWS: B, b, mu, Tc) in `data/boiling.json` `surface_tension` and `data/flow.json` `tension` | `flow.json` `tension` (the core's `chem::surface_tension`) | `lab::bubbles::surface_tension` calls the core's; boiling.json's block and its sources.json entry removed |
| Borosilicate glass 3.3's density in `instruments.json` `walls_g_cm3.glass` and `sound.json` `wall.kg_m3`; its Young's modulus and Poisson's ratio in `sound.json` `wall` and `walls.json` `shock.materials.glass` | `walls.json` `shock.materials.glass` (`density_g_cm3` 2.23 added: ISO 3585) | `instruments.cpp` (`wall_density("glass")`) and `sound.cpp` (`glass_e_pa`, `glass_kg_m3`, `glass_poisson`) read `shock::material("glass")`; sound.json's wall entry removed, the ISO 3585 entry moved to walls.json |

Kept, and held: `optics/media.json`'s glass density (the optics' table set, below the lab, which a model's set may
replace; Chem's choice: its own copy, held equal to walls.json's in the default set by `shock: the optics' glass is as
dense as the walls' glass, its one home (Stage 1452)`, its sources.json entry naming the home). Left as they are: latex, foam and porcelain in `instruments.json` (Torch's).

## Water's two permittivities

By design (Chem): 79.99 in `data/liquids.json` is the mixture's (the ethanol series' x = 0 row, Mohsen-Nia and Amiri),
80.10 at 20 C in `data/solutions.json` the solvent's by temperature (Malmberg and Maryott). Written in
`docs/DATA_SOURCES.md` and held by `liquids: water's dielectric constant in a mixture is the ethanol series' own end, and
within half a percent of its table by temperature at 20 C (Stage 1452)`: the first equals the series' row exactly; the
two are 0.14 % apart.
