# Stage 411: a liquid's layer at a wall driven by its density's whole span

GAME_SPEC §6 (the wall in rings; a vessel in a vessel). This stage closes TDD 404's Open item, "the beaker's exchange of
air at its mouth still amplifies". That item named the wrong suspect. The amplifier was the natural convection of an ice
bath's water at a ring of the beaker's glass, where the ring's film sat at water's densest.

## 1. The cause

The probe was 404's: alum's bench with the room nudged by 1e-9 K, played beside the plain bench, with temporary traces
(since removed) of the beaker's mouth, its rings and its cells' heat by edge.

1. **The mouth was not the cause.** The mouth's exchange and convection are set only past a 1e-3 relative change. Those
   updates came at the same steps in both runs until 1040 s, after the runs had parted at 827 s.
2. **The bath took more heat in the nudged run.** From 827 s the bath's ice melted faster there (4 mg more by 827.7 s,
   12 mg by 830 s). The beaker's temperature parted at 8e-5 K a second.
3. **One ring flickered.** The beaker's ring 5 stood over its own warm gas (G 0.0144 W/K) and under the bath's water. It
   sat at 8.49 °C. Its contact with the bath jumped from step to step: 0.067, 0.058, 0.093, 0.066 W/K, ±50 % every
   sixth of a second. The two runs' values had nothing in common (0.067 against 0.022 at 824 s). The ring's temperature
   parted by 0.36 K within four seconds.
4. **The ring's film sat at water's densest.** The convection into water (`walls::into_water`, Churchill and Chu) drives
   its layer by Boussinesq's `|β(film)| ΔT`. Water's β, interpolated between its 2 °C and 7 °C rows, is nought at
   4.244 °C, and the ring's film, halfway between 8.49 °C and the bath's 0.0025 °C, was at 4.24 °C. There the Rayleigh
   number is nought, the Nusselt number falls to its conduction limit (0.68), and its slope in the ring's temperature is
   infinite (`Ra^¼`). The ring settles there because the bath takes least heat from it there. Each step the
   conductance is set from the ring's temperature at the step's start, so with an infinite slope the ring flickered
   about the cusp and amplified any difference.

The cusp is the Boussinesq form's, not water's. Across a layer from 0 °C to 8.5 °C, the water at 4 °C is the densest in
it and drives the flow, even where the densities at its two ends are the same. A wall at 8.488 °C in ice water passed 17.7
W/(m² K), against 324 at 14 °C.

## 2. The rule

`walls::layer_drive(wall, fluid, β(film))` is what drives a liquid's layer at a wall: its density's relative span
across the layer.

- **Both ends expand alike** (their β of one sign): `|β(film)| ΔT`, Boussinesq's, bit for bit as before.
- **The expansion turns within the layer** (water's densest, about 4 °C, lies between the wall's and the liquid's
  temperatures): Boussinesq's plus the lesser side's span. β is taken as straight between its ends' values, so it is
  nought at `densest = lo + (hi − lo)·|β_lo| / (|β_lo| + |β_hi|)`. Each side's span is `½|β|·(its width)`. The layer's
  whole span is the larger side's. Boussinesq's is their difference, so the lesser is added.

The drive is continuous: it gains nothing as the turn enters the layer at either end, where the lesser side is nought.
It is never nought while the ends differ. Its slope is bounded: 1.6e-4 a kelvin over a sweep of the wall from 0.5 °C to
14 °C in 1e-4 K, the least drive 1.5e-5 a kelvin of ΔT, where Boussinesq's alone came to 8e-11. A wall at 8.488 °C in
ice water passes 218 W/(m² K), against 343 at 14 °C.

