# TDD 673: Nernst's equation, the entropy of dissolving, and Hess's law (Stage 673)

The first stage of the first-year track (T-Y1-1, R-Y1-1; the inbox's question 120, 2026-12-21): experiments 24, 45 and
48 of `docs/roadmap/EXPERIMENTS_FIRST_YEAR.md`, whose chemistry and tools were there and whose lesson was not. GAME_SPEC §9
(Cells and circuits), §13, §13.7.

**What moves:** no kernel code and no digest of an existing session. Two experiments are new, one report asks a question
more, and five faults of the lab that `nernst` met are mended (§4).

## 1. `nernst` (experiment 48)

- **The bench:** 50 mL beakers of 30 g of water at 25 °C: a zinc half-cell; copper nitrate at 0.1, 0.01, 0.001 and 0.0001
  mol/kg, each in 1 mol/kg potassium nitrate; copper sulfate alone at 1 and 0.01 mol/kg.
- **The voltages** (before the meter's rounding): 1.0866, 1.0567, 1.0266 and 0.9953 V; the copper cells 59.1 and 32.1 mV.
- **Why the fall is 29.8, 30.2 and 31.3 mV and not 29.58:** the voltmeter's 10⁻⁷ A. An exchange current falls with the
  copper's strength, and at 0.0001 mol/kg it takes some 1.5 mV to pass even that. It is not drift: read in the opposite
  order, after half a second or after a minute, the four voltages are the same to 0.05 mV. With a little nitric acid,
  which speeds copper's exchange, the falls are 29.7, 29.7 and 30.1. The report's truth is the model's 30.4, its ideal 29.58.
- **The last cell is the lesson:** the same hundredfold with nothing else dissolved reads half as much. Copper sulfate's
  ions act as 4 % of their number at 1 mol/kg (the CRC's 0.042, the model's 0.042).

## 2. `entropy` (experiment 45)

- **The bench:** 4, 5, 6.5 and 8 g of potassium nitrate, each in 10 g of water, warmed until its last crystal goes.
- **What a pupil reads:** 27.2, 33.2, 39.8 and 46.2 °C. The model's own balance is at 26.4, 32.3, 39.2 and 45.1; ICT's curve
  at 26.6, 33.0, 41.1 and 47.9.
- **The heat and the entropy**, by concentration:

| | ΔH, kJ/mol | ΔS, J/(mol K) |
|---|---|---|
| a pupil's run | 46.2 | 174 |
| the model's balance | 46.6 | 176 |
| ICT's curve | 41.3 | 158 |
| the NBS tables, by activity at no salt | 34.9 | 115.9 |

- **So the lab's heat is 13 % over what the handbook's own curve gives.** The model's water holds more potassium
  nitrate than ICT's when hot, by 9 % at 45 °C, within Stage 563's 15 %. The card says so. Mending it is the kernel's (its
  activity model's change with temperature), not this stage's.
- **ΔG at 25 °C** is −5.8 kJ/mol by concentration and +0.3 by the tables' activities. The card says why they differ.

## 3. `solution_heat`: the heat of hydration (experiment 24)

The report asks a third number: the white salt's heat of solution less the blue one's, −79.15 kJ/mol. A pupil's beakers
give −69.7: their glass and the room take the rest, as they do of the other two (tolerance 35 %).

## 4. What `nernst` found in the lab

1. **A salt bridge taken off emptied its gel into the beakers**, some 3.5 mL into each. Moved four times, it filled the zinc's
   beaker to its brim. A gel is set in its glass: it now leaves with it.
2. **A beaker brought to its brim by a tubing let go tripped an invariant** ("the topology changes at a step boundary only";
   a debug build stops). Its coat is now made at the next step.
3. **A command was refused while water spilled** ("u" cannot leave the world): a step whose end joins two puddles leaves
   matter moved, and the command took that for a boundary. It now steps on until there is one.
4. **A strict tutorial could not have a tubing taken off:** a laid tubing could be chosen by a click only without a tutorial.
   Now also in a step that asks for it.
5. **No key reached a laid tubing**, with a tutorial or without. It is now a stop of the bench's squares it is drawn over
   (§13.18), so `nernst` is played to its end by keys alone (ctest `verify_keys.nernst`).

The new test of 2 was run with its fix taken out: it fails on the invariant.

## 5. Smooth walk (SM1)

`nernst` and `entropy` alone were walked (run 50857949197), agreed with the inbox: no drawing code changed, and every other
golden record is the same digest for digest. The screen code that did change is what chooses a laid tubing, and of all the
experiments only `nernst` chooses one.

- `entropy`: nothing changes at once.
- `nernst`: 8 rows, all in one frame each, where a hand does something: a rod is let go with the lead clipped to it (it
  and its lead go from the hand to their place: seen in a picture), a lead is taken off, a bridge is laid. The rest are told
  by their place and time, not by a picture. The strongest (131.6) are leads, as in `battery`'s "Through a resistor" and
  "Weigh the zinc again", which stand at the same strength.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | Benches, tutorials, their numbers' sources | done |
| 2 | The lab's faults, each with its test | done |
| 3 | Gates: `test_solubility.cpp` (the four beakers), `test_circuit_lab.cpp`, `test_first_year.cpp` | done |
| 4 | Records, smooth walk, pictures; the gate on the runners (run 50857662950) | done |
| 5 | Sign-off | the user, 2026-12-21 (the inbox's request 138) |
| 6 | The train's fix: its full gate (run 50899484891) found the bridge's "take off" named as the clip under it ("clip:copper2", nernst step 11), so the recorder wrote a click the step never made. A chosen tubing's menu is named first, as the press takes it first (`tier_of`, `ui_names.cpp`); `test_first_year.cpp` finds it back at each bridge taken off | done |

The user, having played it: "The experiments work. The UX is terrible, but I want the UX to be handled by Smooth (the
Controls UX and HUD session)." So `nernst`'s bridge steps stay as they are, the Controls stage's test case, as do the 35
tutorials that say "Drag" of a thing that is clicked up and clicked down.

Left open, the kernel's: potassium nitrate's heat of dissolving reads 13 % over the handbook curve's (§2), by the activity
model's change with temperature.
