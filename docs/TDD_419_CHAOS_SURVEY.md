# Stage 419: every experiment's sensitivity to its last bits, and its largest amplifier

GAME_SPEC §6 (Heat: the network's limiter). TDD 404 and 411 found knife edges in alum and ammine. This stage measures
every experiment the same way, then fixes the largest amplifier it finds.

## 1. The survey

Each experiment with a bench and a tutorial (85 of them) was played on the runners twice. Its room was nudged by
+1e-9 K in one play and by −1e-9 K in the other. Each play's readings were compared with the experiment's golden
record, in the readings' own resolutions. The base was 411's sign-off (46c82e5b), so it includes 404's and 411's fixes.

- No reading of any experiment moved by one resolution or more.
- Twelve moved by more than a thousandth of one:

| Experiment | The most, in resolutions | Where | Its report's most |
|---|---|---|---|
| thermometer_ideal | 0.27 | "Ten seconds": the thermometer 49.2502 to 49.2772 °C | 0.0136 |
| buffer | 0.0615 | "25 mL of it": the buffer's water 75.2726 to 75.2720 g | 5e-6 |
| sulfate | 0.057 | "Warmed again": the crucible 60.0061 to 60.0004 °C | 8e-8 |
| thermometer | 0.036 | "And read it": the thermometer 50.492 to 50.488 °C | 4e-9 |
| ammine | 0.0315 | "Ethanol": its conductivity | 2.5e-6 |
| alum | 0.017 | "Until its water is gone": the dish 495.044 to 495.046 °C | 2.3e-6 |
| freezing_point | 0.0136 | "Below its freezing point": the bath's ice | 1.5e-5 |
| bell_jar | 0.0096 | "It boils, and cools": its conductivity | 5e-4 |
| yield | 0.0072 | "The powder into the dish": the funnel | 8e-8 |
| quota | 0.0022 | "Until the crop has grown": the crystals | 2e-4 |
| magnesium_oxide | 0.0022 | "Until it is all oxide": the crucible | 0 |
| freezing_ideal | 0.0011 | "Below 0 C": its conductivity | 1e-6 |

The other 73 moved by less than a thousandth of a resolution.

The probe's scripts were never committed. `make_probe.py` writes each nudged bench and a catalogue of it alone, and
`data/chaos_play.sh` plays one item into `$OUT/rec`. They ran as `make remote` items.

## 2. The largest: the thermometer's network run short by a speck

thermometer_ideal stands a mercury thermometer (0.5 g of glass, 0.6 mL of mercury) in 220 g of water at 60 °C. Two
labs 1e-9 K apart were played side by side, step by step:

- The thermometers agree to 1e-7 K until step 197.
- Then the gap jumps in single steps (197, 202, 220, 224, 228) and holds flat between them: 1.5e-4 K, then 1.2e-3 K,
  then up to 0.058 K by step 300.
- Both labs keep the same clock, so the steps are the same length.
- On each jump step, one lab's bulb takes 0.76 of its usual heat from every edge, though the conductances and
  temperature differences are the same.

**The cause.** Since Stages 100 and 155, a heat network runs only a share of its step if its solution would leave
any one cell outside the temperatures the network began with. An unsealed cell is allowed half of T1's slack. A
sealed cell was allowed none, so that a brim-full bulb of mercury, whose energy is no straight line in its temperature,
is held strictly. Every one of the 316 cuts in the trace came from one cell, the stem's space over the thread:

- It is sealed and holds 8 quanta of mercury vapour: 1.06e-10 J/K, 9.4 K a quantum.
- It sits a few kelvin off what it touches. In a step it gives two thirds of a quantum, and the limiter's check rounds
  that to a whole one.
- A whole quantum takes it 9.4 K, past the network's coldest. The limiter then halves the share until the rounding
  gives nothing (about 0.76).
- The whole network (the bath, the bulb, its rings, the stem) runs three quarters of a step. The steps this happens
  on are those where the speck's fraction rounds over, and a billionth of a kelvin moves them.

So the reading was also inexact: the real thermometer lost a quarter of its warming on one step in four.

**The rule.** A sealed cell is now held to the quanta part of T1's slack, `0.5 · 2 (edges + cells + 1) quanta / C`,
without the `1e-7 T` part that a plain cell also gets. A real bulb (1.1 J/K) keeps 6e-8 K, so Stage 100's 0.004 K
overshoot is still caught. The speck gets its quantum. T1 already allows every cell this.

**Measured.** The two labs now stay within 3e-7 K of each other over the ten seconds, against 0.058 K before. The
real thermometer reads 49.338 °C at ten seconds, against 49.272 °C.

## 3. What it moves

Only thermometer_ideal's golden record moved, within resolution, and the sessions are as they were. 41 readings moved;
the most:

| Step | Reading | Before | Now | In resolutions |
|---|---|---|---|---|
| "Ten seconds", "Read it, and log it" | the thermometer | 49.2502 °C | 49.3166 °C | 0.66 |
| "Wait for it" | the thermometer | 55.2869 °C | 55.3110 °C | 0.24 |
| "Ten seconds" | its pressure | 16.5226 kPa | 16.5350 kPa | 0.12 |

The real thermometer warms as its conductances say: it no longer loses a quarter of its warming on some steps.
alum's pace points were made again (its golden record is as it was), and no experiment's shares wait.

## 4. Tests

`native/tests/test_thermometer.cpp`, "thermometer: a speck sealed over its mercury, a few quanta of its vapour at 9 K
a quantum, runs none of its network short: what the bath gives the rest is as with no speck (Stage 419)":

- A bulb of mercury at 290 K on a bath at 333 K, with a sealed cell of 8 quanta of mercury vapour, 6.8 K warmer, on
  1e-3 W/K.
- The bulb's heat in one step must be the same with the speck and without it.
- Without the rule: 0.545 J against 0.714 J. With it: the same to the quantum.

## 5. Phases

| Phase | What | State |
|-------|------|-------|
| P1 | The survey: 85 experiments, nudged ±1e-9 K, on the runners | done |
| P2 | The largest traced: the limiter cut by the vapour's speck; the rule and its test | done |
| P3 | Records: thermometer_ideal within resolution; alum's pace points; main's merged records made again | done |
| P4 | Docs: GAME_SPEC §6, CHANGELOG, ARCHITECTURE | done |

## 6. Open

- The speck itself: 8 quanta of vapour in a cell of 9 nL swings 10 to 30 °C from step to step (its faces to the room
  and the hot gas, edges 107 and 108, flicker threefold). It no longer runs its network short, but a temperature of
  so few quanta is noise. A cell that holds a few quanta of gas could take its neighbour's temperature.
- Stage 80's walls on a grid (0.01 K, 1 µm, 0.01 Pa): a wall's conductance changes only when what it reads moves on
  the grid. A billionth of a kelvin moves that step by one now and then (the bath's ring 6 at steps 198 and 199). It
  was not the amplifier here: its steps are 0.4 % of a conductance, and with the rule the two labs stay within 3e-7 K.
