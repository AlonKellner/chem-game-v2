# Stage 1515: a column's top sized to what its layers leave, down to nought

Found by Critic's fuzzer (2026-12-25, the review ledger's C-21; seed 21, reduced by a subagent and re-read by Critic).

## 1. What was seen

A 50 mL beaker (74.55 mL to its rim, 5.9 mL more under its brim) of 1 mol/kg sucrose at 20 °C:

- **Overflowed, then water poured in** (`review/critic/fuzz/v7sugar`): `V1: step 625: rigid cell 10 of 7.45539e-05 m^3
  is under-full by 2.4925e-07 m^3`, and V1 again each step for seven steps. In them 1.2 mg of water evaporated into the
  beaker's own gas and the surface layer cooled 0.44 K in one step.
- **Filled into the brim band (76.35 mL), 2 g of water laid on gently, left a minute** (`v12gentleband`): every
  invariant passed, and at the end the top cell held 2.02 mL of liquid and 72.5 mL of air, in a 74.55 mL beaker whose
  layers held 76.3 mL. The first 0.033 mL of water poured cooled by 4.4 K in one step.
- The fuzzer's own case (`s21.min`) had ice and a cold brine in it. Neither is needed.

The liquid's level and mass were right throughout (the spill takes the right volume, and the lab reads the whole
column). What was wrong is the gas the vessel holds, whatever reads it, and the evaporation off the surface.

## 2. Why

A vessel is a column: a top cell (rigid, the size its layers leave it of the vessel) over its layers. The top is sized
in three places (`stratify` and `sideways` in `strata.cpp`, `overflow` in `sim.cpp`), each the same:

```cpp
const double size = top.column_volume - below;
if (size != top.volume && size > 0.0) { resize_column_top(top, size); }
```

With liquid standing in the brim band the layers hold the vessel's volume or more: `size` is nought or less, and the
top is left at the size it had. The lab moves a pour's landing out of the top into a layer between steps
(`push_surface`), and leaves the top the whole vessel's size, to be sized by the step. So the step's filling (V1: a
rigid cell is full) finds a top of 74.55 mL holding a millilitre of liquid, and draws 73.5 mL of the room's air.

Where an overflow follows in the same step, it spills the column's excess from the top's liquid and nothing fills the
top again after it: V1 fails by the spill's size. Where none follows, nothing fails.

## 3. The mend

`chem/sim.hpp`, `top_size(column_volume, below)`: what the layers leave, and where they leave none the smallest size a
cell may have (a thousand-millionth of the column, the one `stratify` already uses for a pressed vessel's top). The
three places call it and resize whenever the size differs. A top smaller than its own liquid, within its brim, with no
gas, is the state V1 and V2 already allow a brim-full cell.

One rule; no vessel, liquid or pour is named.

## 4. Tests

Limits written with the tests, before any run:

- `native/tests/game/test_brim_band.cpp`: the two benches of §1 through the lab. Every command runs (the lab checks
  every invariant on every step), and after each the beaker's air (nitrogen and oxygen) is under 0.001 g (the 73 mL it
  held is 0.088 g).
- `native/tests/test_brim.cpp`, "layers standing in a column's brim band leave its top no room": the kernel alone, a
  top of the vessel's size over a layer of 76 mL: its gas under 1e-6 mol at the first step and after sixty (73.5 mL is
  3e-3 mol), every invariant held.
- **CL1** (GAME_SPEC §18) gains its clause: where a column's layers hold its volume or more, its top is no larger than
  a hundredth of it. Not exact to the smallest size: the layers' own volume changes within a step after the top is
  sized (they warm, they react), by far less than a hundredth of a vessel. Its self-test, in the same kernel test: the
  top put back to the vessel's size, and CL1 fires.

Before and after, the kernel's test (`test_brim.cpp`, "layers standing in a column's brim band leave its top no room"):

| | the top | its gas | the test |
|---|---|---|---|
| main's rule (its `strata.cpp` and `sim.cpp` under this stage's test and CL1) | 74.55 mL, the whole vessel's | not reached | fails at step 0 on the new clause: "CL1: step 0: column 1 of 7.455e-05 m^3 has a top of 7.455e-05 m^3 over layers that hold 7.59669e-05 m^3: they leave it none" |
| the mend | 7.455e-8 mL (a billionth of the vessel) | 0 mol at step 0 and at step 59 | passes, and the brim's other nine cases (1550 assertions) |

The air itself (73.6 mL in the lab's beaker, §1) is the trace's figure; the kernel's test under main's rule stops at
the invariant before its own count of the gas. The lab's test (`test_brim_band.cpp`) is run by the gate.

## 5. Records

Listed here once the gate has run them.
