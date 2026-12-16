# TDD 546: the ultracentrifuge, part 2: a protein scanned while it spins

T-SEP-10 (`docs/roadmap/SEPARATION.md`; R-SEP-4, R-SEP-5, R-SEP-6, R-Y3-PHYS), after part 1 (Stage 508). The user's choices
(2026-12-16): **haemoglobin**, which is seen in the game's light, and **a real analytical machine** that scans its cells
while they spin.

## Phases

| Phase | What | Status |
|---|---|---|
| 546.1 | Sources read: the machine, its cells, its scan; the protein's mass, volume, diffusion, colour. Spec | In progress |
| 546.2 | The kernel: a solute's front kept inside a layer (§2), against the Lamm equation | |
| 546.3 | Haemoglobin, each value held to its source | |
| 546.4 | The machine, its cell, its scan and what it plots | |
| 546.5 | `sedimentation_velocity` and `sedimentation_equilibrium` (year 3): strict, by hand, free, by keys | |
| 546.6 | Records, docs, the user's look | |

## 1. The machine (read)

Beckman Coulter, *An-50 Ti and An-60 Ti Analytical Rotor, Cells, and Counterbalance*, LXL/A-TB-003HA (October 2011), for the
Optima XL-A; B. Demeler, *Analytical Ultracentrifuge User Guide, Volume 1: Hardware*.

| What | Value |
|---|---|
| Rotor An-60 Ti | 4 holes: 3 cells and the counterbalance; 60,000 rpm |
| Field at it | 262,000 × g at the cell's centre (65 mm), 290,000 at its foot (72 mm) |
| Down from full speed | 3½ min |
| Temperature | 0 to 40 °C |
| A double-sector cell (aluminium, 334623) | 12 mm of liquid for the light to cross, a sector of 2.5°, 14 mm long, 0.45 mL a sector, to 60,000 rpm |
| A channel for equilibrium | a column of some 3 mm, 0.12 mL |
| The scan | absorbance, 190 to 800 nm; one sector's solvent taken from the other's sample; at most about 1 |

## 2. A front kept inside a layer

What a field of 10⁵ g does to a protein is not what it does to a salt. Its drift over its diffusion, σ = (M − v̄ρ) a / RT, is
some 9 per mm at 60,000 rpm: the solution clears from the top behind a front 1 to 2 mm wide that travels to the foot.

- **The closed form kept for a layer** (Stage 444, Mason and Weaver's) is for one field over its height and a layer of one
  breadth. Here the field and the breadth both rise with the radius.
- **Layers would be the wrong place for it.** Tried on the Lamm equation outside the game, 32 equal layers by Stage 452's law
  read the front's speed 2 to 3 % low and its spreading 1.8 to 3 times too wide; and 0.3 g/L in 0.45 mL is some 2,000 whole
  quanta, 60 a layer. The user's rule (2026-12-12) is the answer: a gradient is a profile in a layer, never many layers.

So the kernel keeps the solute's own profile down the column, finely, and the layers' amounts follow from it.
