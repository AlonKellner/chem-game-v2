# TDD 546: the ultracentrifuge, part 2: a protein scanned while it spins

T-SEP-10 (`docs/roadmap/SEPARATION.md`; R-SEP-4, R-SEP-5, R-SEP-6, R-Y3-PHYS), after part 1 (Stage 508). The user's choices
(2026-12-16): **haemoglobin**, which is seen in the game's light, and **a real analytical machine** that scans its cells
while they spin.

## Phases

| Phase | What | Status |
|---|---|---|
| 546.1 | Sources read: the machine, its cells, its scan; the protein's mass, volume, diffusion, colour. Spec | Done |
| 546.2 | The kernel: a solute's front kept inside a layer (§2), against the Lamm equation | Done |
| 546.3 | Haemoglobin, each value held to its source | Done |
| 546.4 | The machine, its cell, its scan and what it plots | Done |
| 546.5 | `sedimentation_velocity` and `sedimentation_equilibrium` (year 3): strict, by hand, free, by keys | Done |
| 546.6 | Records, docs, the user's look | In progress |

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

**What it comes to**, against Squire and Himmel's table (`test_haemoglobin.cpp`; a cell of 2.5° from 60 to 72 mm, 0.3 g/L):

| | Table | The game, steps of 10 s | Steps of 300 s |
|---|---|---|---|
| s, S | 4.22 (4.01 from its own D, v̄ and M) | 4.02 | 4.02 |
| D, 10⁻⁷ cm²/s | 6.02 | 6.10 | 6.10 |
| M at rest, g/mol | 64,610 | 64,850 | |

s is not given to the game. It follows from the mass, the volume and the diffusion.

**A front of what is not seen.** Any dilute uncharged solute keeps a front where the field orders it enough: the air's oxygen
in a dense caesium chloride solution does too (met at 546.4: its slabs had cut the gradient's picture into steps). The law is
the same; only a solute with a colour makes slabs in the picture.

## 3. The scan

Absorbance at each tenth of a millimetre, by Beer and Lambert over 12 mm, from each layer's amounts and their profiles there.

- **The boundary's radius** is where the scan is half its plateau: for a symmetric boundary, the second moment's place to
  within what the sector's widening moves it.
- **Its spread** is read from its quarters, as a person reads it off a plot: half their distance over 0.6745.
- **The plateau** thins as the square of the meniscus's radius over the boundary's. The scan's does, to 1.5 %.
- **Why the spread is not plotted against time.** The field grows outward, so it stretches the boundary as it carries it out,
  by as much as its radius grows. The spread squared against time gave D 17 % high. As a share of the radius the stretching
  cancels: (spread/r)² = D/(ω² s) · (1/r₀² − 1/r²). The report asks for that, and it gives 5.96.

## 4. The machine on the screen

- **Its scan has a panel** beside the readout, where the notebook opens over it. In the readout, with a tutorial's card over
  it, the plot lay under the record buttons: a click on "+ front" moved the cursor.
- **The cell is in a closed housing**, so the panel shows it as it looks through its windows: the absorbance at every
  nanometre at each radius, by daylight. Out of the rotor the cell itself shows its boundary, clear over red.
- **Put right in passing:** the "+" buttons' names (a multimeter's volts and a rotor's speed said mL), a centrifuge's speed
  and timer written over their buttons, a long experiment's name run over "pause".

## 5. The experiments

| | `sedimentation_velocity` | `sedimentation_equilibrium` |
|---|---|---|
| Cell | 0.42 mL, 0.8 g/L (A 0.79 at 542 nm) | 0.10 mL, 0.4 g/L: a column of 3 mm |
| Run | 60,000 rpm, two hours | 12,000 rpm, two days |
| Read | the boundary and its spread, each 30 s, from 61.5 to 67 mm | the absorbance at four radii |
| Found | s 4.0 S, D 6.0 × 10⁻⁷ cm²/s, M 65,000 | M 64,800 |
| Played | strict, at a person's pace, free, by keys | the same |

## 6. Left open

- **What a protein's crowding does** to its speed (some 1 % for each g/L) and to its boundary's dense side.
- **Interference optics**, and a scan of cells in the other places.
- **Two proteins** in one cell: each keeps its own front; a scan reads one boundary.
- **Lone dark pixels round the cell's meniscus, seen close** (at 12x or so; the cell is 7 mm wide). They are in the CPU's
  pass as in the GPU's, the same 14 in a patch of 120 by 40 in double and in single precision, and the same with every
  limit on a ray lifted. So they are neither a float's fault nor a ray given up: a pixel's few fixed points meet a dark
  thing bent small in the meniscus's rim and the glass beside it. Not held to the truth's mean yet; the zoom track's
  (`data/plays/sedimentation.json`, mark `close`, shows them).