The ends' β are read only where the layer's colder end lies below the highest row at which some liquid's expansion
turns sign (`walls::expansion_turns_k`; water's 7 °C row). Every other call is as it was, bit for bit, at no added cost.

## 3. What it moves

Where a wall meets water across 4 °C its heat flows faster than before: alum's ring 5 now sits at 2.6 °C, its contact
with the bath 0.36 W/K, smooth step to step. In the probe, the plain and nudged runs' ring 5 now agree to 3e-8 K.

**The chaos probe** (404's: the room nudged by 1e-9 K on eight benches each, played on the runners) now finds alum
within 0.075 of a resolution (1.54 after Stage 404, 354 before it) and ammine within 0.03 (1.4).

**Records.** Every other wall's convection is the same bits as before: Boussinesq's Rayleigh number is taken in its
own order and the densest's span is a term of its own, added only where it is not nought. (A first version folded the
two into one product, `G (|β| ΔT)` for `(G |β|) ΔT`, which moved the last bits of every water convection and every
golden record's digest; a test now holds `into_water` to the old expression bit for bit.) The sessions are as they
were. Nine golden records moved, re-made with the user's approval (2026-12-12):

| Experiment | Readings moved | The most, in resolutions | Its report's most |
|---|---|---|---|
| alum | 2515 | 154 (the bath's ice, 1.1 g more kept) | 0.0022 (the yield 79.7031 to 79.7033 %) |
| ammine | 8516 | 115 (its ice bath) | 0.014 (the yield 75.469 to 75.472 %) |
| freezing_point | 172 | 7.07 (the bath's ice) | 0.032 (its constant 1.938 to 1.947) |
| thermometer | 83 | 5 | 0 |
| freezing_ideal | 65 | 4.13 | 0.195 (the real water's lowest, -9.53 to -9.65 C) |
| charles | 143 | 3.86 | 0.00003 |
| heating_curve | 134 | 0.667 | |
| bell_jar | 37 | 0.0748 | 0.0005 |
| torricelli | | within | 0.0007 |

Every strict run passes. Alum's pace parts were made again from its new points; freezing_point's shares measured
again on the runners.

## 4. Tests

`native/tests/game/test_walls.cpp`:

- "walls: a liquid's layer is driven by its density's span across it, Boussinesq's where its density is monotonic,
  never nought across water's densest (Stage 411)": Boussinesq's bits where both ends expand alike; the sweep's least
  drive and steepest slope; the conductance at the old cusp against a warmer wall's.
- "walls: a warm tube cooling in ice water goes on alike in a room a billionth of a kelvin warmer: no ring held on its
  layer's cusp (Stage 411)": 3 g of water at 60 °C in a test tube stood in ice water, two labs 1e-9 K apart, 300 s.
  Without the rule its rings parted by 2.4e-5 K; with it, by 8e-9 K.

`native/tests/test_brim.cpp`:

- "brim: a warm solution far past its vessel (a plunger pushed home) spills to its volume, read again at the
  temperature the spill leaves: V2 held (Stage 411)": 0.57 mL under carbonated water 2 to 10 times its volume at 56,
  70 and 80 °C, its brim lowered to nothing. Without the second reading, V2 at 70 °C, three times.

### The train's failure

411's first train failed `lab_tests.syringe_lab.12`: in charles's random hands (seed 13) at step 789 V2 fired. The
rule changed the trajectory, and the kernel edge it reached is older than 411. An open syringe of 2.8 mL of warm
carbonated water (56 °C) was pushed home to its 0.57 mL dead volume in one step.

- The overflow spills to a ten-billionth under the volume, at the cell's temperature (Stage 65).
- The spill takes a share of the solution, each solute rounded to whole quanta. Its ions were some thousand quanta, so
  the parcel's composition, and the excess heat it carries, were not quite the share's.
- The rest's temperature moved 2.9e-7 K, and its water, grown by it, stood 3.6e-11 past the volume.

Now the overflow reads the cell again at the temperature its spill leaves, and spills again while the cell is over (at
most three rounds). A cell under its volume after the first spill is read once more and left bit for bit: the
sessions are unchanged.

## 5. Phases

| Phase | What | State |
|-------|------|-------|
| P1 | The cause: traces of the mouth, the rings, the heat by edge, the nudged against the plain | done |
| P2 | `walls::layer_drive`, `walls::expansion_turns_k`; tests | done |
| P3 | Golden records (approved), alum's pace parts, freezing_point's shares; the sessions unchanged | done |
| P4 | The chaos probe again: alum 0.075, ammine 0.03 resolutions | done |
| P5 | Docs: GAME_SPEC §6, CHANGELOG, ARCHITECTURE | done |
| P6 | The train's failure (syringe V2): the overflow read again at the temperature its spill leaves | done |

## 6. Open

- `walls::nusselt` joins Churchill and Chu's two forms at Ra = 1e9 with a jump: for Pr 7, Nu is 109.5 by (8.13a) and
  152.5 by (8.13b). (Corrected by Stage 438.) Hot water baths' walls do sit between Ra 1e9 and 1e10 (water, 50 K over
  10 cm, is some 2e9): Stage 433's join of the two forms moved six golden records past their resolutions (mixtures,
  heating_curve, specific_heat, dumas, charles, alum), and was dropped by the user. Stage 419's survey found the jump
  amplifies nothing past a resolution; any continuous join moves records, and wants a measured transition.
- The mouth's 1e-3 hysteresis (`set_exchange`, `set_convection`) is a step function of the vessel's state. It was not
  the cause here, but it may be a knife edge elsewhere.
