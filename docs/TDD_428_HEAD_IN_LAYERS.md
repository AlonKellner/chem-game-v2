# TDD 428: the head in layers (Stage 428)

The roadmap's T-SEP-6 (`docs/roadmap/SEPARATION.md`; R-SEP-2). Each layer of a column stands at its top's pressure
and the weight of what stands over it: a gas's activity there, a condensed species' potential, the joint solve and
the settling read it. The user's decisions (2026-12-12): one general law at every field; the head reads the column's
own field (T-SEP-1, Stage 420), so a centrifuge's foot at 20 bar follows from the same law as a beaker's at 1 kPa.

**Δ:** every layer's equilibria move by its head, a part in 1e5 of RT for a condensed reaction at 1 g; water at a
deep vessel's foot boils hotter by some 0.03 K a centimetre. The records' readings are held in §5.

| Phase | What | Status |
|---|---|---|
| 428.1 | The core: `CellMeta::head`, `World::set_head`, `Simulation::weigh_heads` (as a step begins and before its settling); thermo reads it (a layer's pressure ratio, `over_room`, the affinity probe; `potential_over` public, `mixing_partials`); the joint solve takes it | Done |
| 428.2 | `Ideal::Level` and knob V5 `pressure.head` (a vessel's; a hot floor's boiling with it, `Floor::level`); the head saved (`head`, since 428) | Done |
| 428.3 | P3, the heads rise down a column, with its self-test; P2's text | Done |
| 428.4 | Tests: `test_head.cpp` (closed forms at 1 g, 2 g and a rising field; the knob; water's boiling under a head by Clausius and Clapeyron; P3) | Done |
| 428.5 | Records: the readings that moved, all within resolution; the corpus with the head; shares' masks past 32 reasons | Done |
| 428.6 | The user's test | Signed off (2026-12-13) |

## 1. The law

A layer at a height h in its column, of density ρ, under cells of densities ρⱼ:

  p(h) = Σⱼ ρⱼ (ψ(topⱼ) − ψ(floorⱼ)) + ρ (ψ(top) − ψ(h)),  ψ(h) = a₀ h + w₂ (H h − h²/2)

ψ is Stage 426's: the field's work on a kilogram from h down to the floor, in the column's own field a(d) = a₀ + w₂ d
(Stage 420). The head is p's mean over the layer's volume, by the Gauss–Legendre three points Stage 426 takes ψ's mean
with: exact for a cylinder in a linear field, where it is g/A times the mass over the layer and half its own. The
top's own liquid (a film, or the whole column's liquid before it is layered) is the uppermost weight.

The weight over a layer is more than the head of any layer over it (that one's head is its own mean depth's, above
its floor). So the heads rise down a column: P3.

## 2. What reads it

What a layer's chemistry stands at, and nothing else:

- **A gas's activity in it**, y P/P° with P its top's pressure and its head (`mix.pressure_ratio`: `activity`,
  `mix_at`, the affinity probe; a pressed layer's `pressed_ratio` with it). Its water boils when its vapour pressure
  passes them: Clausius and Clapeyron's R T²/L ln(P/P₀), 0.27 K under 10 cm of water at 1 g (`test_head.cpp` holds the
  affinity's nought under 10 kPa to it, within 5 %).
- **A condensed species' potential**, v (p − k p²/2) over its top's (`potential_over`, an open layer's `over_room` its
  head): its own volume and its partial molar volume of mixing (Stage 427), held over the extent as the probe holds it.
  At 1 g a reaction that changes the volume by 10 cm³/mol moves by 0.01 J/mol a kilopascal, a part in 2.5e5 of RT.
- **The joint solve** (`EquilibriumSolver::open`, `over`): its pressure the room's and the head, each species' g the
  head's potential with it (`mixing_partials`, at the cell's mixture as it stands, as the probe), so the solve and the
  settling agree (the corpus's `equilibrium.3`).

- **A hot floor's boiling** (`lab/bubbles.hpp`, Stage 53) already stood at the liquid's surface pressure and its
  head, ρ g depth (0.26 K under 10 cm of water): what boils a beaker of one liquid, which a column holds in its top
  cell (no layer, so no head of the core's). V5 off takes that head away too (`Floor::level`), so the knob's limit
  is one pressure down the column for the floor as for the layers.

Not read: a layer's energy (E = U + P_atm V, its enthalpy at its top's pressure), its entropy (`entropy` at its top's
pressure: what T2 sums), its volume (squeezed at its top's pressure: Stage 88's sizing of a sealed vessel unchanged).
The work a column's weight does is gravity's (Stage 426's ledger). A first version put the head in the entropy too;
then a head that changed between steps (a layer warming, a pour) moved a layer's entropy with no process behind it,
and T2 fired (some 1e-6 J/K a step in the layers bench). With the entropy at the top's pressure, the only entropy the
head's chemistry costs is second order: the settling stops where the head's affinity is nought, short of where the
top's pressure's would, by a part in 1e5 of its extent; the entropy lost is of that squared.

## 3. When it is kept

As a step begins (`begin_step`: what a command between steps left, after the columns are grown) and as a step part
just before the settling (`run_processes`: what the step's processes left; the closure and the equilibria read it,
and P1 at the step's end reads what they did). Weighing it after the settling instead (a first version) left P1
reading a head the settling had not stood at (P1 fired on bisulfate, 0.003 J/mol). It is saved (`head`, written
where it is not nought, since 428), so a lab loaded reads what one played on would; a save from before has none, and
its first step weighs it.

## 4. The knob

V5 `pressure.head` (kind "process", a vessel's, group "model" by its letter, as S5): off, the vessel's cells take
`Ideal::Level`, and its column's heads are nought: one pressure down the column. Its entropy and its energy stand at
its top's pressure either way, so it may change between steps as a process knob does (a model knob is the whole
bench's because an entropy that changed meaning across a pour would fail T2: this one's does not). It is in the
textbook preset.

## 5. Records

Every reading within its instrument's resolution (`make verify-check` on the runners, the branch at 3017cf2e):
the records made again as they are (`make sessions`, `make records`; no approval needed). The sessions, digest for
digest, as they were. The digests that moved, by the most a reading moved, of its resolution:

| Experiment | Readings moved | The most, of its resolution |
|---|---|---|
| thermometer_ideal | 42 | 0.278 |
| thermometer | 26 | 0.0196 |
| alum | 865 | 0.0125 |
| ammine | 3,234 | 0.00643 |
| electroplating | 42 | 0.000343 |
| copper_cycle | 518 | 6.75e-05 |
| iodide_electrolysis | 34 | 8.49e-06 |
| battery | 154 | 1.15e-07 |
| divider | 28 | 8.86e-08 |
| oil_and_water | 27 | 3.88e-08 |

and 20 more whose digests moved with no reading moved at all (dilution, neutralisation, precipitate, calorimeter,
yield, standardise, carbonate_curve, buffer, antacid, conductivity, ksp, hardness, lechatelier, qualitative,
gravimetric, sulfate, crystal_violet, peroxide, iodine_clock, specific_heat). Mixtures and the rest as they were.
Alum's points moved, so its pace parts were recorded again (`make pace-parts`).

**The settlings' corpus.** A layer's head is now part of what its chemistry reads, so a corpus line carries it
(`meta.head`, where it is not nought: `chem_tool pace --corpus`), the corpus's tests read it (`test_corpus.cpp`'s
cell made again with it; `test_equilibrium.cpp`'s solves at room plus head), and `Simulation::settle_cell` keeps a
cell's head as it stands (its `begin_step` would weigh the lone layer's column again). Harvested again (the plays on
the runners, the layered ones and the sessions here): 1,542 lines, 40 with a head; `equilibrium.3`'s solves 915
of the 1,403 within 2 quanta (427's 917 of 1,404).

**Shares.** V5 made the textbook preset's reasons 32: `shares::measure` held a set of reasons in 32 bits, and its
mask of them all, `1 << 32`, was undefined (nought on this machine): every measure against the textbook failed D34
("loss.room is named 0 times"). The masks are 64 bits now (a static assertion: every knob fits); a test measures
vinegar against the textbook as the smoke does. The pending experiments' smoke passes.

## Tests

- `native/tests/game/test_head_lab.cpp`: the layers bench's heads saved (five, the first 180 Pa), a lab loaded from the
  save digesting and stepping as the one played on; V5 off, none saved; a floor under 10 cm of water boiling 0.26 K
  over its surface, V5 off at its surface's.
- `native/tests/test_head.cpp`: a cylinder's heads g/A times the mass over each and half its own (water over mercury,
  to 1e-9); twice the field twice the head, a rising field's to its closed form (1e-6); the knob's none; water's
  boiling point under 10 kPa of head by Clausius and Clapeyron (5 %); P3 clean and corrupted.

## Open

- A layer's volume does not give to its head (V2's compressibility at its top's pressure): under a millionth at 1 g,
  a ten-thousandth at the foot of a 5 cm tube at 4,000 g. A centrifuge stage (T-SEP-3) may want it.
- The head is weighed twice a step, not after each process: a pour's head is a step stale until the settling.
