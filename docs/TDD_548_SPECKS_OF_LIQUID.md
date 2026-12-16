# TDD 548: a speck of liquid is no wet vessel

GAME_SPEC §6 (A vessel's mouth), §13 (the walls' contacts); R-CORE-1. Stage 540 found alum's drying wait to have two
answers 90 s apart, where Stage 419's survey (each room nudged by 1e-9 K) had seen nothing: that nudge shifts the steps by
less than shows. This stage nudges every experiment by 1e-5 and 1e-3 K.

## 1. The survey

The 80 experiments with a bench and a tutorial, each played twice, on Stage 540; the most a reading moved from its record,
in its resolutions. Alum and ammine are Stage 540's own change, the same nudged or not. The others past a half:

| Experiment | 1e-5 K | 1e-3 K | What it is |
|---|---|---|---|
| magnesium_oxide | 52.7 | 53.0 | two answers: the crucible 418.6 or 423.8 °C as it has dried (§2) |
| separate | 9.55 | 9.38 | the funnel's last drop, 0.095 g, in the air or landed as the wait ends (§5) |
| heating_curve | 0.74 | 0.58 | its ice melting by 0.2 g a tenth of a second as it is read |
| copper_cycle | 0.007 | 0.73 | in proportion to the nudge, or nearly |
| quota | 0.32 | 0.57 | |

A jump is as large at either nudge.

## 2. Nine quanta of water

Two plays of magnesium_oxide, every cell after every step: they part as the crucible boils dry. In one the last of the water
goes; in the other 9 quanta of it (2e-10 g) stay, held by two of hydroxide and one of magnesium. Two rules read any liquid
at all as a wet vessel:

1. **The mouth.** A vessel that holds a liquid exchanges its gas by diffusion alone (Stage 111, the user's choice): its gas
   is at its liquid's saturation, and buoyancy would carry that off too fast. Nine quanta hold no gas at anything. The steam
   stayed, and air came in at a sixth of its rate.
2. **The wall beside a bed.** The glass from the floor to the height of what lies in a vessel was heated as by a pool of that
   height, whatever the liquid in it. The floor has read a film by what it covers since Stage 160; the wall had not.

2 g of barium sulfate over a burner, 30 s: 129 °C dry, 261 °C with 5e-11 g of water in it.

## 3. The rules

1. The buoyant exchange is back by `1 − n_liquid / (10⁻⁶ n_vapour)`: under a millionth of the vapour over it.
   Wider was tried and changes what is no speck: at the whole of the vapour, copper_cycle's beaker dries its last tenth of a
   gram at once and reads 54 °C for 77; at a hundredth, 75, and specific_heat plays a command more.
2. The wall touches the liquid by the share of the floor it covers, Stage 160's measure: all of it from a micron deep.

Nudged by nothing, 1e-5 and ±1e-3 K, the dried crucible reads 418.54, 418.40, 418.44 and 418.54 °C.

## 4. Tests

`test_crucible_lab.cpp`, each failing without its rule:

- "a speck of liquid leaves a vessel's mouth as it is with none": the hydrogen left in an open flask after 10 s, 5.98 mg dry,
  6.09 with a speck of water (9.66 without the rule), 9.34 over 20 g.
- "a speck of water in a bed heats its crucible's wall no more than none": 128.83 °C and 128.83.

## 5. Open

- **separate's last drop.** Its wait ends as the funnel's water falls under 0.05 g, which is as the last drop leaves it: the
  flask is read with that drop in it or not. Nothing is lost, and it lands a tenth of a second later.

## 6. Records

Four move within their resolution: heating_curve (0.72: 0.007 g of its ice), magnesium_oxide (0.33: 0.03 °C), sulfate (0.13)
and gravimetric (0.12). None beyond it but Stage 540's own two.

## Phases

| Phase | What | State |
|---|---|---|
| P1 | Every experiment nudged; where magnesium_oxide's and separate's plays part | done |
| P2 | The rules | done |
| P3 | Tests | done |
| P4 | The goldens; records, with Stage 540's, on the merge with Stages 522 and 441 | goldens checked; records to make |
| P5 | The user's look and sign-off | |
